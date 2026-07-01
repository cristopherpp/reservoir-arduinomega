#include "MetricCard.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <cmath>

MetricCard::MetricCard(const QString &title, const QString &unit, QWidget *parent)
    : QFrame(parent)
    , m_accent(Theme::Cyan)
    , m_unit(unit)
{
    setObjectName(QStringLiteral("MetricCard"));
    setMinimumHeight(118);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setProperty("muted", true);
    layout->addWidget(m_titleLabel);

    auto *valueRow = new QHBoxLayout();
    valueRow->setSpacing(8);
    m_valueLabel = new QLabel(QStringLiteral("--"), this);
    QFont valueFont = m_valueLabel->font();
    valueFont.setPointSize(23);
    valueFont.setBold(true);
    m_valueLabel->setFont(valueFont);
    valueRow->addWidget(m_valueLabel, 1);

    m_unitLabel = new QLabel(unit, this);
    m_unitLabel->setProperty("muted", true);
    valueRow->addWidget(m_unitLabel, 0, Qt::AlignBottom);
    layout->addLayout(valueRow);

    m_subtitleLabel = new QLabel(QString(), this);
    m_subtitleLabel->setProperty("muted", true);
    m_subtitleLabel->setWordWrap(true);
    layout->addWidget(m_subtitleLabel);

    applyStyle();
}

void MetricCard::setValue(const QString &value, const QString &subtitle)
{
    m_valueLabel->setText(value);
    m_subtitleLabel->setText(subtitle);
}

void MetricCard::setNumericValue(double value, int decimals, const QString &subtitle)
{
    setValue(std::isfinite(value) ? QString::number(value, 'f', decimals) : QStringLiteral("--"), subtitle);
}

void MetricCard::setState(const QString &state)
{
    m_state = state;
    m_accent = Theme::stateColor(state);
    applyStyle();
}

void MetricCard::setAccentColor(const QColor &color)
{
    m_accent = color;
    applyStyle();
}

void MetricCard::applyStyle()
{
    const QString accent = m_accent.name();
    setStyleSheet(QStringLiteral(R"(
        QFrame#MetricCard {
            background-color: #10171A;
            border: 1px solid %1;
            border-radius: 18px;
        }
        QFrame#MetricCard QLabel {
            background: transparent;
            border: none;
        }
    )").arg(accent));

    m_valueLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none;").arg(accent));
    const QString muted = QColor(Theme::Muted).name();
    m_unitLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none;").arg(muted));
    m_titleLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none;").arg(muted));
    m_subtitleLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none;").arg(muted));
}
