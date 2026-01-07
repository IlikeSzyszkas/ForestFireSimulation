#include "SimulationModel.h"
#include <QDebug>
#include <QDateTime>
#include <QPoint>
#include <QtMath>
#include <algorithm>

static const bool DEBUG_LOGS = false;

// Statystyki (do debugowania / analizy)
static int successfulIgnitions = 0;
static int failedIgnitions = 0;

/* ============================================================
 *  Gettery
 * ============================================================ */
const SimulationSettings& SimulationModel::getSettings() const
{
    return m_settings;
}

/* ============================================================
 *  Konstruktor / Destruktor
 * ============================================================ */
SimulationModel::SimulationModel(QObject* parent)
    : QObject(parent),
    m_currentTime(0),
    m_totalBurnedCount(0),
    m_stepsToBurnout(1)
{
    // Inicjalizacja RNG
    m_rng.seed(QDateTime::currentMSecsSinceEpoch());
}

SimulationModel::~SimulationModel()
{
    for (auto& row : m_grid) {
        qDeleteAll(row);
    }
}

/* ============================================================
 *  Inicjalizacja symulacji
 * ============================================================ */
void SimulationModel::initialize(const SimulationSettings& settings)
{
    // Sprzątanie po poprzedniej symulacji
    for (auto& row : m_grid) {
        qDeleteAll(row);
    }

    m_grid.clear();
    m_burningCells.clear();
    m_burningTimeRemaining.clear();

    m_settings = settings;
    m_currentTime = 0;
    m_totalBurnedCount = 0;

    // Obliczamy, ile kroków potrzeba na całkowite wypalenie komórki
    if (m_settings.timeStepMinutes > 0.0) {
        m_stepsToBurnout = qCeil(
            m_settings.burningDurationMinutes /
            m_settings.timeStepMinutes
            );
    } else {
        m_stepsToBurnout = 1; // zabezpieczenie
    }

    if (DEBUG_LOGS)
        qDebug() << "Steps to burnout:" << m_stepsToBurnout;

    // Tworzenie siatki
    for (int x = 0; x < settings.mapSize; ++x) {
        QVector<Cell*> row;
        for (int y = 0; y < settings.mapSize; ++y) {
            row.append(new Cell(x, y, settings.defaultAttributes));
        }
        m_grid.append(row);
    }

    // Punkt początkowego zapłonu
    const QPoint& p = settings.ignitionPoint;

    if (p.x() >= 0 && p.x() < settings.mapSize &&
        p.y() >= 0 && p.y() < settings.mapSize)
    {
        Cell* startCell = m_grid[p.x()][p.y()];
        startCell->setAttributes(settings.defaultAttributes);
        startCell->setState(Burning);

        m_burningCells.append(p);
        m_burningTimeRemaining[p] = m_stepsToBurnout;

        emit cellStateChanged(p.x(), p.y(), Burning);
    }
}

/* ============================================================
 *  Stan symulacji
 * ============================================================ */
bool SimulationModel::isSimulationActive() const
{
    return !m_burningCells.isEmpty();
}

CellState SimulationModel::getCellState(int x, int y) const
{
    if (x >= 0 && x < m_settings.mapSize &&
        y >= 0 && y < m_settings.mapSize)
    {
        return m_grid[x][y]->getState();
    }
    return Healthy;
}

/* ============================================================
 *  Pomocnicze
 * ============================================================ */

// Zwraca wszystkich sąsiadów (8 kierunków)
QVector<Cell*> SimulationModel::getNeighbors(int x, int y)
{
    QVector<Cell*> neighbors;

    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            if (dx == 0 && dy == 0) continue;

            int nx = x + dx;
            int ny = y + dy;

            if (nx >= 0 && nx < m_settings.mapSize &&
                ny >= 0 && ny < m_settings.mapSize)
            {
                neighbors.append(m_grid[nx][ny]);
            }
        }
    }

    return neighbors;
}

// Próba zapalenia jednej komórki
void SimulationModel::attemptIgnite(Cell* neighbor, Cell* source)
{
    if (neighbor->getState() != Healthy)
        return;

    double probability =
        FirePropagation::calculateProbability(
            neighbor,
            m_settings.envData,
            m_settings,
            source->x(), source->y(),
            neighbor->x(), neighbor->y()
            );

    double roll = m_rng.generateDouble();

    if (DEBUG_LOGS) {
        qDebug() << "Ignite attempt from"
                 << source->x() << source->y()
                 << "to"
                 << neighbor->x() << neighbor->y()
                 << "P =" << probability
                 << "RNG =" << roll;
    }

    if (roll < probability) {
        successfulIgnitions++;
        neighbor->setState(Ignited);
        emit cellStateChanged(neighbor->x(), neighbor->y(), Ignited);
    } else {
        failedIgnitions++;
    }
}

/* ============================================================
 *  Główna pętla symulacji
 * ============================================================ */
void SimulationModel::stepSimulation()
{
    if (!isSimulationActive()) {
        emit simulationFinished();
        return;
    }

    m_currentTime++;

    QVector<QPoint> nextBurningCells;
    QMap<QPoint, int> nextBurningTime;
    QVector<QPoint> cellsToBurnOut;

    // 1. Przetwarzamy aktualnie płonące komórki
    for (const QPoint& p : m_burningCells) {
        Cell* cell = m_grid[p.x()][p.y()];

        // Próby zapłonu sąsiadów
        for (Cell* neighbor : getNeighbors(p.x(), p.y())) {
            attemptIgnite(neighbor, cell);
        }

        // Aktualizacja czasu palenia
        int remaining = m_burningTimeRemaining.value(p) - 1;

        if (remaining > 0) {
            nextBurningCells.append(p);
            nextBurningTime[p] = remaining;
        } else {
            cellsToBurnOut.append(p);
        }
    }

    // 2. Ignited → Burning
    for (int x = 0; x < m_settings.mapSize; ++x) {
        for (int y = 0; y < m_settings.mapSize; ++y) {
            Cell* cell = m_grid[x][y];

            if (cell->getState() == Ignited) {
                cell->setState(Burning);
                nextBurningCells.append(QPoint(x, y));
                nextBurningTime[QPoint(x, y)] = m_stepsToBurnout;
                emit cellStateChanged(x, y, Burning);
            }
        }
    }

    // 3. Burning → Burned
    for (const QPoint& p : cellsToBurnOut) {
        Cell* cell = m_grid[p.x()][p.y()];
        if (cell->getState() == Burning) {
            cell->setState(Burned);
            m_totalBurnedCount++;
            emit cellStateChanged(p.x(), p.y(), Burned);
        }
    }

    // 4. Podmiana danych na następny krok
    m_burningCells = nextBurningCells;
    m_burningTimeRemaining = nextBurningTime;

    // 5. Koniec kroku
    if (m_burningCells.isEmpty()) {
        if (DEBUG_LOGS) {
            qDebug() << "Simulation finished";
            qDebug() << "Successful ignitions:" << successfulIgnitions;
            qDebug() << "Failed ignitions:" << failedIgnitions;
        }
        emit simulationFinished();
    } else {
        emit simulationStepCompleted(m_currentTime);
    }
}
