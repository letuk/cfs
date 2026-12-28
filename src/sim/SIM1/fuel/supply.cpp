#include <math.h>
#include "module/state.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"
#include "dynamics/payload.h"
#include "engine/runtime.h"
#include "tanks.h"
#include "supply.h"

extern int g_useLocalEngines;
extern double g_baseDrag, g_powerReference;
extern unsigned g_wingArea;

void UpdateFuelFlow(EngineState* engine);
void UpdateLocalFuelFlow(RuntimeEngine* engine, int estimate);
void SelectFuelTanks(FuelFeed* feed, int estimate);
void UpdateFuelLeaks();
double EstimateDragPower();

// Original: SIM1.sim 0x220052b0
// FUNCTION: SIM1 0x220052b0
void UpdateFuel(int estimate)
{
    if (ImportTable.state->engineType == 2)
        return;

    InitializeTankMasks();
    ReadFuelLevels();
    if (ImportTable.state->engineCount > 0) {
        if (!g_useLocalEngines) {
            UpdateFuelFlow(&ImportTable.state->engines[0]);
            SelectFuelTanks(&ImportTable.state->engines[0].feed, estimate);
            ConsumeFuel(&ImportTable.state->engines[0].feed);
        } else {
            UpdateLocalFuelFlow(&g_engine1, estimate);
            SelectFuelTanks(&g_engine1.feed, estimate);
            ConsumeFuel(&g_engine1.feed);
        }
    }
    if (ImportTable.state->engineCount > 1) {
        if (!g_useLocalEngines) {
            UpdateFuelFlow(&ImportTable.state->engines[1]);
            SelectFuelTanks(&ImportTable.state->engines[1].feed, estimate);
            ConsumeFuel(&ImportTable.state->engines[1].feed);
        } else {
            UpdateLocalFuelFlow(&g_engine2, estimate);
            SelectFuelTanks(&g_engine2.feed, estimate);
            ConsumeFuel(&g_engine2.feed);
        }
    }
    if (ImportTable.state->engineCount > 2) {
        if (!g_useLocalEngines) {
            UpdateFuelFlow(&ImportTable.state->engines[2]);
            SelectFuelTanks(&ImportTable.state->engines[2].feed, estimate);
            ConsumeFuel(&ImportTable.state->engines[2].feed);
        } else {
            UpdateLocalFuelFlow(&g_engine3, estimate);
            SelectFuelTanks(&g_engine3.feed, estimate);
            ConsumeFuel(&g_engine3.feed);
        }
    }
    if (ImportTable.state->engineCount > 3) {
        if (!g_useLocalEngines) {
            UpdateFuelFlow(&ImportTable.state->engines[3]);
            SelectFuelTanks(&ImportTable.state->engines[3].feed, estimate);
            ConsumeFuel(&ImportTable.state->engines[3].feed);
        } else {
            UpdateLocalFuelFlow(&g_engine4, estimate);
            SelectFuelTanks(&g_engine4.feed, estimate);
            ConsumeFuel(&g_engine4.feed);
        }
    }
    UpdateFuelLeaks();
    WriteFuelLevels();
}

// Reconstruction helper for the repeated tank selection updates.
static inline bool AddTank(FuelFeed* feed, const FuelTank& tank)
{
    if (tank.quantity <= tank.minimum)
        return false;
    feed->tankMask |= tank.mask;
    ++feed->tankCount;
    feed->available = 1;
    return true;
}

