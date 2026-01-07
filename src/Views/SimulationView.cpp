#include "SimulationView.h"
#include "SimulationModel.h"

#include <QBrush>

/* ============================================================
 *  Konstruktor
 * ============================================================ */
SimulationView::SimulationView(
    SimulationModel* model,
    QWidget* parent
    )
    : QGraphicsView(parent),
    m_model(model),
    m_scene(new QGraphicsScene(this))
{
    setScene(m_scene);

    // Ustawienia wydajnościowe
    setRenderHint(QPainter::Antialiasing, false);
    setCacheMode(CacheBackground);
    setViewportUpdateMode(BoundingRectViewportUpdate);
}

/* ============================================================
 *  Kolory stanów komórek
 * ============================================================ */
QColor SimulationView::getColorForState(CellState state) const
{
    switch (state) {
    case Healthy: return QColor(0, 150, 0);   // Zdrowa roślinność
    case Ignited: return QColor(255, 140, 0); // Zapłon
    case Burning: return QColor(255, 69, 0);  // Płonąca
    case Burned:  return QColor(40, 40, 40);  // Spalona
    }

    return Qt::white;
}

/* ============================================================
 *  Inicjalizacja widoku mapy
 * ============================================================ */
void SimulationView::initializeView(int mapSize)
{
    m_scene->clear();
    m_cellItems.clear();

    m_scene->setSceneRect(
        0,
        0,
        mapSize * CELL_SIZE_PX,
        mapSize * CELL_SIZE_PX
        );

    for (int x = 0; x < mapSize; ++x) {
        for (int y = 0; y < mapSize; ++y) {

            QPoint cellPos(x, y);

            QGraphicsRectItem* rect = new QGraphicsRectItem(
                x * CELL_SIZE_PX,
                y * CELL_SIZE_PX,
                CELL_SIZE_PX,
                CELL_SIZE_PX
                );

            // Stan początkowy: Healthy
            rect->setBrush(getColorForState(Healthy));
            rect->setPen(Qt::NoPen);

            m_scene->addItem(rect);
            m_cellItems.insert(cellPos, rect);
        }
    }

    // Opcjonalnie:
    // fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}

/* ============================================================
 *  Aktualizacja stanu pojedynczej komórki
 * ============================================================ */
void SimulationView::handleCellStateChange(
    int x,
    int y,
    CellState newState
    )
{
    const QPoint cellPos(x, y);

    auto it = m_cellItems.find(cellPos);
    if (it != m_cellItems.end()) {
        it.value()->setBrush(getColorForState(newState));
    }
}
