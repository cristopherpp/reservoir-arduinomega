#pragma once

#include "TelemetrySample.h"

#include <QObject>
#include <QSerialPort>
#include <QStringList>

class QJsonObject;

class SerialTelemetryClient : public QObject {
    Q_OBJECT

public:
    explicit SerialTelemetryClient(QObject *parent = nullptr);
    ~SerialTelemetryClient() override;

    static QStringList availablePorts();

    bool isConnected() const;
    void setSensorOffsetCm(double offsetCm);

public slots:
    void connectToPort(const QString &portName, qint32 baudRate = 115200);
    void disconnectFromPort();

signals:
    void sampleReceived(const TelemetrySample &sample);
    void connectionStatusChanged(const QString &status);
    void rawLineReceived(const QString &line);
    void parseError(const QString &message);

private slots:
    void handleReadyRead();
    void handleError(QSerialPort::SerialPortError error);

private:
    bool parseLine(const QByteArray &line, TelemetrySample *sample, QString *errorMessage);
    void completeSample(TelemetrySample *sample, const QJsonObject &object);
    double estimateDtSeconds(const TelemetrySample &sample) const;

    QSerialPort m_serial;
    QByteArray m_buffer;
    double m_sensorOffsetCm = 3.0;
    TelemetrySample m_previousSample;
    bool m_hasPreviousSample = false;
};
