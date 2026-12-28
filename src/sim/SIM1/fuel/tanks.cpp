#include "module/state.h"
#include "tanks.h"

// GLOBAL: SIM1 0x220236c0
FuelTank g_leftMain;
// GLOBAL: SIM1 0x22022020
FuelTank g_leftAux;
// GLOBAL: SIM1 0x22022900
FuelTank g_leftTip;
// GLOBAL: SIM1 0x220227c0
FuelTank g_rightMain;
// GLOBAL: SIM1 0x22022960
FuelTank g_rightAux;
// GLOBAL: SIM1 0x22022e40
FuelTank g_rightTip;
// GLOBAL: SIM1 0x22023480
FuelTank g_center;
// GLOBAL: SIM1 0x220234e0
FuelTank g_center2;
// GLOBAL: SIM1 0x220235a0
FuelTank g_center3;
// GLOBAL: SIM1 0x22022fc0
FuelTank g_external1;
// GLOBAL: SIM1 0x22022f60
FuelTank g_external2;

// GLOBAL: SIM1 0x2201d910
double g_secondsToHours = 0.0002777777;
// GLOBAL: SIM1 0x2201d848
double g_inverse65535 = 1.52590219e-05;
// GLOBAL: SIM1 0x2201d850
double g_inverse32767 = 3.051850948e-05;
// GLOBAL: SIM1 0x2201d890
double g_scale65535 = 65535.0;
// GLOBAL: SIM1 0x2201d898
double g_scale32767 = 32767.0;

// GLOBAL: SIM1 0x220219d8
double g_stepSeconds;

enum { TankRemoved = 2 };

// Original: SIM1.sim 0x22005d00
// FUNCTION: SIM1 0x22005d00
void DrawFromTank(FuelTank* tank, const FuelFeed* feed, double amount)
{
    if (tank->mask & feed->tankMask) {
        tank->quantity -= amount;
        if (tank->quantity <= tank->minimum)
            tank->quantity = tank->minimum;
    }
}

// Original: SIM1.sim 0x22005be0
// FUNCTION: SIM1 0x22005be0
void ConsumeFuel(const FuelFeed* feed)
{
    double amount;
    if (ImportTable.state->simulationRate <= 1024)
        amount = feed->hourlyFlow / feed->tankCount * g_stepSeconds * g_secondsToHours;
    else {
        amount = feed->hourlyFlow / feed->tankCount * g_stepSeconds * g_secondsToHours;
        amount *= ImportTable.state->simulationRate >> 10;
    }

    DrawFromTank(&g_leftMain, feed, amount);
    DrawFromTank(&g_leftAux, feed, amount);
    DrawFromTank(&g_leftTip, feed, amount);
    DrawFromTank(&g_rightMain, feed, amount);
    DrawFromTank(&g_rightAux, feed, amount);
    DrawFromTank(&g_rightTip, feed, amount);
    DrawFromTank(&g_center, feed, amount);
    DrawFromTank(&g_center2, feed, amount);
    DrawFromTank(&g_center3, feed, amount);
    DrawFromTank(&g_external1, feed, amount);
    DrawFromTank(&g_external2, feed, amount);
}

// Original: SIM1.sim 0x22006130
// FUNCTION: SIM1 0x22006130
void InitializeTankMasks()
{
    g_center.mask = 0x1;
    g_center2.mask = 0x2;
    g_center3.mask = 0x4;
    g_leftMain.mask = 0x8;
    g_leftAux.mask = 0x10;
    g_leftTip.mask = 0x20;
    g_rightMain.mask = 0x40;
    g_rightAux.mask = 0x80;
    g_rightTip.mask = 0x100;
    g_external1.mask = 0x200;
    g_external2.mask = 0x400;
}

// Original: SIM1.sim 0x220061a0
// FUNCTION: SIM1 0x220061a0
void ReadFuelLevels()
{
    const SimulatorState* state = ImportTable.state;
    double scale = state->fuelDensity * g_inverse32767 * g_inverse65535;
    g_center.quantity = double(state->center.level) * state->center.capacity * scale;
    g_center2.quantity = double(state->center2.level) * state->center2.capacity * scale;
    g_center3.quantity = double(state->center3.level) * state->center3.capacity * scale;
    g_leftMain.quantity = double(state->leftMain.level) * state->leftMain.capacity * scale;
    g_leftAux.quantity = double(state->leftAux.level) * state->leftAux.capacity * scale;
    g_leftTip.quantity = double(state->leftTip.level) * state->leftTip.capacity * scale;
    g_rightMain.quantity = double(state->rightMain.level) * state->rightMain.capacity * scale;
    g_rightAux.quantity = double(state->rightAux.level) * state->rightAux.capacity * scale;
    g_rightTip.quantity = double(state->rightTip.level) * state->rightTip.capacity * scale;
    g_external1.quantity = double(state->external1.level) * state->external1.capacity * scale;
    g_external2.quantity = double(state->external2.level) * state->external2.capacity * scale;
}

