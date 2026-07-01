#pragma once

#include <QString>

class ReservoirMath {
public:
    static constexpr double TankHeightCm = 15.0;
    static constexpr double DefaultSensorOffsetCm = 1.34;
    static constexpr double Pi = 3.14159265358979323846;

    static double clampHeight(double h);
    static double radiusCm(double h);
    static double areaCm2(double h);
    static double volumeMl(double h);
    static double capacityMl();
    static double percent(double volumeMl);
    static double heightFromDistance(double distanceCm, double sensorOffsetCm);
    static double estimateFlow(double currentVolume, double previousVolume, double dtSeconds);
    static double estimateTimeToOverflow(double currentVolume, double flowMlS);
    static QString classifyState(double percent, double flowMlS, double timeToOverflowS, bool sensorOk);
};
