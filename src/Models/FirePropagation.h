#ifndef FIREPROPAGATION_H
#define FIREPROPAGATION_H

#include "Cell.h"
#include "DataStructures.h"

/* ============================================================
 *  Logika rozprzestrzeniania ognia
 * ============================================================ */
class FirePropagation
{
public:
    /* ------------------------------------------------------------
     *  Główna funkcja:
     *  - oblicza prawdopodobieństwo zapłonu komórki sąsiedniej
     * ------------------------------------------------------------ */
    static double calculateProbability(
        const Cell* neighbor,
        const EnvironmentData& envData,
        const SimulationSettings& settings,
        int sourceX, int sourceY,
        int neighborX, int neighborY
        );

private:
    /* ------------------------------------------------------------
     *  Czynniki tłumiące / wzmacniające
     * ------------------------------------------------------------ */

    // Wpływ wilgotności paliwa (eta_M)
    static double moistureDamping(double moisture1h);

    // Projekcja wiatru na kierunek rozprzestrzeniania
    static double windEffect(
        double windSpeed,
        double windDirectionDeg,
        int dx, int dy
        );

    // Projekcja nachylenia terenu na kierunek rozprzestrzeniania
    static double slopeEffect(
        double slopePercent,
        double slopeDirectionDeg,
        int dx, int dy
        );

    /* ------------------------------------------------------------
     *  Obliczenie prędkości rozprzestrzeniania ognia (ROS)
     * ------------------------------------------------------------ */
    static double calculateROS(
        const Cell* cell,
        double moistureFactor,
        double windFactor,
        double slopeFactor
        );
};

#endif // FIREPROPAGATION_H