// Original: SIM1.sim 0x220063d0
// FUNCTION: SIM1 0x220063d0
void WriteFuelLevels()
{
    double scale = g_scale65535 * g_scale32767 / ImportTable.state->fuelDensity;
    if (ImportTable.state->center.capacity)
        ImportTable.state->center.level = long(g_center.quantity / ImportTable.state->center.capacity * scale);
    if (ImportTable.state->center2.capacity)
        ImportTable.state->center2.level = long(g_center2.quantity / ImportTable.state->center2.capacity * scale);
    if (ImportTable.state->center3.capacity)
        ImportTable.state->center3.level = long(g_center3.quantity / ImportTable.state->center3.capacity * scale);
    if (ImportTable.state->leftMain.capacity)
        ImportTable.state->leftMain.level = long(g_leftMain.quantity / ImportTable.state->leftMain.capacity * scale);
    if (ImportTable.state->leftAux.capacity)
        ImportTable.state->leftAux.level = long(g_leftAux.quantity / ImportTable.state->leftAux.capacity * scale);
    if (ImportTable.state->leftTip.capacity)
        ImportTable.state->leftTip.level = long(g_leftTip.quantity / ImportTable.state->leftTip.capacity * scale);
    if (ImportTable.state->rightMain.capacity)
        ImportTable.state->rightMain.level = long(g_rightMain.quantity / ImportTable.state->rightMain.capacity * scale);
    if (ImportTable.state->rightAux.capacity)
        ImportTable.state->rightAux.level = long(g_rightAux.quantity / ImportTable.state->rightAux.capacity * scale);
    if (ImportTable.state->rightTip.capacity)
        ImportTable.state->rightTip.level = long(g_rightTip.quantity / ImportTable.state->rightTip.capacity * scale);
    if (ImportTable.state->external1.capacity)
        ImportTable.state->external1.level = long(g_external1.quantity / ImportTable.state->external1.capacity * scale);
    if (ImportTable.state->external2.capacity)
        ImportTable.state->external2.level = long(g_external2.quantity / ImportTable.state->external2.capacity * scale);
}

// Original: SIM1.sim 0x22016ec0
// FUNCTION: SIM1 0x22016ec0
int SetFuelLevels(double fraction, int includeExternal)
{
    long level = long(fraction * 8388607.0);
    ImportTable.state->center.level = level;
    ImportTable.state->leftMain.level = level;
    ImportTable.state->rightMain.level = level;
    ImportTable.state->leftAux.level = level;
    ImportTable.state->rightAux.level = level;
    ImportTable.state->leftTip.level = level;
    ImportTable.state->rightTip.level = level;
    ImportTable.state->center2.level = level;
    ImportTable.state->center3.level = level;
    if (includeExternal) {
        ImportTable.state->external1.level = level;
        ImportTable.state->external2.level = level;
        g_external1.flags &= ~TankRemoved;
        g_external2.flags &= ~TankRemoved;
    } else {
        ImportTable.state->external1.level = 0;
        ImportTable.state->external2.level = 0;
        g_external1.flags |= TankRemoved;
        g_external2.flags |= TankRemoved;
    }
    return 0;
}

// Original: SIM1.sim 0x22016fc0
// FUNCTION: SIM1 0x22016fc0
void RemoveExternalTanks()
{
    ImportTable.state->external1.level = 0;
    ImportTable.state->external2.level = 0;
    g_external1.flags |= TankRemoved;
    g_external2.flags |= TankRemoved;
}

// Original: SIM1.sim 0x22017000
// FUNCTION: SIM1 0x22017000
void GetExternalTankMasks(unsigned* configured, unsigned* attached)
{
    if (attached && configured) {
        *configured = 0;
        *attached = 0;
        if (g_external1.capacity > 0.0)
            *configured |= 1;
        if (g_external2.capacity > 0.0)
            *configured |= 2;
        if (!(g_external1.flags & TankRemoved))
            *attached |= 1;
        if (!(g_external2.flags & TankRemoved))
            *attached |= 2;
    }
}

