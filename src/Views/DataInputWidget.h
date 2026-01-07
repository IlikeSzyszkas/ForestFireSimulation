#ifndef DATAINPUTWIDGET_H
#define DATAINPUTWIDGET_H

#include <QWidget>

#include "DataStructures.h"

/* ============================================================
 *  Widget wprowadzania danych symulacji
 * ============================================================ */

namespace Ui {
class DataInputWidget;
}

class DataInputWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DataInputWidget(QWidget* parent = nullptr);
    ~DataInputWidget();

    /* ------------------------------------------------------------
     *  Pobranie ustawień z interfejsu
     * ------------------------------------------------------------ */
    SimulationSettings getSettings() const;

signals:
    void simulationRequested();

private slots:
    void on_startButton_clicked();

private:
    Ui::DataInputWidget* ui;

    /* ------------------------------------------------------------
     *  Mapowanie danych z UI
     * ------------------------------------------------------------ */
    CellAttributes::FuelSpecies getSelectedSpecies() const;
    CellAttributes::FuelSpecies mapStringToSpecies(
        const QString& speciesName
        ) const;
};

#endif // DATAINPUTWIDGET_H
