#include "ReservoirMath.h"

#include <QtGlobal>

#include <algorithm>
#include <cmath>
#include <limits>

double ReservoirMath::clampHeight(double h)
{
    if (!std::isfinite(h)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return std::clamp(h, 0.0, TankHeightCm);
}

double ReservoirMath::radiusCm(double h)
{
    h = clampHeight(h);
    if (!std::isfinite(h)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return 3.0 * std::sqrt(1.0 + std::pow(h - 7.5, 2.0) / 36.0);
}

double ReservoirMath::areaCm2(double h)
{
    h = clampHeight(h);
    if (!std::isfinite(h)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    // A(h)=pi*r(h)^2 = pi*(9 + (h-7.5)^2/4)
    return Pi * (9.0 + std::pow(h - 7.5, 2.0) / 4.0);
}

double ReservoirMath::volumeMl(double h)
{
    h = clampHeight(h);
    if (!std::isfinite(h)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    // V(h)=pi*[9h + ((h-7.5)^3 + 421.875)/12]
    return Pi * (9.0 * h + (std::pow(h - 7.5, 3.0) + 421.875) / 12.0);
}

double ReservoirMath::capacityMl()
{
    return volumeMl(TankHeightCm);
}

double ReservoirMath::percent(double volumeMl)
{
    if (!std::isfinite(volumeMl) || capacityMl() <= 0.0) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return std::clamp((volumeMl / capacityMl()) * 100.0, 0.0, 100.0);
}

double ReservoirMath::heightFromDistance(double distanceCm, double sensorOffsetCm)
{
    if (!std::isfinite(distanceCm) || !std::isfinite(sensorOffsetCm)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return clampHeight(TankHeightCm - (distanceCm - sensorOffsetCm));
}

double ReservoirMath::estimateFlow(double currentVolume, double previousVolume, double dtSeconds)
{
    if (!std::isfinite(currentVolume) || !std::isfinite(previousVolume) || dtSeconds <= 0.001) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return (currentVolume - previousVolume) / dtSeconds;
}

double ReservoirMath::estimateTimeToOverflow(double currentVolume, double flowMlS)
{
    if (!std::isfinite(currentVolume) || !std::isfinite(flowMlS) || flowMlS <= 0.5) {
        return std::numeric_limits<double>::infinity();
    }
    return std::max(0.0, (capacityMl() - currentVolume) / flowMlS);
}

QString ReservoirMath::classifyState(double percent, double, double timeToOverflowS, bool sensorOk)
{
    if (!sensorOk) {
        return QStringLiteral("SENSOR_ERROR");
    }
    if (std::isfinite(timeToOverflowS) && timeToOverflowS < 10.0) {
        return QStringLiteral("OVERFLOW_RISK");
    }
    if (!std::isfinite(percent)) {
        return QStringLiteral("SENSOR_ERROR");
    }
    if (percent < 5.0) {
        return QStringLiteral("EMPTY");
    }
    if (percent < 25.0) {
        return QStringLiteral("LOW_LEVEL");
    }
    if (percent < 75.0) {
        return QStringLiteral("NORMAL");
    }
    if (percent < 90.0) {
        return QStringLiteral("HIGH_LEVEL");
    }
    return QStringLiteral("CRITICAL");
}