extern double g_inchesToFeet;
extern int g_legacyMainPosition[3], g_legacyAuxPosition[3];
extern int g_legacyTipPosition[3], g_legacyCenterPosition[3];

// Original: SIM1.sim 0x22015b20
// FUNCTION: SIM1 0x22015b20
void ConfigureTanks()
{
    FUEL_TANKS& tanks = ImportTable.global->fuel_tanks;
    unsigned count = 0;
    if (g_leftMain.capacity != 0.0) ++count;
    if (g_rightMain.capacity != 0.0) ++count;
    if (g_leftAux.capacity != 0.0) ++count;
    if (g_rightAux.capacity != 0.0) ++count;
    if (g_leftTip.capacity != 0.0) ++count;
    if (g_rightTip.capacity != 0.0) ++count;
    if (g_center.capacity != 0.0) ++count;
    if (g_center2.capacity != 0.0) ++count;
    if (g_center3.capacity != 0.0) ++count;
    if (g_external1.capacity != 0.0) ++count;
    if (g_external2.capacity != 0.0) ++count;
    if (count) {
        tanks.left_main.capacity = (unsigned long)g_leftMain.capacity;
        tanks.right_main.capacity = (unsigned long)g_rightMain.capacity;
        tanks.left_aux.capacity = (unsigned long)g_leftAux.capacity;
        tanks.right_aux.capacity = (unsigned long)g_rightAux.capacity;
        tanks.left_tip.capacity = (unsigned long)g_leftTip.capacity;
        tanks.right_tip.capacity = (unsigned long)g_rightTip.capacity;
        tanks.center.capacity = (unsigned long)g_center.capacity;
        tanks.center2.capacity = (unsigned long)g_center2.capacity;
        tanks.center3.capacity = (unsigned long)g_center3.capacity;
        tanks.external1.capacity = (unsigned long)g_external1.capacity;
        tanks.external2.capacity = (unsigned long)g_external2.capacity;
        return;
    }

    // Earlier AIR records give one position per symmetric pair in inches.
    g_leftMain.position[0] = -(g_rightMain.position[0] = g_legacyMainPosition[0] * g_inchesToFeet);
    g_leftMain.position[1] = g_rightMain.position[1] = g_legacyMainPosition[1] * g_inchesToFeet;
    g_leftMain.position[2] = g_rightMain.position[2] = g_legacyMainPosition[2] * g_inchesToFeet;
    g_leftAux.position[0] = -(g_rightAux.position[0] = g_legacyAuxPosition[0] * g_inchesToFeet);
    g_leftAux.position[1] = g_rightAux.position[1] = g_legacyAuxPosition[1] * g_inchesToFeet;
    g_leftAux.position[2] = g_rightAux.position[2] = g_legacyAuxPosition[2] * g_inchesToFeet;
    g_leftTip.position[0] = -(g_rightTip.position[0] = g_legacyTipPosition[0] * g_inchesToFeet);
    g_leftTip.position[1] = g_rightTip.position[1] = g_legacyTipPosition[1] * g_inchesToFeet;
    g_leftTip.position[2] = g_rightTip.position[2] = g_legacyTipPosition[2] * g_inchesToFeet;
    g_center.position[0] = g_legacyCenterPosition[0] * g_inchesToFeet;
    g_center2.position[0] = g_center3.position[0] = 0.0;
    g_external1.position[0] = g_external2.position[0] = 0.0;
    g_center.position[1] = g_legacyCenterPosition[1] * g_inchesToFeet;
    g_center2.position[1] = g_center3.position[1] = 0.0;
    g_external1.position[1] = g_external2.position[1] = 0.0;
    g_center.position[2] = g_legacyCenterPosition[2] * g_inchesToFeet;
    g_center2.position[2] = g_center3.position[2] = 0.0;
    g_external1.position[2] = g_external2.position[2] = 0.0;

    g_leftMain.capacity = tanks.left_main.capacity;
    g_rightMain.capacity = tanks.right_main.capacity;
    g_leftAux.capacity = tanks.left_aux.capacity;
    g_rightAux.capacity = tanks.right_aux.capacity;
    g_leftTip.capacity = tanks.left_tip.capacity;
    g_rightTip.capacity = tanks.right_tip.capacity;
    g_center.capacity = tanks.center.capacity;
    tanks.center2.capacity = tanks.center3.capacity = 0;
    tanks.external1.capacity = tanks.external2.capacity = 0;
    g_center2.capacity = g_center3.capacity = 0.0;
    g_external1.capacity = g_external2.capacity = 0.0;
}
