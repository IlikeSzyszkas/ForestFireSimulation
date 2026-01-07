#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>

#include "SimulationModel.h"
#include "DataInputWidget.h"
#include "SimulationView.h"
#include "ResultsWidget.h"

/* ============================================================
 *  Główne okno aplikacji
 * ============================================================ */

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    /* ------------------------------------------------------------
     *  Sterowanie symulacją
     * ------------------------------------------------------------ */
    void startSimulation();
    void updateVisualization(int currentTime);
    void simulationFinished();

    /* ------------------------------------------------------------
     *  Prędkość symulacji
     *  0 = rzeczywisty czas
     *  1 = x2
     *  2 = x5
     *  3 = x10
     * ------------------------------------------------------------ */
    void setSimulationSpeed(int mode);

    // Przejście do widoku wyników
    void showResults();

private:
    Ui::MainWindow* ui;

    SimulationModel*  m_simulationModel;
    DataInputWidget*  m_dataInputWidget;
    SimulationView*   m_simulationView;
    ResultsWidget*    m_resultsWidget;

    QTimer* m_timer;
};

#endif // MAINWINDOW_H
