#include "MainWindow.h"

#include "FlowLayout.h"
#include "MetricCard.h"
#include "ReservoirMath.h"
#include "ReservoirViewWidget.h"
#include "SerialTelemetryClient.h"
#include "SimulationGenerator.h"
#include "SparklineWidget.h"
#include "Theme.h"

#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QScrollArea>
#include <QShortcut>
#include <QSizePolicy>
#include <QSplitter>
#include <QTextEdit>
#include <QTextCursor>
#include <QVBoxLayout>

#include <cmath>

namespace {
QFrame *panelFrame()
{
    auto *frame = new QFrame();
    frame->setProperty("panel", true);
    return frame;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_serial(new SerialTelemetryClient(this))
    , m_simulation(new SimulationGenerator(this))
{
    setWindowTitle(QStringLiteral("Reservorio Inteligente"));
    resize(1640, 980);
    setMinimumSize(760, 560);
    setStyleSheet(Theme::appStyleSheet());

    auto *root = new QWidget(this);
    root->setMinimumSize(720, 0);
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(22);
    rootLayout->addWidget(buildTopBar(), 0);
    rootLayout->addWidget(buildMainPanels(), 1);
    rootLayout->addWidget(buildBottomPanel(), 0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidget(root);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setCentralWidget(scrollArea);

    connect(m_serial, &SerialTelemetryClient::sampleReceived, this, &MainWindow::handleSample);
    connect(m_serial, &SerialTelemetryClient::connectionStatusChanged, this, &MainWindow::updateConnectionStatus);
    connect(m_serial, &SerialTelemetryClient::rawLineReceived, this, &MainWindow::appendRawLine);
    connect(m_serial, &SerialTelemetryClient::parseError, this, &MainWindow::appendParseError);
    connect(m_simulation, &SimulationGenerator::sampleGenerated, this, &MainWindow::handleSample);
    connect(m_simulation, &SimulationGenerator::statusChanged, this, &MainWindow::updateConnectionStatus);
    connect(m_offsetSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        m_serial->setSensorOffsetCm(value);
        m_simulation->setSensorOffsetCm(value);
    });

    refreshPorts();
    setupShortcuts();
    updateConnectionStatus(QStringLiteral("Desconectado"));
    updateMathPanel(TelemetrySample());
    applyResponsiveLayout();
    appendParseError(QStringLiteral("Sin Arduino conectado: use Modo Simulación para presentar la GUI."));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    applyResponsiveLayout();
}

QWidget *MainWindow::buildTopBar()
{
    auto *frame = panelFrame();
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(26, 22, 26, 22);
    layout->setSpacing(18);

    auto *titleBlock = new QWidget(frame);
    auto *titleLayout = new QVBoxLayout(titleBlock);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(3);

    auto *title = new QLabel(QStringLiteral("Reservorio Inteligente"), titleBlock);
    QFont titleFont = title->font();
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    title->setFont(titleFont);
    titleLayout->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("Sistema de telemetría IoT basado en Cálculo II"), titleBlock);
    subtitle->setProperty("muted", true);
    titleLayout->addWidget(subtitle);

    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(18);
    titleRow->addWidget(titleBlock, 1);

    m_statusPill = new QLabel(frame);
    m_statusPill->setMinimumWidth(160);
    m_statusPill->setAlignment(Qt::AlignCenter);
    titleRow->addWidget(m_statusPill, 0, Qt::AlignRight | Qt::AlignVCenter);
    layout->addLayout(titleRow);

    auto *controls = new QWidget(frame);
    auto *controlsLayout = new FlowLayout(controls, 0, 12, 12);

    m_portCombo = new QComboBox(frame);
    m_portCombo->setMinimumWidth(170);
    m_portCombo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    controlsLayout->addWidget(m_portCombo);

    m_offsetSpin = new QDoubleSpinBox(frame);
    m_offsetSpin->setRange(0.0, 20.0);
    m_offsetSpin->setDecimals(2);
    m_offsetSpin->setSuffix(QStringLiteral(" cm desfase"));
    m_offsetSpin->setValue(ReservoirMath::DefaultSensorOffsetCm);
    m_offsetSpin->setToolTip(QStringLiteral("Desfase inicial del sensor HC-SR04"));
    m_offsetSpin->setMinimumWidth(168);
    m_offsetSpin->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    controlsLayout->addWidget(m_offsetSpin);

    m_connectButton = new QPushButton(QStringLiteral("Conectar"), frame);
    m_connectButton->setProperty("accent", true);
    m_connectButton->setMinimumWidth(118);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::connectSerial);
    controlsLayout->addWidget(m_connectButton);

