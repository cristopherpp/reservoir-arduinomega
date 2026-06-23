#pragma once

#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>

class SparklineWidget : public QWidget {
    Q_OBJECT

public:
    explicit SparklineWidget(const QString &title = QString(), const QString &unit = QString(), QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setUnit(const QString &unit);
    void setAccentColor(const QColor &color);
    void addPoint(double value);
    void clear();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QString m_unit;
    QColor m_accent;
    QVector<double> m_points;
    int m_maxPoints = 300;
};
