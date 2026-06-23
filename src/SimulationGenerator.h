#pragma once

#include "TelemetrySample.h"

#include <QObject>
#include <QTimer>

class SimulationGenerator : public QObject {
    Q_OBJECT

public:
    explicit SimulationGenerator(QObject *parent = nullptr);

    bool isRunning() const;
    void setSensorOffsetCm(double offsetCm);

public slots:
    void start();
    void stop();

signals:
    void sampleGenerated(const TelemetrySample &sample);
    void statusChanged(const QString &status);

private slots:
    void tick();

private:
    QTimer m_timer;
    double m_phase = 0.0;
    double m_previousVolume = 0.0;
    qint64 m_elapsedMs = 0;
    bool m_hasPrevious = false;
    double m_sensorOffsetCm = 3.0;
};