    m_disconnectButton = new QPushButton(QStringLiteral("Desconectar"), frame);
    m_disconnectButton->setMinimumWidth(132);
    connect(m_disconnectButton, &QPushButton::clicked, this, &MainWindow::disconnectSerial);
    controlsLayout->addWidget(m_disconnectButton);

    m_simulationButton = new QPushButton(QStringLiteral("Modo Simulación"), frame);
    m_simulationButton->setMinimumWidth(158);
    connect(m_simulationButton, &QPushButton::clicked, this, &MainWindow::toggleSimulation);
    controlsLayout->addWidget(m_simulationButton);

    m_freezeButton = new QPushButton(QStringLiteral("Congelar"), frame);
    m_freezeButton->setMinimumWidth(118);
    connect(m_freezeButton, &QPushButton::clicked, this, &MainWindow::toggleFreeze);
    controlsLayout->addWidget(m_freezeButton);

    m_exportButton = new QPushButton(QStringLiteral("Exportar CSV"), frame);
    m_exportButton->setMinimumWidth(132);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    controlsLayout->addWidget(m_exportButton);

    layout->addWidget(controls);

    return frame;
}

QWidget *MainWindow::buildMainPanels()
{
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->setChildrenCollapsible(false);
    m_mainSplitter->setHandleWidth(14);

    m_reservoirView = new ReservoirViewWidget(m_mainSplitter);
    m_reservoirView->setMinimumWidth(330);
    m_reservoirView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_mainSplitter->addWidget(m_reservoirView);

    auto *cardsFrame = panelFrame();
    cardsFrame->setMinimumWidth(320);
    m_cardsLayout = new QGridLayout(cardsFrame);
    m_cardsLayout->setContentsMargins(20, 20, 20, 20);
    m_cardsLayout->setHorizontalSpacing(18);
    m_cardsLayout->setVerticalSpacing(18);

    m_heightCard = makeCard(QStringLiteral("Altura actual"), QStringLiteral("cm"));
    m_distanceCard = makeCard(QStringLiteral("Distancia sensor"), QStringLiteral("cm"));
    m_volumeCard = makeCard(QStringLiteral("Volumen actual"), QStringLiteral("mL"));
    m_capacityCard = makeCard(QStringLiteral("Capacidad total"), QStringLiteral("mL"));
    m_percentCard = makeCard(QStringLiteral("Porcentaje de llenado"), QStringLiteral("%"));
    m_flowCard = makeCard(QStringLiteral("Caudal estimado"), QStringLiteral("mL/s"));
    m_overflowCard = makeCard(QStringLiteral("Tiempo a desbordamiento"), QStringLiteral("s"));
    m_areaCard = makeCard(QStringLiteral("Área transversal A(h)"), QStringLiteral("cm²"));
    m_stateCard = makeCard(QStringLiteral("Estado del sistema"), QString());

    m_metricCards = {m_heightCard, m_distanceCard, m_volumeCard, m_capacityCard, m_percentCard, m_flowCard, m_overflowCard, m_areaCard, m_stateCard};
    rebuildCardGrid(2);
    m_mainSplitter->addWidget(cardsFrame);

    QWidget *mathPanel = buildMathPanel();
    mathPanel->setMinimumWidth(320);
    m_mainSplitter->addWidget(mathPanel);
    m_mainSplitter->setStretchFactor(0, 3);
    m_mainSplitter->setStretchFactor(1, 4);
    m_mainSplitter->setStretchFactor(2, 3);
    m_mainSplitter->setSizes({430, 620, 430});
    return m_mainSplitter;
}

