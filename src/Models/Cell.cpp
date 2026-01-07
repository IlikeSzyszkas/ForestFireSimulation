#include "Cell.h"
#include "DataStructures.h"
#include <QDebug>
#include <QtMath>

double Cell::getCurrentFuelLoad() const {
    return attributes.fuelLoad1h;
}

void Cell::setAttributes(const CellAttributes& attributes) {
    this->attributes = attributes;
}