// Original: SIM1.sim 0x22005490
// FUNCTION: SIM1 0x22005490
void SelectFuelTanks(FuelFeed* feed, int estimate)
{
    feed->tankMask = 0;
    feed->tankCount = 0;
    feed->available = 0;
    if (g_external1.quantity > g_external1.minimum || g_external2.quantity > g_external2.minimum ||
        estimate == 1)
        feed->selector = 1;
    else
        feed->selector = ImportTable.global->fuel_tank_selector;

    switch (feed->selector) {
    case 0:
        break;
    case 2:
        if (!AddTank(feed, g_leftAux))
            AddTank(feed, g_leftMain);
        break;
    case 3:
        if (!AddTank(feed, g_rightAux))
            AddTank(feed, g_rightMain);
        break;
    case 4: AddTank(feed, g_leftAux); break;
    case 5: AddTank(feed, g_rightAux); break;
    case 6: AddTank(feed, g_center); break;
    case 7: AddTank(feed, g_center2); break;
    case 8: AddTank(feed, g_center3); break;
    case 9: AddTank(feed, g_external1); break;
    case 10: AddTank(feed, g_external2); break;
    case 12:
    case 13:
        // Crossfeed is keyed to the addresses of shared engine records.
        if (feed == &ImportTable.state->engines[0].feed)
            AddTank(feed, g_rightMain);
        if (ImportTable.state->engineCount == 2 && feed == &ImportTable.state->engines[1].feed)
            AddTank(feed, g_leftMain);
        if (ImportTable.state->engineCount == 3 && feed == &ImportTable.state->engines[2].feed)
            AddTank(feed, g_leftMain);
        if (ImportTable.state->engineCount == 4) {
            if (feed == &ImportTable.state->engines[1].feed)
                AddTank(feed, g_rightMain);
            if (feed == &ImportTable.state->engines[2].feed || feed == &ImportTable.state->engines[3].feed)
                AddTank(feed, g_leftMain);
        }
        break;
    default:
        AddTank(feed, g_external1);
        AddTank(feed, g_external2);
        if (feed->available)
            break;
        if (!AddTank(feed, g_center3) && !AddTank(feed, g_center2))
            AddTank(feed, g_center);
        if (!AddTank(feed, g_leftAux))
            AddTank(feed, g_leftMain);
        if (!AddTank(feed, g_rightAux))
            AddTank(feed, g_rightMain);
        break;
    }
}

// Original: SIM1.sim 0x22005980
// FUNCTION: SIM1 0x22005980
void UpdateLocalFuelFlow(RuntimeEngine* engine, int estimate)
{
    AircraftCurve<5> consumption = {5, {
        {0, 0}, {0.059, 0.0007}, {0.067, 0.00083}, {0.083, 0.00091}, {0.09, 0.00095}
    }};
    double ratio, power;
    if (!engine->running) {
        ratio = power = 0.0;
    } else if (estimate == 1) {
        ratio = 0.09;
        power = EstimateDragPower() / (g_powerReference * 550.0);
    } else {
        ratio = engine->fuelAirRatio;
        power = engine->shaftPower / (g_powerReference * 550.0);
        if (power <= 0.02)
            power = 0.02;
    }
    engine->feed.hourlyFlow = g_powerReference * 550.0 *
        LookupCurve((const Curve*)&consumption, ratio) * power;
}

// Reconstruction helper shared by the three groups of internal tanks.
static inline void ApplyLeak(FuelTank& tank, double rate)
{
    tank.quantity += rate * g_stepSeconds;
    if (tank.quantity <= tank.minimum)
        tank.quantity = tank.minimum;
}

// Original: SIM1.sim 0x22005d40
// FUNCTION: SIM1 0x22005d40
void UpdateFuelLeaks()
{
    LoadConfiguration* config = g_aircraft.data->loads;
    double left = 0.0, right = 0.0, center = 0.0;
    if (ImportTable.global->emergency & 4)
        left = -2.578125;
    else if (g_aircraft.surfaces && config && (g_aircraft.surfaces[config->leftTanks].flags & 4))
        left = -0.13;
    if (ImportTable.global->emergency & 8)
        right = -2.578125;
    else if (g_aircraft.surfaces && config && (g_aircraft.surfaces[config->rightTanks].flags & 4))
        right = -0.13;
    if (g_aircraft.surfaces && config && (g_aircraft.surfaces[config->centerTanks].flags & 4))
        center = -0.13;

    ApplyLeak(g_leftMain, left);
    ApplyLeak(g_leftAux, left);
    ApplyLeak(g_leftTip, left);
    ApplyLeak(g_rightMain, right);
    ApplyLeak(g_rightAux, right);
    ApplyLeak(g_rightTip, right);
    ApplyLeak(g_center, center);
    ApplyLeak(g_center2, center);
    ApplyLeak(g_center3, center);
}

// Original: SIM1.sim 0x220174f0
// FUNCTION: SIM1 0x220174f0
double EstimateDragPower()
{
    return pow(g_bodyZ, 3.0) * g_wingArea * g_baseDrag * g_half * (1.0 / 395.0);
}