QWidget *MainWindow::buildMathPanel()
{
    auto *frame = panelFrame();
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(18);

    auto *title = new QLabel(QStringLiteral("Motor Matemático"), frame);
    QFont titleFont = title->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    m_mathText = new QLabel(frame);
    m_mathText->setTextFormat(Qt::PlainText);
    m_mathText->setWordWrap(true);
    m_mathText->setText(QStringLiteral(
        "Modelo geométrico\n"
        "r(h)=3√(1+(h−7.5)²/36)\n\n"
        "Motor de integración\n"
        "V(h)=π[9h+((h−7.5)³+421.875)/12]\n"
        "A(h)=π[9+(h−7.5)²/4]\n\n"
        "Estimación dinámica\n"
        "Q≈ΔV/Δt\n\n"
        "Predicción de desbordamiento\n"
        "t_overflow=(Vmax−V)/Q"));
    layout->addWidget(m_mathText);

    auto *separator = new QFrame(frame);
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet(QStringLiteral("color: #29413A; background: #29413A;"));
    layout->addWidget(separator);

    auto *liveTitle = new QLabel(QStringLiteral("Sustitución en tiempo real"), frame);
    liveTitle->setProperty("muted", true);
    layout->addWidget(liveTitle);

    m_liveSubstitution = new QLabel(frame);
    m_liveSubstitution->setWordWrap(true);
    m_liveSubstitution->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_liveSubstitution, 1);

    auto *project = new QLabel(QStringLiteral("Arduino Mega + HC-SR04\nPUCE-SI\nCálculo II + Sistemas IoT"), frame);
    project->setProperty("muted", true);
    layout->addWidget(project);

    return frame;
}

QWidget *MainWindow::buildBottomPanel()
{
    auto *container = new QWidget(this);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto *chartRow = new QWidget(container);
    m_sparklineLayout = new QGridLayout(chartRow);
    m_sparklineLayout->setContentsMargins(0, 0, 0, 0);
    m_sparklineLayout->setHorizontalSpacing(18);
    m_sparklineLayout->setVerticalSpacing(18);

    m_heightSpark = new SparklineWidget(QStringLiteral("Altura vs tiempo"), QStringLiteral("cm"), chartRow);
    m_volumeSpark = new SparklineWidget(QStringLiteral("Volumen vs tiempo"), QStringLiteral("mL"), chartRow);
    m_flowSpark = new SparklineWidget(QStringLiteral("Caudal vs tiempo"), QStringLiteral("mL/s"), chartRow);
    m_percentSpark = new SparklineWidget(QStringLiteral("Porcentaje vs tiempo"), QStringLiteral("%"), chartRow);
    m_heightSpark->setAccentColor(QColor(Theme::Cyan));
    m_volumeSpark->setAccentColor(QColor(Theme::Green));
    m_flowSpark->setAccentColor(QColor(Theme::Orange));
    m_percentSpark->setAccentColor(QColor("#C8FF8A"));

    m_sparklines = {m_heightSpark, m_volumeSpark, m_flowSpark, m_percentSpark};
    rebuildSparklineGrid(4);
    layout->addWidget(chartRow);

    auto *consoleFrame = panelFrame();
    auto *consoleLayout = new QVBoxLayout(consoleFrame);
    consoleLayout->setContentsMargins(18, 16, 18, 16);
    consoleLayout->setSpacing(12);

    auto *consoleHeader = new QHBoxLayout();
    auto *consoleTitle = new QLabel(QStringLiteral("Consola serial y eventos"), consoleFrame);
    QFont consoleFont = consoleTitle->font();
    consoleFont.setBold(true);
    consoleTitle->setFont(consoleFont);
    consoleHeader->addWidget(consoleTitle);
    consoleHeader->addStretch(1);

    m_samplesLabel = new QLabel(QStringLiteral("0 muestras"), consoleFrame);
    m_samplesLabel->setProperty("muted", true);
    consoleHeader->addWidget(m_samplesLabel);

    m_clearButton = new QPushButton(QStringLiteral("Limpiar"), consoleFrame);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::clearVisualHistory);
    consoleHeader->addWidget(m_clearButton);
    consoleLayout->addLayout(consoleHeader);

    m_console = new QTextEdit(consoleFrame);
    m_console->setReadOnly(true);
    m_console->setMaximumHeight(108);
    consoleLayout->addWidget(m_console);
    layout->addWidget(consoleFrame);

    return container;
}

