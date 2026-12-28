// The module's variable descriptors at 0x220201c8 and 0x22020330
// distinguish the body and world frames and give the component order.
// GLOBAL: SIM1 0x22021660
double g_bodyX;
// GLOBAL: SIM1 0x22021668
double g_bodyY;
// GLOBAL: SIM1 0x22021670
double g_bodyZ;

// GLOBAL: SIM1 0x22021678
double g_worldX;
// GLOBAL: SIM1 0x22021680
double g_worldY;
// GLOBAL: SIM1 0x22021688
double g_worldZ;

// GLOBAL: SIM1 0x220216a8
double g_bodyPitchRate;
// GLOBAL: SIM1 0x220216b0
double g_bodyBankRate;
// GLOBAL: SIM1 0x220216b8
double g_bodyHeadingRate;

// GLOBAL: SIM1 0x220216d8
double g_worldPitchRate;
// GLOBAL: SIM1 0x220216e0
double g_worldBankRate;
// GLOBAL: SIM1 0x220216e8
double g_worldHeadingRate;

// GLOBAL: SIM1 0x2201d8f8
double g_knotsToFeetPerSecond = 1.6880556;

// GLOBAL: SIM1 0x22021aa4
int g_elapsedTicks;

// Original: SIM1.sim 0x22015430
// FUNCTION: SIM1 0x22015430
void SetForwardSpeed(unsigned knots)
{
    g_bodyZ = knots * g_knotsToFeetPerSecond;
    g_bodyX = 0.0;
    g_bodyY = 0.0;
    g_bodyPitchRate = 0.0;
    g_bodyBankRate = 0.0;
    g_bodyHeadingRate = 0.0;
}

// Original: SIM1.sim 0x220155f0
// FUNCTION: SIM1 0x220155f0
int GetElapsedTime(double* seconds)
{
    *seconds = g_elapsedTicks * (1.0 / 32768.0);
    return 0;
}

// Original: SIM1.sim 0x22015610
// FUNCTION: SIM1 0x22015610
int GetWorldVelocity(double* z, double* x, double* y)
{
    *z = g_worldZ;
    *x = g_worldX;
    *y = g_worldY;
    return 0;
}

// Original: SIM1.sim 0x22015640
// FUNCTION: SIM1 0x22015640
int GetWorldAngularVelocity(double* pitch, double* bank, double* heading)
{
    *pitch = g_worldPitchRate;
    *bank = g_worldBankRate;
    *heading = g_worldHeadingRate;
    return 0;
}

// Original: SIM1.sim 0x22015670
// FUNCTION: SIM1 0x22015670
int GetBodyAngularVelocity(double* pitch, double* bank, double* heading)
{
    *pitch = g_bodyPitchRate;
    *bank = g_bodyBankRate;
    *heading = g_bodyHeadingRate;
    return 0;
}
