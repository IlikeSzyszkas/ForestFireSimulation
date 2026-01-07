#ifndef SIMULATIONVIEW_H
#define SIMULATIONVIEW_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QMap>
#include <QPoint>

#include "Cell.h"

/* ============================================================
 *  Widok graficzny symulacji (mapa komórek)
 * ============================================================ */

// Deklaracja wyprzedzająca – logika w SimulationModel
class SimulationModel;

class SimulationView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit SimulationView(
        SimulationModel* model,
        QWidget* parent = nullptr
        );

    /* ------------------------------------------------------------
     *  Inicjalizacja i wizualizacja
     * ------------------------------------------------------------ */
    void initializeView(int mapSize);
    QColor getColorForState(CellState state) const;

public slots:
    void handleCellStateChange(int x, int y, CellState newState);

private:
    SimulationModel* m_model;
    QGraphicsScene*  m_scene;

    QMap<QPoint, QGraphicsRectItem*> m_cellItems;

    // Graficzny rozmiar pojedynczej komórki (px)
    static constexpr int CELL_SIZE_PX = 5;
};

#endif // SIMULATIONVIEW_H