MetricCard *MainWindow::makeCard(const QString &title, const QString &unit)
{
    auto *card = new MetricCard(title, unit, this);
    card->setMinimumWidth(230);
    card->setState(QStringLiteral("NORMAL"));
    return card;
}

void MainWindow::applyResponsiveLayout()
{
    const int w = width();

    if (m_mainSplitter) {
        const Qt::Orientation desired = w < 1120 ? Qt::Vertical : Qt::Horizontal;
        if (m_mainSplitter->orientation() != desired) {
            m_mainSplitter->setOrientation(desired);
            if (desired == Qt::Vertical) {
                m_mainSplitter->setSizes({470, 520, 360});
            } else {
                m_mainSplitter->setSizes({430, 620, 430});
            }
        }
    }

    const int cardColumns = w < 860 ? 1 : 2;
    if (cardColumns != m_cardColumns) {
        rebuildCardGrid(cardColumns);
    }

    int sparklineColumns = 4;
    if (w < 860) {
        sparklineColumns = 1;
    } else if (w < 1380) {
        sparklineColumns = 2;
    }
    if (sparklineColumns != m_sparklineColumns) {
        rebuildSparklineGrid(sparklineColumns);
    }
}

void MainWindow::rebuildCardGrid(int columns)
{
    if (!m_cardsLayout || columns <= 0) {
        return;
    }

    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) {
        delete item;
    }

    for (int i = 0; i < m_metricCards.size(); ++i) {
        const int row = i / columns;
        const int column = i % columns;
        m_cardsLayout->addWidget(m_metricCards.at(i), row, column);
    }

    for (int column = 0; column < 2; ++column) {
        m_cardsLayout->setColumnStretch(column, column < columns ? 1 : 0);
    }
    m_cardColumns = columns;
}

void MainWindow::rebuildSparklineGrid(int columns)
{
    if (!m_sparklineLayout || columns <= 0) {
        return;
    }

    while (QLayoutItem *item = m_sparklineLayout->takeAt(0)) {
        delete item;
    }

    for (int i = 0; i < m_sparklines.size(); ++i) {
        m_sparklines.at(i)->setMinimumWidth(columns == 1 ? 260 : 220);
        const int row = i / columns;
        const int column = i % columns;
        m_sparklineLayout->addWidget(m_sparklines.at(i), row, column);
    }

    for (int column = 0; column < 4; ++column) {
        m_sparklineLayout->setColumnStretch(column, column < columns ? 1 : 0);
    }
    m_sparklineColumns = columns;
}

void MainWindow::setupShortcuts()
{
    auto *f11 = new QShortcut(QKeySequence(QStringLiteral("F11")), this);
    connect(f11, &QShortcut::activated, this, [this]() {
        isFullScreen() ? showNormal() : showFullScreen();
    });

    auto *space = new QShortcut(QKeySequence(QStringLiteral("Space")), this);
    connect(space, &QShortcut::activated, this, &MainWindow::toggleFreeze);

    auto *s = new QShortcut(QKeySequence(QStringLiteral("S")), this);
    connect(s, &QShortcut::activated, this, &MainWindow::toggleSimulation);

    auto *c = new QShortcut(QKeySequence(QStringLiteral("C")), this);
    connect(c, &QShortcut::activated, this, &MainWindow::clearVisualHistory);
}

void MainWindow::connectSerial()
{
    if (m_simulation->isRunning()) {
        m_simulation->stop();
    }
    m_serial->setSensorOffsetCm(m_offsetSpin->value());
    m_serial->connectToPort(m_portCombo->currentText(), 115200);
    setButtonsForMode();
}

void MainWindow::disconnectSerial()
{
    m_serial->disconnectFromPort();
    setButtonsForMode();
}

void MainWindow::toggleSimulation()
{
    if (m_simulation->isRunning()) {
        m_simulation->stop();
    } else {
        m_serial->disconnectFromPort();
        m_simulation->setSensorOffsetCm(m_offsetSpin->value());
        m_simulation->start();
    }
    setButtonsForMode();
}

