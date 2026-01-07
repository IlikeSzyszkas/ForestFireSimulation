#ifndef SIMULATIONMODEL_H
#define SIMULATIONMODEL_H

#include <QObject>
#include <QVector>
#include <QMap>
#include <QPoint>
#include <QRandomGenerator>

#include "Cell.h"
#include "FirePropagation.h"
#include "DataStructures.h"

/* ============================================================
 *  Pomocnicze porównanie punktów (do QMap / QSet)
 * ============================================================ */
inline bool operator<(const QPoint& a, const QPoint& b)
{
    return (a.x() < b.x()) ||
           (a.x() == b.x() && a.y() < b.y());
}

/* ============================================================
 *  Model symulacji – logika rozprzestrzeniania ognia
 * ============================================================ */
class SimulationModel : public QObject
{
    Q_OBJECT

public:
    explicit SimulationModel(QObject* parent = nullptr);
    ~SimulationModel();

    /* ------------------------------------------------------------
     *  Sterowanie symulacją
     * ------------------------------------------------------------ */
    void initialize(const SimulationSettings& settings);
    bool isSimulationActive() const;

    /* ------------------------------------------------------------
     *  Gettery / statystyki
     * ------------------------------------------------------------ */
    CellState getCellState(int x, int y) const;
    int getMapSize() const { return m_settings.mapSize; }
    int getCurrentTime() const { return m_currentTime; }
    int getTotalBurnedCount() const { return m_totalBurnedCount; }

    double getBurnedAreaHa() const
    {
        return m_totalBurnedCount *
               (m_settings.cellSizeMeters * m_settings.cellSizeMeters)
               / 10000.0;
    }

    const SimulationSettings& getSettings() const;

public slots:
    // Wykonuje jeden krok (iterację) symulacji
    void stepSimulation();

signals:
    void simulationStepCompleted(int currentTime);
    void cellStateChanged(int x, int y, CellState newState);
    void simulationFinished();

private:
    /* ------------------------------------------------------------
     *  Dane symulacji
     * ------------------------------------------------------------ */
    SimulationSettings m_settings;
    QVector<QVector<Cell*>> m_grid;

    int m_currentTime;
    int m_totalBurnedCount;

    QVector<QPoint> m_burningCells;
    QMap<QPoint, int> m_burningTimeRemaining;

    QRandomGenerator m_rng;
    int m_stepsToBurnout;

    /* ------------------------------------------------------------
     *  Metody pomocnicze
     * ------------------------------------------------------------ */
    void attemptIgnite(Cell* neighbor, Cell* source);
    QVector<Cell*> getNeighbors(int x, int y);
};

#endif // SIMULATIONMODEL_H
