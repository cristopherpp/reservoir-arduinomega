#pragma once

#include "TelemetrySample.h"

#include <QPointF>
#include <QRectF>
#include <QWidget>

class QPainter;
class QTimer;

class ReservoirViewWidget : public QWidget {
    Q_OBJECT

public:
    explicit ReservoirViewWidget(QWidget *parent = nullptr);

    void setSample(const TelemetrySample &sample);
    void clear();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPointF profilePoint(double heightCm, bool rightSide, const QRectF &plotRect, double maxRadius) const;
    QRectF towerPlotRect() const;
    void drawBackground(QPainter &painter, const QRectF &rect);
    void drawTower(QPainter &painter, const QRectF &plot, double maxRadius);
    void drawWater(QPainter &painter, const QRectF &plot, double maxRadius);
    void drawScale(QPainter &painter, const QRectF &plot);
    void drawSensor(QPainter &painter, const QRectF &plot);
    void drawTextOverlay(QPainter &painter, const QRectF &rect);

    QTimer *m_animationTimer = nullptr;
    TelemetrySample m_sample;
    double m_targetHeight = 0.0;
    double m_displayedHeight = 0.0;
};
