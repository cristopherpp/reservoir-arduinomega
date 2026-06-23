#include "SparklineWidget.h"

#include "Theme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <limits>

SparklineWidget::SparklineWidget(const QString &title, const QString &unit, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
    , m_unit(unit)
    , m_accent(Theme::Cyan)
{
    setMinimumHeight(116);
}

void SparklineWidget::setTitle(const QString &title)
{
    m_title = title;
    update();
}

void SparklineWidget::setUnit(const QString &unit)
{
    m_unit = unit;
    update();
}

void SparklineWidget::setAccentColor(const QColor &color)
{
    m_accent = color;
    update();
}

void SparklineWidget::addPoint(double value)
{
    if (!std::isfinite(value)) {
        return;
    }
    m_points.append(value);
    while (m_points.size() > m_maxPoints) {
        m_points.removeFirst();
    }
    update();
}

void SparklineWidget::clear()
{
    m_points.clear();
    update();
}

void SparklineWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = QRectF(this->rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    painter.setPen(QPen(QColor(Theme::Border), 1.0));
    painter.setBrush(QColor(Theme::Panel));
    painter.drawRoundedRect(rect, 16.0, 16.0);

    painter.setPen(QColor(Theme::Text));
    QFont titleFont = painter.font();
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.drawText(rect.adjusted(14.0, 10.0, -14.0, 0.0), Qt::AlignLeft | Qt::AlignTop, m_title);

    if (m_points.isEmpty()) {
        painter.setPen(QColor(Theme::Muted));
        painter.drawText(rect, Qt::AlignCenter, QStringLiteral("Sin datos"));
        return;
    }

    auto minMax = std::minmax_element(m_points.cbegin(), m_points.cend());
    double minValue = *minMax.first;
    double maxValue = *minMax.second;
    if (std::abs(maxValue - minValue) < 0.0001) {
        maxValue += 1.0;
        minValue -= 1.0;
    }

    const double current = m_points.last();
    painter.setFont(QWidget::font());
    painter.setPen(QColor(Theme::Muted));
    const QString label = QStringLiteral("min %1  max %2  actual %3 %4")
        .arg(minValue, 0, 'f', 1)
        .arg(maxValue, 0, 'f', 1)
        .arg(current, 0, 'f', 1)
        .arg(m_unit);
    painter.drawText(rect.adjusted(14.0, 10.0, -14.0, 0.0), Qt::AlignRight | Qt::AlignTop, label);

    const QRectF plot = rect.adjusted(14.0, 36.0, -14.0, -14.0);
    painter.setPen(QPen(QColor("#1E293B"), 1.0));
    for (int i = 1; i < 4; ++i) {
        const double y = plot.top() + plot.height() * i / 4.0;
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }

    QPainterPath path;
    for (int i = 0; i < m_points.size(); ++i) {
        const double x = plot.left() + (m_points.size() == 1 ? 0.0 : plot.width() * i / (m_points.size() - 1));
        const double norm = (m_points.at(i) - minValue) / (maxValue - minValue);
        const double y = plot.bottom() - norm * plot.height();
        if (i == 0) {
            path.moveTo(x, y);
        } else {
            path.lineTo(x, y);
        }
    }

    QColor glow = m_accent;
    glow.setAlpha(70);
    painter.setPen(QPen(glow, 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
    painter.setPen(QPen(m_accent, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
}
