#pragma once

#include "TelemetrySample.h"

#include <QString>
#include <QVector>

class CsvLogger {
public:
    void addSample(const TelemetrySample &sample);
    void clear();
    int count() const;
    const QVector<TelemetrySample> &samples() const;
    bool exportToFile(const QString &path, QString *errorMessage = nullptr) const;

private:
    QVector<TelemetrySample> m_samples;
};
