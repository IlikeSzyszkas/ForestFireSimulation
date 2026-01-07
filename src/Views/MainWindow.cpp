#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ui_ResultsWidget.h"

#include <QVBoxLayout>
#include <QStackedWidget>
#include <QTimer>

/* ============================================================
 *  Konstruktor / destruktor
 * ============================================================ */
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // --- Model i widoki ---
    m_simulationModel = new SimulationModel(this);
    m_dataInputWidget = new DataInputWidget(this);
    m_simulationView  = new SimulationView(m_simulationModel, this);
    m_resultsWidget   = new ResultsWidget(
        m_simulationView,
        m_dataInputWidget,
        this
        );

    m_timer = new QTimer(this);

    /* ------------------------------------------------------------
     *  Układ główny + przełączanie ekranów
     * ------------------------------------------------------------ */
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* layout = new QVBoxLayout(central);

    QStackedWidget* stack = new QStackedWidget(central);
    stack->addWidget(m_dataInputWidget); // 0 – dane wejściowe
    stack->addWidget(m_simulationView);  // 1 – symulacja
    stack->addWidget(m_resultsWidget);   // 2 – wyniki

    layout->addWidget(stack);
    stack->setCurrentIndex(0);

    /* ------------------------------------------------------------
     *  Połączenia sygnałów
     * ------------------------------------------------------------ */
    connect(
        m_dataInputWidget,
        &DataInputWidget::simulationRequested,
        this,
        &MainWindow::startSimulation
        );

    connect(
        m_timer,
        &QTimer::timeout,
        m_simulationModel,
        &SimulationModel::stepSimulation
        );

    connect(
        m_simulationModel,
        &SimulationModel::simulationStepCompleted,
        this,
        &MainWindow::updateVisualization
        );

    connect(
        m_simulationModel,
        &SimulationModel::cellStateChanged,
        m_simulationView,
        &SimulationView::handleCellStateChange
        );

    connect(
        m_simulationModel,
        &SimulationModel::simulationFinished,
        this,
        &MainWindow::simulationFinished
        );

    /* ------------------------------------------------------------
     *  Sterowanie prędkością
     * ------------------------------------------------------------ */
    setSimulationSpeed(0); // domyślnie 1x

    connect(ui->speedButton1x,  &QPushButton::clicked,
            [this](){ setSimulationSpeed(0); });

    connect(ui->speedButton2x,  &QPushButton::clicked,
            [this](){ setSimulationSpeed(1); });

    connect(ui->speedButton5x,  &QPushButton::clicked,
            [this](){ setSimulationSpeed(2); });

    connect(ui->speedButton10x, &QPushButton::clicked,
            [this](){ setSimulationSpeed(3); });

    connect(ui->speedButtonSkip,&QPushButton::clicked,
            [this](){ setSimulationSpeed(4); });
}

MainWindow::~MainWindow()
{
    delete ui;
}

/* ============================================================
 *  Prędkość symulacji
 * ============================================================ */
void MainWindow::setSimulationSpeed(int mode)
{
    int intervalMs = 1000;

    switch (mode) {
    case 0: intervalMs = 1000; break; // 1x
    case 1: intervalMs = 500;  break; // 2x
    case 2: intervalMs = 200;  break; // 5x
    case 3: intervalMs = 100;  break; // 10x
    case 4: intervalMs = 0;    break; // pomiń
    default: break;
    }

    m_timer->setInterval(intervalMs);
}

/* ============================================================
 *  Start symulacji
 * ============================================================ */
void MainWindow::startSimulation()
{
    // Pobranie ustawień z formularza
    SimulationSettings settings =
        m_dataInputWidget->getSettings();

    // Najpierw widok (tworzy komórki graficzne)
    m_simulationView->initializeView(settings.mapSize);

    // Potem model (wysyła sygnały do już istniejących elementów)
    m_simulationModel->initialize(settings);

    m_simulationView->viewport()->update();

    // Przełączenie na ekran symulacji
    auto* stack =
        qobject_cast<QStackedWidget*>(
            centralWidget()->layout()->itemAt(0)->widget()
            );
    stack->setCurrentIndex(1);

    // Tryb natychmiastowy (skip)
    if (m_timer->interval() == 0) {
        while (m_simulationModel->isSimulationActive()) {
            m_simulationModel->stepSimulation();
        }
        simulationFinished();
    } else {
        m_timer->start();
    }

    ui->statusBar->showMessage("Symulacja w toku...");
}

/* ============================================================
 *  Aktualizacja paska statusu
 * ============================================================ */
void MainWindow::updateVisualization(int currentTime)
{
    double burnedHa =
        m_simulationModel->getBurnedAreaHa();

    int mapSize =
        m_simulationModel->getMapSize();

    double burnedPercent =
        100.0 * m_simulationModel->getTotalBurnedCount()
        / (mapSize * mapSize);

    QString text = QString(
                       "Czas: %1 min | Spalone: %2 ha (%3%)"
                       ).arg(currentTime)
                       .arg(burnedHa, 0, 'f', 2)
                       .arg(burnedPercent, 0, 'f', 2);

    ui->statusBar->showMessage(text);
}

/* ============================================================
 *  Zakończenie symulacji
 * ============================================================ */
void MainWindow::simulationFinished()
{
    m_timer->stop();
    ui->statusBar->showMessage("Symulacja zakończona.");
    showResults();
}

/* ============================================================
 *  Widok wyników
 * ============================================================ */
void MainWindow::showResults()
{
    int mapSize = m_simulationModel->getMapSize();

    double cellArea =
        m_simulationModel->getSettings().cellSizeMeters
        * m_simulationModel->getSettings().cellSizeMeters;

    double totalArea =
        mapSize * mapSize * cellArea / 10000.0;

    double burnedArea =
        m_simulationModel->getBurnedAreaHa();

    double burnedPercent =
        (burnedArea / totalArea) * 100.0;

    int duration =
        m_simulationModel->getCurrentTime();

    double intensity =
        duration > 0 ? burnedArea / duration : 0.0;

    m_resultsWidget->displayResults(
        burnedArea,
        burnedPercent,
        duration,
        intensity,
        mapSize
        );

    auto* stack =
        qobject_cast<QStackedWidget*>(
            centralWidget()->layout()->itemAt(0)->widget()
            );

    stack->setCurrentIndex(2);
}
