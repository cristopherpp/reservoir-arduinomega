#pragma once

#include <QDateTime>
#include <QString>

#include <limits>

inline double telemetryNaN()
{
    return std::numeric_limits<double>::quiet_NaN();
}

struct TelemetrySample {
    qint64 tMs = 0;
    bool sensorOk = false;
    double distanceCm = telemetryNaN();
    double heightCm = telemetryNaN();
    double volumeMl = telemetryNaN();
    double capacityMl = telemetryNaN();
    double percent = telemetryNaN();
    double areaCm2 = telemetryNaN();
    double flowMlS = telemetryNaN();
    double timeToOverflowS = telemetryNaN();
    QString state;
    QDateTime receivedAt = QDateTime::currentDateTimeUtc();
    bool valid = false;
};
