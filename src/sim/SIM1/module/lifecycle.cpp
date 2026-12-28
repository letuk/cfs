#include <stdio.h>
#include <fs6/fs6api.h>
#include "events.h"
#include "services.h"
#include "aircraft/air_file.h"

extern int g_savedAutoCoord;
void LoadSimulatorState();
void SaveSimulatorState();
void SaveFlightState();

// Original: SIM1.sim 0x22001060
// FUNCTION: SIM1 0x22001060
void ModuleInit()
{
    LoadSimulatorState();
    if (!LoadCurrentAircraft()) {
        char format[256], name[256], message[512];
        ((AircraftModels*)ImportTable.remaining[0].linkage)->getName(
            &ImportTable.global->acc_plane0, 2, name, sizeof(name));
        ((FS6API*)ImportTable.api.linkage)->resource_string_get(0x2350, format, 255);
        sprintf(message, format, name);
        ((SampleLinkage*)ImportTable.remaining[8].linkage)->message(1, 4, message, 0, 0, 0, 0, 1);
        return;
    }
    ((EventServices*)ImportTable.remaining[1].linkage)->add(1, HandleFrameEvent);
    ((EventServices*)ImportTable.remaining[1].linkage)->add(5, HandleEngineEvent);
    ((EventServices*)ImportTable.remaining[1].linkage)->add(20, HandleFlightEvent);
    SaveFlightState();
}

// Original: SIM1.sim 0x22001140
// FUNCTION: SIM1 0x22001140
void ModuleDeinit()
{
    ((EventServices*)ImportTable.remaining[1].linkage)->remove(1, HandleFrameEvent);
    ((EventServices*)ImportTable.remaining[1].linkage)->remove(5, HandleEngineEvent);
    ((EventServices*)ImportTable.remaining[1].linkage)->remove(20, HandleFlightEvent);
    SaveSimulatorState();
    if (ImportTable.global->ac_category == 1)
        ImportTable.global->auto_coord = g_savedAutoCoord;
    StopAircraft();
}