void MainWindow::toggleFreeze()
{
    m_frozen = !m_frozen;
    m_freezeButton->setText(m_frozen ? QStringLiteral("Descongelar") : QStringLiteral("Congelar"));
    appendParseError(m_frozen ? QStringLiteral("Actualización visual congelada. El CSV sigue registrando datos.") : QStringLiteral("Actualización visual reanudada."));
}

void MainWindow::clearVisualHistory()
{
    m_heightSpark->clear();
    m_volumeSpark->clear();
    m_flowSpark->clear();
    m_percentSpark->clear();
    m_reservoirView->clear();
    m_console->clear();
    appendParseError(QStringLiteral("Historial visual limpiado. El historial CSV se mantiene hasta cerrar la sesión."));
}

void MainWindow::exportCsv()
{
    const QString defaultName = QStringLiteral("reservorio_%1.csv").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Exportar CSV"), defaultName, QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    QString errorMessage;
    if (!m_csvLogger.exportToFile(path, &errorMessage)) {
        QMessageBox::warning(this, QStringLiteral("Exportación CSV"), QStringLiteral("No se pudo exportar el CSV: %1").arg(errorMessage));
        return;
    }
    appendParseError(QStringLiteral("CSV exportado: %1").arg(path));
}

void MainWindow::handleSample(const TelemetrySample &sample)
{
    m_csvLogger.addSample(sample);
    m_samplesLabel->setText(QStringLiteral("%1 muestras").arg(m_csvLogger.count()));

    if (m_frozen) {
        return;
    }

    m_reservoirView->setSample(sample);
    updateMetrics(sample);
    updateMathPanel(sample);
    updateSparklines(sample);
}

void MainWindow::appendRawLine(const QString &line)
{
    if (!m_console) {
        return;
    }
    m_console->append(QStringLiteral("<span style='color:#42F2E8'>SER</span> %1").arg(line.toHtmlEscaped()));
    if (m_console->document()->blockCount() > 140) {
        QTextCursor cursor(m_console->document());
        cursor.movePosition(QTextCursor::Start);
        cursor.select(QTextCursor::BlockUnderCursor);
        cursor.removeSelectedText();
        cursor.deleteChar();
    }
    m_console->verticalScrollBar()->setValue(m_console->verticalScrollBar()->maximum());
}

void MainWindow::appendParseError(const QString &message)
{
    if (!m_console) {
        return;
    }
    m_console->append(QStringLiteral("<span style='color:#F4D35E'>SIS</span> %1").arg(message.toHtmlEscaped()));
    m_console->verticalScrollBar()->setValue(m_console->verticalScrollBar()->maximum());
}

void MainWindow::updateConnectionStatus(const QString &status)
{
    if (status == QStringLiteral("Conectado")) {
        setStatusPill(QStringLiteral("Conectado"), QColor(Theme::Green));
    } else if (status == QStringLiteral("Modo simulación")) {
        setStatusPill(QStringLiteral("Modo simulación"), QColor(Theme::Cyan));
    } else {
        setStatusPill(QStringLiteral("Desconectado"), QColor(Theme::Gray));
    }
    setButtonsForMode();
}

void MainWindow::refreshPorts()
{
    const QString previous = m_portCombo->currentText();
    m_portCombo->clear();
    m_portCombo->addItems(SerialTelemetryClient::availablePorts());
    const int defaultIndex = m_portCombo->findText(previous.isEmpty() ? QStringLiteral("/dev/ttyUSB0") : previous);
    if (defaultIndex >= 0) {
        m_portCombo->setCurrentIndex(defaultIndex);
    }
}

