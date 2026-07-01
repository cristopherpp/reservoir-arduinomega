#pragma once

#include "CsvLogger.h"
#include "TelemetrySample.h"

#include <QColor>
#include <QMainWindow>
#include <QString>
#include <QVector>

class MetricCard;
class ReservoirViewWidget;
class SerialTelemetryClient;
class SimulationGenerator;
class SparklineWidget;
class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QLabel;
class QPushButton;
class QSplitter;
class QTextEdit;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void connectSerial();
    void disconnectSerial();
    void toggleSimulation();
    void toggleFreeze();
    void clearVisualHistory();
    void exportCsv();
    void handleSample(const TelemetrySample &sample);
    void appendRawLine(const QString &line);
    void appendParseError(const QString &message);
    void updateConnectionStatus(const QString &status);
    void refreshPorts();

private:
    QWidget *buildTopBar();
    QWidget *buildMainPanels();
    QWidget *buildMathPanel();
    QWidget *buildBottomPanel();
    MetricCard *makeCard(const QString &title, const QString &unit);
    void setupShortcuts();
    void updateMetrics(const TelemetrySample &sample);
    void updateMathPanel(const TelemetrySample &sample);
    void updateSparklines(const TelemetrySample &sample);
    void setStatusPill(const QString &text, const QColor &color);
    void setButtonsForMode();
    void applyResponsiveLayout();
    void rebuildCardGrid(int columns);
    void rebuildSparklineGrid(int columns);
    QString stateToSpanish(const QString &state) const;
    QString numberOrDash(double value, int decimals) const;
    QString timeOrDash(double value) const;

    SerialTelemetryClient *m_serial = nullptr;
    SimulationGenerator *m_simulation = nullptr;
    ReservoirViewWidget *m_reservoirView = nullptr;
    QSplitter *m_mainSplitter = nullptr;
    QGridLayout *m_cardsLayout = nullptr;
    QGridLayout *m_sparklineLayout = nullptr;
    CsvLogger m_csvLogger;

    QComboBox *m_portCombo = nullptr;
    QDoubleSpinBox *m_offsetSpin = nullptr;
    QLabel *m_statusPill = nullptr;
    QLabel *m_samplesLabel = nullptr;
    QPushButton *m_connectButton = nullptr;
    QPushButton *m_disconnectButton = nullptr;
    QPushButton *m_simulationButton = nullptr;
    QPushButton *m_freezeButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QPushButton *m_clearButton = nullptr;
    QTextEdit *m_console = nullptr;
    QLabel *m_mathText = nullptr;
    QLabel *m_liveSubstitution = nullptr;

    MetricCard *m_heightCard = nullptr;
    MetricCard *m_distanceCard = nullptr;
    MetricCard *m_volumeCard = nullptr;
    MetricCard *m_capacityCard = nullptr;
    MetricCard *m_percentCard = nullptr;
    MetricCard *m_flowCard = nullptr;
    MetricCard *m_overflowCard = nullptr;
    MetricCard *m_areaCard = nullptr;
    MetricCard *m_stateCard = nullptr;

    SparklineWidget *m_heightSpark = nullptr;
    SparklineWidget *m_volumeSpark = nullptr;
    SparklineWidget *m_flowSpark = nullptr;
    SparklineWidget *m_percentSpark = nullptr;

    QVector<MetricCard *> m_metricCards;
    QVector<SparklineWidget *> m_sparklines;
    int m_cardColumns = 0;
    int m_sparklineColumns = 0;

    bool m_frozen = false;
};
