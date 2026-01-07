#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H

#include <QPoint>

/* ============================================================
 *  1. Atrybuty paliwa pojedynczej komórki
 * ============================================================ */
struct CellAttributes
{
    // Gatunek dominującej roślinności
    enum FuelSpecies {
        Pine,    // Sosna
        Spruce,  // Świerk
        Oak,     // Dąb
        Beech,   // Buk
        Mixed    // Mieszany
    };

    FuelSpecies species;   // Gatunek paliwa
    double moisture1h;     // Wilgotność paliwa 1h (%)
    double fuelLoad1h;     // Obciążenie paliwowe 1h (kg/m²)
};

/* ============================================================
 *  2. Dane środowiskowe
 * ============================================================ */
struct EnvironmentData
{
    double windSpeed;           // Prędkość wiatru (m/s)
    double windDirectionDeg;    // Kierunek wiatru (°) – układ kartezjański
    double slopePercent;        // Nachylenie terenu (%)
    double slopeDirectionDeg;   // Kierunek spadku terenu (°)
};

/* ============================================================
 *  3. Ustawienia symulacji
 * ============================================================ */
struct SimulationSettings
{
    int mapSize;                // Rozmiar mapy: N x N
    double cellSizeMeters;      // Rozmiar komórki (metry)
    QPoint ignitionPoint;       // Punkt zapłonu (x, y)

    EnvironmentData envData;    // Dane środowiskowe
    CellAttributes defaultAttributes; // Domyślne paliwo

    int burningDurationMinutes; // Czas palenia komórki
    double timeStepMinutes;     // Krok czasowy symulacji (min)
};

#endif // DATASTRUCTURES_H
