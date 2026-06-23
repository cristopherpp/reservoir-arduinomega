#pragma once

#include <QColor>
#include <QFrame>
#include <QString>

class QLabel;

class MetricCard : public QFrame {
    Q_OBJECT

public:
    explicit MetricCard(const QString &title, const QString &unit = QString(), QWidget *parent = nullptr);

    void setValue(const QString &value, const QString &subtitle = QString());
    void setNumericValue(double value, int decimals, const QString &subtitle = QString());
    void setState(const QString &state);
    void setAccentColor(const QColor &color);

private:
    void applyStyle();

    QLabel *m_titleLabel = nullptr;
    QLabel *m_valueLabel = nullptr;
    QLabel *m_unitLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QColor m_accent;
    QString m_unit;
    QString m_state;
};
