#include "module/functions.h"

#define NOTIFY_STARTUP 0x36

// Original: FLIGHT.DLL 0x20751020
// FUNCTION: FLIGHT 0x20751020
void ModuleInit(void)
{
    ConvertSituations(NOTIFY_STARTUP, 0);
}

// Original: FLIGHT.DLL 0x20751030
// FUNCTION: FLIGHT 0x20751030
void ModuleDeinit(void)
{
}