void MainWindow::updateMetrics(const TelemetrySample &sample)
{
    const QString state = sample.state.isEmpty() ? QStringLiteral("SENSOR_ERROR") : sample.state;
    const QString stateText = stateToSpanish(state);

    for (MetricCard *card : {m_heightCard, m_distanceCard, m_volumeCard, m_capacityCard, m_percentCard, m_flowCard, m_overflowCard, m_areaCard, m_stateCard}) {
        card->setState(state);
    }

    m_heightCard->setNumericValue(sample.heightCm, 2, QStringLiteral("Altura de agua calculada"));
    m_distanceCard->setNumericValue(sample.distanceCm, 2, QStringLiteral("Lectura cruda del HC-SR04"));
    m_volumeCard->setNumericValue(sample.volumeMl, 1, QStringLiteral("Volumen por integración"));
    m_capacityCard->setNumericValue(sample.capacityMl, 2, QStringLiteral("Capacidad hiperbólica total"));
    m_percentCard->setNumericValue(sample.percent, 1, QStringLiteral("Porcentaje de llenado"));
    m_flowCard->setNumericValue(sample.flowMlS, 2, QStringLiteral("Q≈ΔV/Δt"));
    m_overflowCard->setValue(timeOrDash(sample.timeToOverflowS), QStringLiteral("Predicción de desbordamiento"));
    m_areaCard->setNumericValue(sample.areaCm2, 2, QStringLiteral("Área transversal instantánea"));
    m_stateCard->setValue(stateText, sample.sensorOk ? QStringLiteral("Sensor operativo") : QStringLiteral("Error de sensor"));
}

void MainWindow::updateMathPanel(const TelemetrySample &sample)
{
    const QString h = numberOrDash(sample.heightCm, 2);
    const QString v = numberOrDash(sample.volumeMl, 1);
    const QString q = numberOrDash(sample.flowMlS, 2);
    const QString t = timeOrDash(sample.timeToOverflowS);
    const QString expression = std::isfinite(sample.heightCm)
        ? QStringLiteral("V(%1)=π[9(%1)+((%1−7.5)³+421.875)/12]").arg(QString::number(sample.heightCm, 'f', 2))
        : QStringLiteral("V(h)=π[9h+((h−7.5)³+421.875)/12]");

    m_liveSubstitution->setText(QStringLiteral(
        "h = %1 cm\n"
        "%2\n"
        "V ≈ %3 mL\n"
        "Q ≈ %4 mL/s\n"
        "t_overflow ≈ %5\n"
        "Estado: %6")
        .arg(h, expression, v, q, t, stateToSpanish(sample.state)));
}

void MainWindow::updateSparklines(const TelemetrySample &sample)
{
    m_heightSpark->addPoint(sample.heightCm);
    m_volumeSpark->addPoint(sample.volumeMl);
    m_flowSpark->addPoint(sample.flowMlS);
    m_percentSpark->addPoint(sample.percent);
}

void MainWindow::setStatusPill(const QString &text, const QColor &color)
{
    m_statusPill->setText(text);
    m_statusPill->setStyleSheet(QStringLiteral(
        "QLabel { background: rgba(%1,%2,%3,42); color: %4; border: 1px solid %4; border-radius: 13px; padding: 8px 12px; font-weight: 800; }")
        .arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.name()));
}

void MainWindow::setButtonsForMode()
{
    const bool simulation = m_simulation->isRunning();
    const bool connected = m_serial->isConnected();
    m_disconnectButton->setEnabled(connected);
    m_connectButton->setEnabled(!simulation);
    m_simulationButton->setText(simulation ? QStringLiteral("Detener Simulación") : QStringLiteral("Modo Simulación"));
}

QString MainWindow::stateToSpanish(const QString &state) const
{
    if (state == "SENSOR_ERROR") {
        return QStringLiteral("Error de sensor");
    }
    if (state == "EMPTY") {
        return QStringLiteral("Vacío");
    }
    if (state == "LOW_LEVEL") {
        return QStringLiteral("Nivel bajo");
    }
    if (state == "NORMAL") {
        return QStringLiteral("Normal");
    }
    if (state == "HIGH_LEVEL") {
        return QStringLiteral("Nivel alto");
    }
    if (state == "CRITICAL") {
        return QStringLiteral("Crítico");
    }
    if (state == "OVERFLOW_RISK") {
        return QStringLiteral("Riesgo de desbordamiento");
    }
    return QStringLiteral("--");
}

QString MainWindow::numberOrDash(double value, int decimals) const
{
    return std::isfinite(value) ? QString::number(value, 'f', decimals) : QStringLiteral("--");
}

QString MainWindow::timeOrDash(double value) const
{
    if (!std::isfinite(value)) {
        return QStringLiteral("∞");
    }
    return QStringLiteral("%1 s").arg(value, 0, 'f', 1);
}
