#ifndef RESULTSWIDGET_H
#define RESULTSWIDGET_H

#include <QWidget>

/* ============================================================
 *  Widok wyników symulacji
 * ============================================================ */

namespace Ui {
class ResultsWidget;
}

// Deklaracje wyprzedzające (ograniczenie zależności)
class SimulationView;
class DataInputWidget;

class ResultsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ResultsWidget(
        SimulationView* simulationView,
        DataInputWidget* dataInputWidget,
        QWidget* parent = nullptr
        );

    ~ResultsWidget();

    /* ------------------------------------------------------------
     *  Prezentacja wyników
     * ------------------------------------------------------------ */
    void displayResults(
        double burnedAreaHa,
        double burnedPercent,
        int durationMin,
        double avgIntensity,
        int mapSize
        );

private slots:
    void on_newSimulationButton_clicked();

private:
    Ui::ResultsWidget* ui;

    /* ------------------------------------------------------------
     *  Referencje do istniejących widoków
     * ------------------------------------------------------------ */
    SimulationView*  m_simulationView;
    DataInputWidget* m_dataInputWidget;

    // Renderowanie końcowego stanu mapy
    void displayFinalMap();
};

#endif // RESULTSWIDGET_H
