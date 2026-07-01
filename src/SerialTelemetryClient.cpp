#include "SerialTelemetryClient.h"

#include "ReservoirMath.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSerialPortInfo>

#include <cmath>
#include <limits>

namespace {
bool jsonHasNumber(const QJsonObject &object, const QString &key)
{
    return object.contains(key) && object.value(key).isDouble();
}

double jsonNumber(const QJsonObject &object, std::initializer_list<const char *> keys)
{
    for (const char *key : keys) {
        const QString qKey = QString::fromLatin1(key);
        if (jsonHasNumber(object, qKey)) {
            return object.value(qKey).toDouble();
        }
    }
    return std::numeric_limits<double>::quiet_NaN();
}

QString jsonString(const QJsonObject &object, const QString &key)
{
    return object.value(key).isString() ? object.value(key).toString() : QString();
}
}

SerialTelemetryClient::SerialTelemetryClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_serial, &QSerialPort::readyRead, this, &SerialTelemetryClient::handleReadyRead);
    connect(&m_serial, &QSerialPort::errorOccurred, this, &SerialTelemetryClient::handleError);
}

SerialTelemetryClient::~SerialTelemetryClient()
{
    disconnectFromPort();
}

QStringList SerialTelemetryClient::availablePorts()
{
    QStringList ports;
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : infos) {
        ports << info.systemLocation();
    }
    if (!ports.contains(QStringLiteral("/dev/ttyUSB0"))) {
        ports.prepend(QStringLiteral("/dev/ttyUSB0"));
    }
    ports.removeDuplicates();
    return ports;
}

bool SerialTelemetryClient::isConnected() const
{
    return m_serial.isOpen();
}

void SerialTelemetryClient::setSensorOffsetCm(double offsetCm)
{
    m_sensorOffsetCm = offsetCm;
}

void SerialTelemetryClient::connectToPort(const QString &portName, qint32 baudRate)
{
    if (m_serial.isOpen()) {
        disconnectFromPort();
    }

    m_buffer.clear();
    m_serial.setPortName(portName);
    m_serial.setBaudRate(baudRate);
    m_serial.setDataBits(QSerialPort::Data8);
    m_serial.setParity(QSerialPort::NoParity);
    m_serial.setStopBits(QSerialPort::OneStop);
    m_serial.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial.open(QIODevice::ReadOnly)) {
        emit connectionStatusChanged(QStringLiteral("Desconectado"));
        emit parseError(QStringLiteral("No se pudo abrir %1: %2").arg(portName, m_serial.errorString()));
        return;
    }

    emit connectionStatusChanged(QStringLiteral("Conectado"));
}

void SerialTelemetryClient::disconnectFromPort()
{
    if (m_serial.isOpen()) {
        m_serial.close();
    }
    emit connectionStatusChanged(QStringLiteral("Desconectado"));
}

void SerialTelemetryClient::handleReadyRead()
{
    m_buffer.append(m_serial.readAll());

    int newlineIndex = -1;
    while ((newlineIndex = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(newlineIndex).trimmed();
        m_buffer.remove(0, newlineIndex + 1);
        if (line.isEmpty()) {
            continue;
        }

        emit rawLineReceived(QString::fromUtf8(line));

        TelemetrySample sample;
        QString errorMessage;
        if (parseLine(line, &sample, &errorMessage)) {
            m_previousSample = sample;
            m_hasPreviousSample = true;
            emit sampleReceived(sample);
        } else {
            emit parseError(errorMessage);
        }
    }
}

void SerialTelemetryClient::handleError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }
    if (error == QSerialPort::ResourceError || error == QSerialPort::DeviceNotFoundError) {
        const QString message = m_serial.errorString();
        disconnectFromPort();
        emit parseError(QStringLiteral("Puerto serial desconectado: %1").arg(message));
    }
}

