#include "FirePropagation.h"
#include <QtMath>
#include <QDebug>
#include <cmath>

static const bool DEBUG_LOGS = false;

/* ============================================================
 *  Konwersje jednostek (SI → imperialne, bo Rothermel ich używa)
 * ============================================================ */
constexpr double KG_M2_TO_LB_FT2 = 0.204816;
constexpr double MS_TO_FTMIN     = 196.85;
constexpr double FTMIN_TO_MMIN   = 0.3048;

/* ============================================================
 *  Stałe domyślne dla paliwa
 * ============================================================ */
constexpr double DEFAULT_ST  = 0.0555;  // całkowita zawartość minerałów
constexpr double DEFAULT_SE  = 0.010;   // efektywna zawartość minerałów
constexpr double DEFAULT_RHO = 32.0;    // gęstość cząstek (lb/ft^3)

/* ============================================================
 *  Opis modelu paliwa
 * ============================================================ */
struct FuelConstants {
    double heatContent;       // ciepło spalania [Btu/lb]
    double sigma;             // stosunek powierzchni do objętości [1/ft]
    double depth;             // głębokość warstwy paliwa [ft]
    double moistureExt;       // wilgotność wygaszenia (Mx)
    double totalMinerals;     // ST
    double effectiveMinerals; // Se
    double particleDensity;   // gęstość cząstek [lb/ft^3]
};

/* ============================================================
 *  Predefiniowane modele paliwa
 * ============================================================ */
static const FuelConstants PINE = {
    8000.0, 1800.0, 1.0, 0.30,
    DEFAULT_ST, DEFAULT_SE, DEFAULT_RHO
};

static const FuelConstants SPRUCE = {
    8000.0, 2000.0, 0.5, 0.25,
    DEFAULT_ST, DEFAULT_SE, DEFAULT_RHO
};

static const FuelConstants OAK = {
    8000.0, 1500.0, 0.2, 0.25,
    DEFAULT_ST, DEFAULT_SE, DEFAULT_RHO
};

static const FuelConstants BEECH = {
    8000.0, 1600.0, 0.2, 0.25,
    DEFAULT_ST, DEFAULT_SE, DEFAULT_RHO
};

static const FuelConstants MIXED = {
    8000.0, 1700.0, 0.5, 0.25,
    DEFAULT_ST, DEFAULT_SE, DEFAULT_RHO
};

/* ============================================================
 *  Dobór parametrów paliwa na podstawie gatunku
 * ============================================================ */
FuelConstants getFuelConstants(CellAttributes::FuelSpecies species)
{
    switch (species) {
    case CellAttributes::Pine:   return PINE;
    case CellAttributes::Spruce: return SPRUCE;
    case CellAttributes::Oak:    return OAK;
    case CellAttributes::Beech:  return BEECH;
    case CellAttributes::Mixed:  return MIXED;
    }
    return MIXED;
}

/* ============================================================
 *  Obliczenie ROS metodą Rothermela
 * ============================================================ */
