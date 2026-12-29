#include "module/functions.h"
#include "module/frame_timing.h"

// GLOBAL: MAIN 0x20950a24
int g_ticksToChain6 = 3;
// GLOBAL: MAIN 0x20950a28
int g_ticksToBeacon = 6;
// GLOBAL: MAIN 0x20950a2c
int g_ticksToChain1 = 18;

// Runs once per 18 Hz timer tick. It requests the 18, 6 and 1 Hz event chains
// and advances the light beacons three times per second.
// Original: MAIN.DLL 0x20942ee0
// FUNCTION: MAIN 0x20942ee0
void UpdateFrameTiming(void)
{
    InterlockedIncrement((long*)&ImportTable.global.state->do_chain_18);
    ImportTable.global.state->elapsed_seconds.f += 0xe38e38e;
    if (ImportTable.global.state->elapsed_seconds.f < 0xe38e38e)
        ++ImportTable.global.state->elapsed_seconds.i;
    if (--g_ticksToChain6 == 0) {
        g_ticksToChain6 = 3;
        InterlockedIncrement((long*)&ImportTable.global.state->do_chain_6);
    }
    if (--g_ticksToBeacon == 0) {
        g_ticksToBeacon = 6;
        ImportTable.global.state->beacon_counter1 =
            (ImportTable.global.state->beacon_counter1 << 1) | (ImportTable.global.state->beacon_counter1 >> 15);
        ImportTable.global.state->beacon_counter2 += 0x506;
        ImportTable.global.state->beacon_counter3 += 0x708;
        ImportTable.global.state->beacon_counter4 += 0x90a;
        ImportTable.global.state->beacon_counter5 += 0xb0c;
    }
    if (--g_ticksToChain1 == 0) {
        g_ticksToChain1 = 18;
        InterlockedExchange((long*)&ImportTable.global.state->do_chain_1, 1);
    }
}
