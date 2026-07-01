#include "ReservoirViewWidget.h"

#include "ReservoirMath.h"
#include "Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>

#include <algorithm>
#include <cmath>

ReservoirViewWidget::ReservoirViewWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(360, 500);
    m_sample.capacityMl = ReservoirMath::capacityMl();
    m_sample.valid = false;

    m_animationTimer = new QTimer(this);
    m_animationTimer->setInterval(33);
    connect(m_animationTimer, &QTimer::timeout, this, [this]() {
        m_displayedHeight = m_displayedHeight * 0.85 + m_targetHeight * 0.15;
        if (std::abs(m_displayedHeight - m_targetHeight) < 0.002) {
            m_displayedHeight = m_targetHeight;
        }
        update();
    });
    m_animationTimer->start();
}

void ReservoirViewWidget::setSample(const TelemetrySample &sample)
{
    m_sample = sample;
    if (std::isfinite(sample.heightCm)) {
        m_targetHeight = ReservoirMath::clampHeight(sample.heightCm);
    }
}

void ReservoirViewWidget::clear()
{
    m_sample = TelemetrySample();
    m_sample.capacityMl = ReservoirMath::capacityMl();
    m_targetHeight = 0.0;
}

void ReservoirViewWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF panel = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    drawBackground(painter, panel);

    const QRectF plot = towerPlotRect();
    double maxRadius = 0.0;
    for (int i = 0; i <= 120; ++i) {
        maxRadius = std::max(maxRadius, ReservoirMath::radiusCm(ReservoirMath::TankHeightCm * i / 120.0));
    }

    drawTower(painter, plot, maxRadius);
    drawWater(painter, plot, maxRadius);
    drawScale(painter, plot);
    drawSensor(painter, plot);
    drawTextOverlay(painter, panel);
}

QPointF ReservoirViewWidget::profilePoint(double heightCm, bool rightSide, const QRectF &plotRect, double maxRadius) const
{
    const double clampedHeight = ReservoirMath::clampHeight(heightCm);
    const double radius = ReservoirMath::radiusCm(clampedHeight);
    const double xScale = (plotRect.width() * 0.42) / maxRadius;
    const double x = plotRect.center().x() + (rightSide ? radius : -radius) * xScale;
    const double y = plotRect.bottom() - (clampedHeight / ReservoirMath::TankHeightCm) * plotRect.height();
    return QPointF(x, y);
}

QRectF ReservoirViewWidget::towerPlotRect() const
{
    return QRectF(rect()).adjusted(52.0, 86.0, -70.0, -72.0);
}

void ReservoirViewWidget::drawBackground(QPainter &painter, const QRectF &rect)
{
    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0.0, QColor("#10171A"));
    gradient.setColorAt(0.52, QColor("#0B1112"));
    gradient.setColorAt(1.0, QColor("#030607"));
    painter.setPen(QPen(QColor(Theme::Border), 1.0));
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect, 22.0, 22.0);

    painter.setPen(QColor(Theme::Text));
    QFont titleFont = painter.font();
    titleFont.setPointSize(15);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.drawText(rect.adjusted(22.0, 18.0, -22.0, 0.0), Qt::AlignTop | Qt::AlignLeft, QStringLiteral("Torre hiperbólica en tiempo real"));

    painter.setPen(QColor(Theme::Muted));
    painter.setFont(QWidget::font());
    painter.drawText(rect.adjusted(22.0, 46.0, -22.0, 0.0), Qt::AlignTop | Qt::AlignLeft, QStringLiteral("Arduino Mega + HC-SR04"));
}

void ReservoirViewWidget::drawTower(QPainter &painter, const QRectF &plot, double maxRadius)
{
    QPainterPath towerPath;
    for (int i = 0; i <= 180; ++i) {
        const double h = ReservoirMath::TankHeightCm * i / 180.0;
        const QPointF pt = profilePoint(h, true, plot, maxRadius);
        i == 0 ? towerPath.moveTo(pt) : towerPath.lineTo(pt);
    }
    for (int i = 180; i >= 0; --i) {
        const double h = ReservoirMath::TankHeightCm * i / 180.0;
        towerPath.lineTo(profilePoint(h, false, plot, maxRadius));
    }
    towerPath.closeSubpath();

    QLinearGradient shellGradient(plot.topLeft(), plot.bottomRight());
    shellGradient.setColorAt(0.0, QColor(255, 255, 255, 28));
    shellGradient.setColorAt(0.5, QColor(66, 242, 232, 24));
    shellGradient.setColorAt(1.0, QColor(255, 255, 255, 10));

    painter.setPen(QPen(QColor("#A6FFF1"), 2.2));
    painter.setBrush(shellGradient);
    painter.drawPath(towerPath);

    painter.setPen(QPen(QColor(255, 255, 255, 34), 1.0));
    painter.drawLine(profilePoint(0.0, false, plot, maxRadius), profilePoint(ReservoirMath::TankHeightCm, false, plot, maxRadius));
    painter.drawLine(profilePoint(0.0, true, plot, maxRadius), profilePoint(ReservoirMath::TankHeightCm, true, plot, maxRadius));
}