double calculateRothermelROS(
    const FuelConstants& fc,
    double fuelLoad_si,     // kg/m²
    double moisturePct,     // %
    double windSpeed_si,    // m/s
    double tanSlope         // tan(nachylenia)
    ) {
    // --- konwersja wejścia ---
    double w0 = fuelLoad_si * KG_M2_TO_LB_FT2;
    double Mf = moisturePct / 100.0;
    double U  = windSpeed_si * MS_TO_FTMIN;

    if (w0 <= 0.0 || fc.depth <= 0.0) return 0.0;
    if (Mf >= fc.moistureExt) return 0.0;

    // --- właściwości warstwy paliwa ---
    double wn     = w0 * (1.0 - fc.totalMinerals);
    double rho_b  = w0 / fc.depth;
    double beta   = rho_b / fc.particleDensity;
    double betaOp = 3.348 * qPow(fc.sigma, -0.8189);
    double betaR  = beta / betaOp;

    // --- tłumienie przez wilgoć ---
    double rM = Mf / fc.moistureExt;
    double etaM = 1.0
                  - 2.59 * rM
                  + 5.11 * qPow(rM, 2)
                  - 3.52 * qPow(rM, 3);
    etaM = qBound(0.0, etaM, 1.0);

    // --- tłumienie mineralne ---
    double etaS = 0.174 * qPow(fc.effectiveMinerals, -0.19);
    etaS = qBound(0.0, etaS, 1.0);

    // --- intensywność reakcji ---
    double A = 133.0 * qPow(fc.sigma, -0.7913);
    double gammaMax = qPow(fc.sigma, 1.5) /
                      (495.0 + 0.0594 * qPow(fc.sigma, 1.5));

    double gamma =
        gammaMax * qPow(betaR, A) * qExp(A * (1.0 - betaR));

    double IR = gamma * wn * fc.heatContent * etaM * etaS;

    // --- współczynnik propagacji ---
    double xi = qExp(
                    (0.792 + 0.681 * qSqrt(fc.sigma)) * (beta + 0.1)
                    ) / (192.0 + 0.2595 * fc.sigma);

    // --- wpływ wiatru ---
    double C = 7.47 * qExp(-0.133 * qPow(fc.sigma, 0.55));
    double B = 0.02526 * qPow(fc.sigma, 0.54);
    double E = 0.715 * qExp(-3.59e-4 * fc.sigma);

    double phiW = C * qPow(U, B) * qPow(betaR, -E);

    // --- wpływ nachylenia ---
    double phiS = 5.275 * qPow(beta, -0.3) * tanSlope * tanSlope;

    // --- pochłanianie ciepła ---
    double epsilon = qExp(-138.0 / fc.sigma);
    double Qig = 250.0 + 1116.0 * Mf;

    double denom = rho_b * epsilon * Qig;
    if (denom <= 0.0) return 0.0;

    double ros_ft_min =
        (IR * xi * (1.0 + phiW + phiS)) / denom;

    return ros_ft_min * FTMIN_TO_MMIN;
}

/* ============================================================
 *  Projekcja wiatru i nachylenia na kierunek rozprzestrzeniania
 * ============================================================ */
void calculateDirectionalEffect(
    double windSpeed, double windDirDeg,
    double slopePercent, double slopeDirDeg,
    int dx, int dy,
    double& outWind,
    double& outSlopeTan
    ) {
    double spreadAngle = qAtan2(-dy, dx);

    // --- wiatr ---
    double windAngle = qDegreesToRadians(windDirDeg) + M_PI;
    double windProj  = windSpeed * qCos(spreadAngle - windAngle);
    outWind = windProj > 0 ? windProj : 0.0;

    // --- nachylenie ---
    double slopeAngle = qDegreesToRadians(slopeDirDeg) + M_PI;
    double tanMax = slopePercent / 100.0;
    double slopeProj = tanMax * qCos(spreadAngle - slopeAngle);
    outSlopeTan = slopeProj > 0 ? slopeProj : 0.0;
}

/* ============================================================
 *  Główna funkcja – prawdopodobieństwo zapłonu sąsiedniej komórki
 * ============================================================ */
double FirePropagation::calculateProbability(
    const Cell* neighbor,
    const EnvironmentData& env,
    const SimulationSettings& settings,
    int srcX, int srcY,
    int nbX, int nbY
    ) {
    FuelConstants fc = getFuelConstants(
        neighbor->getAttributes().species
        );

    int dx = nbX - srcX;
    int dy = nbY - srcY;

    double effWind = 0.0;
    double effSlope = 0.0;

    calculateDirectionalEffect(
        env.windSpeed,
        env.windDirectionDeg,
        env.slopePercent,
        env.slopeDirectionDeg,
        dx, dy,
        effWind,
        effSlope
        );

    double ros =
        calculateRothermelROS(
            fc,
            neighbor->getAttributes().fuelLoad1h,
            neighbor->getAttributes().moisture1h,
            effWind,
            effSlope
            );

    if (settings.cellSizeMeters <= 0.0)
        return 0.0;

    double probability =
        (ros * settings.timeStepMinutes)
        / settings.cellSizeMeters;

    return qBound(0.0, probability, 1.0);
}