bool SerialTelemetryClient::parseLine(const QByteArray &line, TelemetrySample *sample, QString *errorMessage)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *errorMessage = QStringLiteral("JSON inválido ignorado: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject object = document.object();
    sample->receivedAt = QDateTime::currentDateTimeUtc();
    sample->tMs = jsonHasNumber(object, QStringLiteral("t_ms")) ? static_cast<qint64>(object.value(QStringLiteral("t_ms")).toDouble()) : 0;

    if (object.contains(QStringLiteral("sensor_ok"))) {
        sample->sensorOk = object.value(QStringLiteral("sensor_ok")).toBool(false);
    } else if (object.contains(QStringLiteral("distance_cm")) && object.value(QStringLiteral("distance_cm")).isNull()) {
        sample->sensorOk = false;
    } else {
        sample->sensorOk = jsonHasNumber(object, QStringLiteral("distance_cm"))
            || jsonHasNumber(object, QStringLiteral("height_cm"))
            || jsonHasNumber(object, QStringLiteral("height"));
    }

    sample->distanceCm = jsonNumber(object, {"distance_cm", "raw_distance_cm", "distance"});
    sample->heightCm = jsonNumber(object, {"height_cm", "height"});
    sample->volumeMl = jsonNumber(object, {"volume_ml", "vol_exact", "vol_num"});
    sample->capacityMl = jsonNumber(object, {"capacity_ml"});
    sample->percent = jsonNumber(object, {"percent"});
    sample->areaCm2 = jsonNumber(object, {"area_cm2"});
    sample->flowMlS = jsonNumber(object, {"flow_ml_s"});
    sample->timeToOverflowS = jsonNumber(object, {"time_to_overflow_s"});
    sample->state = jsonString(object, QStringLiteral("state"));

    completeSample(sample, object);

    const bool hasUsefulMeasurement = std::isfinite(sample->heightCm) || std::isfinite(sample->volumeMl) || std::isfinite(sample->distanceCm);
    sample->valid = hasUsefulMeasurement;
    if (!sample->valid) {
        *errorMessage = QStringLiteral("JSON sin mediciones útiles ignorado.");
        return false;
    }
    return true;
}

void SerialTelemetryClient::completeSample(TelemetrySample *sample, const QJsonObject &)
{
    if (!std::isfinite(sample->heightCm) && std::isfinite(sample->distanceCm)) {
        sample->heightCm = ReservoirMath::heightFromDistance(sample->distanceCm, m_sensorOffsetCm);
    } else if (std::isfinite(sample->heightCm)) {
        sample->heightCm = ReservoirMath::clampHeight(sample->heightCm);
    }

    if (!std::isfinite(sample->capacityMl)) {
        sample->capacityMl = ReservoirMath::capacityMl();
    }
    if (!std::isfinite(sample->volumeMl) && std::isfinite(sample->heightCm)) {
        sample->volumeMl = ReservoirMath::volumeMl(sample->heightCm);
    }
    if (!std::isfinite(sample->areaCm2) && std::isfinite(sample->heightCm)) {
        sample->areaCm2 = ReservoirMath::areaCm2(sample->heightCm);
    }
    if (!std::isfinite(sample->percent) && std::isfinite(sample->volumeMl)) {
        sample->percent = ReservoirMath::percent(sample->volumeMl);
    }
    if (!std::isfinite(sample->flowMlS) && m_hasPreviousSample) {
        sample->flowMlS = ReservoirMath::estimateFlow(sample->volumeMl, m_previousSample.volumeMl, estimateDtSeconds(*sample));
    }
    if (!std::isfinite(sample->timeToOverflowS)) {
        sample->timeToOverflowS = ReservoirMath::estimateTimeToOverflow(sample->volumeMl, sample->flowMlS);
    }
    if (sample->state.isEmpty()) {
        sample->state = ReservoirMath::classifyState(sample->percent, sample->flowMlS, sample->timeToOverflowS, sample->sensorOk);
    }
}

double SerialTelemetryClient::estimateDtSeconds(const TelemetrySample &sample) const
{
    if (sample.tMs > 0 && m_previousSample.tMs > 0 && sample.tMs > m_previousSample.tMs) {
        return static_cast<double>(sample.tMs - m_previousSample.tMs) / 1000.0;
    }
    const qint64 deltaMs = m_previousSample.receivedAt.msecsTo(sample.receivedAt);
    return deltaMs > 0 ? static_cast<double>(deltaMs) / 1000.0 : 0.0;
}