void ReservoirViewWidget::drawWater(QPainter &painter, const QRectF &plot, double maxRadius)
{
    const double hWater = ReservoirMath::clampHeight(m_displayedHeight);
    if (hWater <= 0.01) {
        return;
    }

    QPainterPath waterPath;
    const QPointF bottomRight = profilePoint(0.0, true, plot, maxRadius);
    waterPath.moveTo(bottomRight);
    const int steps = std::max(12, static_cast<int>(120 * hWater / ReservoirMath::TankHeightCm));
    for (int i = 0; i <= steps; ++i) {
        const double h = hWater * i / steps;
        waterPath.lineTo(profilePoint(h, true, plot, maxRadius));
    }
    for (int i = steps; i >= 0; --i) {
        const double h = hWater * i / steps;
        waterPath.lineTo(profilePoint(h, false, plot, maxRadius));
    }
    waterPath.closeSubpath();

    QLinearGradient waterGradient(plot.topLeft(), plot.bottomLeft());
    waterGradient.setColorAt(0.0, QColor(157, 255, 87, 205));
    waterGradient.setColorAt(0.45, QColor(66, 242, 232, 178));
    waterGradient.setColorAt(1.0, QColor(9, 74, 62, 232));
    painter.setPen(Qt::NoPen);
    painter.setBrush(waterGradient);
    painter.drawPath(waterPath);

    const QPointF leftSurface = profilePoint(hWater, false, plot, maxRadius);
    const QPointF rightSurface = profilePoint(hWater, true, plot, maxRadius);
    painter.setPen(QPen(QColor("#E7FFF9"), 2.0));
    painter.drawLine(leftSurface, rightSurface);

    QRadialGradient highlight((leftSurface + rightSurface) / 2.0, std::max(20.0, rightSurface.x() - leftSurface.x()));
    highlight.setColorAt(0.0, QColor(255, 255, 255, 70));
    highlight.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.setBrush(highlight);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRectF(leftSurface, rightSurface).normalized().adjusted(0, -10, 0, 10));
}

void ReservoirViewWidget::drawScale(QPainter &painter, const QRectF &plot)
{
    painter.setFont(QWidget::font());
    for (double h : {0.0, 5.0, 10.0, 15.0}) {
        const double y = plot.bottom() - (h / ReservoirMath::TankHeightCm) * plot.height();
        painter.setPen(QPen(QColor("#315048"), 1.0, Qt::DashLine));
        painter.drawLine(QPointF(plot.left() - 10.0, y), QPointF(plot.right() + 10.0, y));
        painter.setPen(QColor(Theme::Muted));
        painter.drawText(QRectF(plot.left() - 48.0, y - 10.0, 40.0, 20.0), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1 cm").arg(h, 0, 'f', 0));
    }
}

void ReservoirViewWidget::drawSensor(QPainter &painter, const QRectF &plot)
{
    const QRectF sensorRect(plot.center().x() - 34.0, plot.top() - 50.0, 68.0, 26.0);
    painter.setPen(QPen(QColor("#7EA89A"), 1.2));
    painter.setBrush(QColor("#172421"));
    painter.drawRoundedRect(sensorRect, 6.0, 6.0);
    painter.setBrush(QColor("#030607"));
    painter.drawEllipse(QPointF(sensorRect.left() + 22.0, sensorRect.center().y()), 7.0, 7.0);
    painter.drawEllipse(QPointF(sensorRect.right() - 22.0, sensorRect.center().y()), 7.0, 7.0);

    const double yWater = plot.bottom() - (m_displayedHeight / ReservoirMath::TankHeightCm) * plot.height();
    painter.setPen(QPen(QColor("#F4D35E"), 1.4, Qt::DashLine));
    painter.drawLine(QPointF(sensorRect.center().x(), sensorRect.bottom()), QPointF(sensorRect.center().x(), yWater));
}

void ReservoirViewWidget::drawTextOverlay(QPainter &painter, const QRectF &rect)
{
    const QRectF box(rect.right() - 154.0, rect.top() + 88.0, 126.0, 132.0);
    painter.setPen(QPen(QColor("#315048"), 1.0));
    painter.setBrush(QColor(3, 6, 7, 190));
    painter.drawRoundedRect(box, 14.0, 14.0);

    painter.setPen(QColor(Theme::Muted));
    const QString distance = std::isfinite(m_sample.distanceCm) ? QString::number(m_sample.distanceCm, 'f', 2) : QStringLiteral("--");
    const QString height = std::isfinite(m_sample.heightCm) ? QString::number(m_sample.heightCm, 'f', 2) : QStringLiteral("--");
    const QString volume = std::isfinite(m_sample.volumeMl) ? QString::number(m_sample.volumeMl, 'f', 1) : QStringLiteral("--");
    const QString percent = std::isfinite(m_sample.percent) ? QString::number(m_sample.percent, 'f', 1) : QStringLiteral("--");
    painter.drawText(box.adjusted(12.0, 12.0, -12.0, -12.0), Qt::AlignLeft | Qt::AlignTop,
        QStringLiteral("d = %1 cm\nh = %2 cm\nV(h) = %3 mL\nllenado = %4 %")
            .arg(distance, height, volume, percent));

    painter.setPen(QColor(Theme::Muted));
    painter.drawText(rect.adjusted(22.0, 0.0, -22.0, -18.0), Qt::AlignLeft | Qt::AlignBottom,
        QStringLiteral("r(h)=3√(1+(h−7.5)²/36)  |  PUCE-SI  |  Cálculo II + Sistemas IoT"));
}
