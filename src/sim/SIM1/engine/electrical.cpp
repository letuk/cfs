#include "module/state.h"

// GLOBAL: SIM1 0x220219b8
unsigned short g_legacyRpm;
// GLOBAL: SIM1 0x2201ff20
int g_chargeAmps = 1;
// GLOBAL: SIM1 0x2201ff28
int g_chargeDelay;
// GLOBAL: SIM1 0x2201ff2c
int g_previousStarter;

// Original: SIM1.sim 0x22010d50
// FUNCTION: SIM1 0x22010d50
void UpdateAmmeter()
{
    GLOBAL* state = ImportTable.global;
    int starter = (short)state->eng1.starter;
    int amps;
    if (starter == 4) {
        g_previousStarter = starter;
        amps = -25;
    } else if (g_previousStarter == 4) {
        g_previousStarter = starter;
        g_chargeAmps = 13;
        g_chargeDelay = 15;
        amps = g_chargeAmps;
    } else if (g_legacyRpm <= 400) {
        amps = 0;
    } else if (g_chargeAmps == 1) {
        amps = 1;
    } else if (g_chargeDelay) {
        --g_chargeDelay;
        return;
    } else {
        --g_chargeAmps;
        g_chargeDelay = (18 - g_chargeAmps) * (18 - g_chargeAmps);
        amps = g_chargeAmps;
    }
    state->amps = amps * 1310;
}
