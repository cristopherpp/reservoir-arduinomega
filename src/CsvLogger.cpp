#include "CsvLogger.h"

#include <QFile>
#include <QTextStream>

#include <cmath>

namespace {
QString csvNumber(double value)
{
    return std::isfinite(value) ? QString::number(value, 'f', 4) : QString();
}
}

void CsvLogger::addSample(const TelemetrySample &sample)
{
    if (sample.valid) {
        m_samples.append(sample);
    }
}

void CsvLogger::clear()
{
    m_samples.clear();
}

int CsvLogger::count() const
{
    return m_samples.size();
}

const QVector<TelemetrySample> &CsvLogger::samples() const
{
    return m_samples;
}

bool CsvLogger::exportToFile(const QString &path, QString *errorMessage) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    QTextStream out(&file);
    out << "timestamp_iso,t_ms,sensor_ok,distance_cm,height_cm,volume_ml,capacity_ml,percent,area_cm2,flow_ml_s,time_to_overflow_s,state\n";
    for (const TelemetrySample &sample : m_samples) {
        out << sample.receivedAt.toString(Qt::ISODateWithMs) << ','
            << sample.tMs << ','
            << (sample.sensorOk ? "true" : "false") << ','
            << csvNumber(sample.distanceCm) << ','
            << csvNumber(sample.heightCm) << ','
            << csvNumber(sample.volumeMl) << ','
            << csvNumber(sample.capacityMl) << ','
            << csvNumber(sample.percent) << ','
            << csvNumber(sample.areaCm2) << ','
            << csvNumber(sample.flowMlS) << ','
            << csvNumber(sample.timeToOverflowS) << ','
            << sample.state << '\n';
    }
    return true;
}
