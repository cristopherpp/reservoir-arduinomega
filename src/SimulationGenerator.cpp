#include "SimulationGenerator.h"

#include "ReservoirMath.h"

#include <QDateTime>

#include <cmath>

SimulationGenerator::SimulationGenerator(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(120);
    connect(&m_timer, &QTimer::timeout, this, &SimulationGenerator::tick);
}

bool SimulationGenerator::isRunning() const
{
    return m_timer.isActive();
}

void SimulationGenerator::setSensorOffsetCm(double offsetCm)
{
    m_sensorOffsetCm = offsetCm;
}

void SimulationGenerator::start()
{
    if (m_timer.isActive()) {
        return;
    }
    m_phase = 0.0;
    m_elapsedMs = 0;
    m_hasPrevious = false;
    m_previousVolume = 0.0;
    m_timer.start();
    emit statusChanged(QStringLiteral("Modo simulación"));
}

void SimulationGenerator::stop()
{
    if (!m_timer.isActive()) {
        return;
    }
    m_timer.stop();
    emit statusChanged(QStringLiteral("Desconectado"));
}

void SimulationGenerator::tick()
{
    m_elapsedMs += m_timer.interval();
    m_phase += 0.045;

    const double wave = std::sin(m_phase * 0.35);
    const double ripple = 0.18 * std::sin(m_phase * 2.7) + 0.07 * std::sin(m_phase * 6.1);
    const double height = ReservoirMath::clampHeight(7.5 + 6.8 * wave + ripple);
    const double volume = ReservoirMath::volumeMl(height);
    const double flow = m_hasPrevious
        ? ReservoirMath::estimateFlow(volume, m_previousVolume, m_timer.interval() / 1000.0)
        : 0.0;

    TelemetrySample sample;
    sample.tMs = m_elapsedMs;
    sample.sensorOk = true;
    sample.heightCm = height;
    sample.distanceCm = ReservoirMath::TankHeightCm - height + m_sensorOffsetCm;
    sample.volumeMl = volume;
    sample.capacityMl = ReservoirMath::capacityMl();
    sample.percent = ReservoirMath::percent(volume);
    sample.areaCm2 = ReservoirMath::areaCm2(height);
    sample.flowMlS = flow;
    sample.timeToOverflowS = ReservoirMath::estimateTimeToOverflow(volume, flow);
    sample.state = ReservoirMath::classifyState(sample.percent, sample.flowMlS, sample.timeToOverflowS, sample.sensorOk);
    sample.receivedAt = QDateTime::currentDateTimeUtc();
    sample.valid = true;

    m_previousVolume = volume;
    m_hasPrevious = true;
    emit sampleGenerated(sample);
}
