#include "supply.h"
#include "tanks.h"
#include "module/state.h"
#include "engine/runtime.h"

// The alternative engine records are addressed individually, in a different
// order from the array at simulator state offset 0x88c.
// GLOBAL: SIM1 0x22024330
int g_useLocalEngines;

// Original: SIM1.sim 0x220171c0
// FUNCTION: SIM1 0x220171c0
int IsFeedEmpty(const FuelFeed* feed)
{
    return feed->available == 0;
}

// Original: SIM1.sim 0x220171e0
// FUNCTION: SIM1 0x220171e0
int HasEmptyFeed()
{
    int empty = 0;
    if (!ImportTable.state->checkFuel)
        return 0;

    if (ImportTable.state->engineCount > 0) {
        if (!g_useLocalEngines)
            empty = IsFeedEmpty(&ImportTable.state->engines[0].feed);
        else
            empty = IsFeedEmpty(&g_engine1.feed);
    }
    if (ImportTable.state->engineCount > 1) {
        if (!g_useLocalEngines)
            empty |= IsFeedEmpty(&ImportTable.state->engines[1].feed);
        else
            empty |= IsFeedEmpty(&g_engine2.feed);
    }
    if (ImportTable.state->engineCount > 2) {
        if (!g_useLocalEngines)
            empty |= IsFeedEmpty(&ImportTable.state->engines[2].feed);
        else
            empty |= IsFeedEmpty(&g_engine3.feed);
    }
    if (ImportTable.state->engineCount > 3) {
        if (!g_useLocalEngines)
            empty |= IsFeedEmpty(&ImportTable.state->engines[3].feed);
        else
            empty |= IsFeedEmpty(&g_engine4.feed);
    }
    return empty;
}

// Original: SIM1.sim 0x2200f040
// FUNCTION: SIM1 0x2200f040
void RefillTanks()
{
    ImportTable.global->oil_amount = 0x5000;
    FUEL_TANKS& tanks = ImportTable.global->fuel_tanks;
    if (tanks.center.capacity)
        tanks.center.level = 0x7fffff;
    if (tanks.left_main.capacity)
        tanks.left_main.level = 0x7fffff;
    if (tanks.right_main.capacity)
        tanks.right_main.level = 0x7fffff;
    if (tanks.left_aux.capacity)
        tanks.left_aux.level = 0x7fffff;
    if (tanks.right_aux.capacity)
        tanks.right_aux.level = 0x7fffff;
    if (tanks.left_tip.capacity)
        tanks.left_tip.level = 0x7fffff;
    if (tanks.right_tip.capacity)
        tanks.right_tip.level = 0x7fffff;
    if (tanks.center2.capacity)
        tanks.center2.level = 0x7fffff;
    if (tanks.center3.capacity)
        tanks.center3.level = 0x7fffff;
}

// Original: SIM1.sim 0x220172c0
// FUNCTION: SIM1 0x220172c0
int EstimateFuelUse(double* seconds, unsigned* message)
{
    extern double g_stepSeconds;
    double remaining = *seconds;
    *message = 0;
    while (remaining > 0.0) {
        g_stepSeconds = min(remaining, 60.0);
        UpdateFuel(1);
        if (HasEmptyFeed()) {
            *seconds -= remaining;
            *message = 0x2351;
            return 0;
        }
        remaining -= g_stepSeconds;
    }
    return 0;
}
