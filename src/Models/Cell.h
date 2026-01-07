#ifndef CELL_H
#define CELL_H

#include <QObject>
#include "DataStructures.h"

/* ============================================================
 *  Stan pojedynczej komórki mapy
 * ============================================================ */
enum CellState {
    Healthy,   // Zdrowa roślinność
    Ignited,   // Zapłon – jeszcze się nie pali
    Burning,   // Aktywnie płonie
    Burned     // Całkowicie spalona
};

/* ============================================================
 *  Klasa reprezentująca jedną komórkę siatki
 * ============================================================ */
class Cell
{
public:
    // Konstruktor – ustawia pozycję oraz domyślne atrybuty
    Cell(int x, int y, const CellAttributes& attr)
        : m_x(x),
        m_y(y),
        state(Healthy),
        attributes(attr)
    {}

    /* --- Stan komórki --- */
    CellState getState() const { return state; }
    void setState(CellState newState) { state = newState; }

    /* --- Atrybuty paliwowe --- */
    void setAttributes(const CellAttributes& attributes);
    const CellAttributes& getAttributes() const { return attributes; }

    // Zwraca aktualne obciążenie paliwowe
    // (docelowo: fuelLoad1h, 10h, 100h itd.)
    double getCurrentFuelLoad() const;

    /* --- Pozycja w siatce --- */
    int x() const { return m_x; }
    int y() const { return m_y; }

private:
    int m_x;                   // Pozycja X w siatce
    int m_y;                   // Pozycja Y w siatce
    CellState state;           // Aktualny stan komórki
    CellAttributes attributes; // Dane paliwowe i środowiskowe
};

#endif // CELL_H
