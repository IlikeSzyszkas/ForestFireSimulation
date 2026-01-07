#include "MainWindow.h"
#include "ui_MainWindow.h" // Zawiera definicję klasy Ui::MainWindow
#include "ui_ResultsWidget.h"
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QDebug>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Inicjalizacja komponentów
    m_simulationModel = new SimulationModel(this);
    m_dataInputWidget = new DataInputWidget(this);
    m_simulationView = new SimulationView(m_simulationModel, this);
    m_resultsWidget = new ResultsWidget(this);
    m_timer = new QTimer(this);
    m_timer->setSingleShot(false);

    // --- Konfiguracja Interfejsu (QStackedWidget) ---
    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    QStackedWidget* stack = new QStackedWidget(central);
    stack->addWidget(m_dataInputWidget); // Index 0: Wprowadzanie Danych
    stack->addWidget(m_simulationView);  // Index 1: Symulacja
    stack->addWidget(m_resultsWidget);   // Index 2: Wyniki
    mainLayout->addWidget(stack);

    stack->setCurrentIndex(0);
    setWindowTitle("Symulacja i Wizualizacja Pożarów Lasu");

    // --- Połączenia Sygnałów/Slotów ---
    // 1. Uruchomienie symulacji z widgetu wejściowego
    connect(m_dataInputWidget, &DataInputWidget::simulationRequested, this, &MainWindow::startSimulation);

    // 2. Sterowanie krokiem symulacji (Timer -> Model)
    connect(m_timer, &QTimer::timeout, m_simulationModel, &SimulationModel::stepSimulation);

    // 3. Aktualizacja widoku (Model -> Controller/View)
    connect(m_simulationModel, &SimulationModel::simulationStepCompleted, this, &MainWindow::updateVisualization);
    connect(m_simulationModel, &SimulationModel::cellStateChanged, m_simulationView, &SimulationView::handleCellStateChange);

    // 4. Zakończenie symulacji (Model -> Controller)
    connect(m_simulationModel, &SimulationModel::simulationFinished, this, &MainWindow::simulationFinished);

    // Domyślna prędkość (Rzeczywisty 1x)
    setSimulationSpeed(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setSimulationSpeed(int mode) {
    int interval = 1000; // Domyślnie 1s = 1min
    switch (mode) {
    case 0: interval = 1000; break; // Rzeczywisty (1x)
    case 1: interval = 500;  break; // x2
    case 2: interval = 200;  break; // x5
    case 3: interval = 100;  break; // x10
    case 4: interval = 0;    break; // Pomiń (natychmiast, wymaga specjalnej obsługi w startSimulation)
    default: interval = 1000; break;
    }
    m_timer->setInterval(interval);
}

void MainWindow::startSimulation() {
    // 1. Pobranie ustawień
    SimulationSettings settings = m_dataInputWidget->getSettings();
    m_simulationModel->initialize(settings);
    m_simulationView->initializeView(settings.mapSize);

    // 2. Przełącz na widok symulacji
    QStackedWidget* stack = qobject_cast<QStackedWidget*>(centralWidget()->layout()->itemAt(0)->widget());
    if (stack) stack->setCurrentIndex(1);

    // 3. Obsługa trybu "Pomiń"
    if (m_timer->interval() == 0) {
        // Oblicz wszystko natychmiast
        while (m_simulationModel->isSimulationActive()) {
            m_simulationModel->stepSimulation();
            // Wizualizacja jest aktualizowana przez sygnały/sloty,
            // ale w trybie pominięcia może być wolniejsza, jeśli jest duża mapa.
            // Można tu pominąć sygnały do widoku i zaktualizować go tylko na końcu.
        }
        simulationFinished();
    } else {
        // Uruchom Timer dla trybów rzeczywistych/przyspieszonych
        m_timer->start();
    }
    ui->statusBar->showMessage("Symulacja w toku...");
}

void MainWindow::updateVisualization(int currentTime) {
    // Aktualizacja statusu
    double mapSize = m_simulationModel->getMapSize();
    double totalCells = mapSize * mapSize;
    double burnedCells = m_simulationModel->getTotalBurnedCount();

    QString status = QString("Czas: %1 min | Powierzchnia spalona: %2 ha (%3%)")
                         .arg(currentTime)
                         .arg(m_simulationModel->getBurnedAreaHa(), 0, 'f', 2)
                         .arg(100.0 * burnedCells / totalCells, 0, 'f', 2);
    ui->statusBar->showMessage(status);
}

void MainWindow::simulationFinished() {
    m_timer->stop();
    ui->statusBar->showMessage("Symulacja zakończona.");
    showResults();
}

void MainWindow::showResults() {
    // 1. Obliczenie statystyk końcowych
    int duration = m_simulationModel->getCurrentTime();
    int totalBurnedCells = m_simulationModel->getTotalBurnedCount();
    double burnedArea = m_simulationModel->getBurnedAreaHa();
    int mapSize = m_simulationModel->getMapSize();
    double totalArea = mapSize * mapSize * m_simulationModel->getSettings().cellSizeMeters * m_simulationModel->getSettings().cellSizeMeters / 10000.0;

    double burnedPercent = (totalArea > 0) ? (burnedArea / totalArea) * 100.0 : 0.0;
    double intensity = (duration > 0) ? (burnedArea / duration) : 0.0; // ha/min

    // 2. Wyświetlenie wyników
    m_resultsWidget->displayResults(
        burnedArea,
        burnedPercent,
        duration,
        intensity,
        mapSize
        );

    // 3. Przełącz na widok wyników
    QStackedWidget* stack = qobject_cast<QStackedWidget*>(centralWidget()->layout()->itemAt(0)->widget());
    if (stack) stack->setCurrentIndex(2);
}
