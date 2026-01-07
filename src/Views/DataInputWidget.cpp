#include "DataInputWidget.h"
#include "ui_DataInputWidget.h"
#include <QDebug>
#include <QtMath>

using FuelSpecies = CellAttributes::FuelSpecies;

/* ============================================================
 *  Konwersja kierunku:
 *  - wejście: azymut (0° = północ, zgodnie z ruchem wskazówek)
 *  - wyjście: kąt kartezjański (0° = wschód, przeciwnie do ruchu)
 * ============================================================ */
static double azimuthToCartesian(double azimuthDeg)
{
    double angle = 90.0 - azimuthDeg -180;
    angle = std::fmod(angle, 360.0);

    if (angle < 0.0)
        angle += 360.0;

    return angle;
}

/* ============================================================
 *  Konstruktor / destruktor
 * ============================================================ */
DataInputWidget::DataInputWidget(QWidget* parent)
    : QWidget(parent),
    ui(new Ui::DataInputWidget)
{
    ui->setupUi(this);
}

DataInputWidget::~DataInputWidget()
{
    delete ui;
}

/* ============================================================
 *  Mapowanie nazw gatunków na enum
 * ============================================================ */
FuelSpecies DataInputWidget::mapStringToSpecies(
    const QString& name) const
{
    if (name == "Sosna")   return CellAttributes::Pine;
    if (name == "Świerk")  return CellAttributes::Spruce;
    if (name == "Dąb")     return CellAttributes::Oak;
    if (name == "Buk")     return CellAttributes::Beech;
    return CellAttributes::Mixed;
}

FuelSpecies DataInputWidget::getSelectedSpecies() const
{
    return mapStringToSpecies(
        ui->speciesComboBox->currentText()
        );
}

/* ============================================================
 *  Pobranie wszystkich ustawień z UI
 * ============================================================ */
SimulationSettings DataInputWidget::getSettings() const
{
    SimulationSettings settings;
    bool ok;

    /* ---------- Dane środowiskowe ---------- */

    // Wiatr
    double windAzimuth =
        ui->windDirInput->text().toDouble(&ok);

    settings.envData.windSpeed =
        ui->windSpeedInput->text().toDouble(&ok);

    settings.envData.windDirectionDeg =
        azimuthToCartesian(windAzimuth);

    // Nachylenie terenu
    double slopeAzimuth =
        ui->slopeDirInput->text().toDouble(&ok);

    settings.envData.slopePercent =
        ui->slopeInput->text().toDouble(&ok);

    settings.envData.slopeDirectionDeg =
        azimuthToCartesian(slopeAzimuth);

    /* ---------- Dane paliwowe ---------- */

    settings.defaultAttributes.species =
        getSelectedSpecies();

    settings.defaultAttributes.fuelLoad1h =
        ui->fuelLoad1hInput->text().toDouble(&ok);

    settings.defaultAttributes.moisture1h =
        ui->moisture1hInput->text().toDouble(&ok);

    /* ---------- Ustawienia symulacji ---------- */

    settings.mapSize =
        ui->mapSizeInput->text().toInt(&ok);

    settings.cellSizeMeters =
        ui->cellSizeInput->text().toDouble(&ok);

    settings.burningDurationMinutes =
        ui->burningDurationInput->text().toInt(&ok);

    settings.timeStepMinutes =
        ui->timeStepInput->text().toDouble(&ok);

    /* ---------- Punkt zapłonu ---------- */
    // Format: "X,Y"
    QStringList parts =
        ui->ignitionInput->text().split(',');

    if (parts.size() == 2) {
        int x = parts[0].trimmed().toInt(&ok);
        int y = parts[1].trimmed().toInt(&ok);
        if (ok) {
            settings.ignitionPoint = QPoint(x, y);
        }
    }

    return settings;
}

/* ============================================================
 *  Start symulacji
 * ============================================================ */
void DataInputWidget::on_startButton_clicked()
{
    emit simulationRequested();
}
