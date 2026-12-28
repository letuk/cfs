#include "module/functions.h"
#include "module/events.h"

// GLOBAL: MAIN 0x20951c08
void* g_resourceFile;

// Original: MAIN.DLL 0x209310c0
// FUNCTION: MAIN 0x209310c0
void HandleFlightEvent(unsigned event, unsigned file)
{
    switch (event) {
    case NOTIFY_FLIGHT_LOAD:
        LoadClockVariables(file);
        break;
    case NOTIFY_FLIGHT_SAVE:
        SaveClockVariables(file);
        break;
    }
}

// Original: MAIN.DLL 0x20931020
// FUNCTION: MAIN 0x20931020
void ModuleInit(void)
{
    ImportTable.api.link->application_open(&Linkage.header);
    ImportTable.api.link->resource_file_register_self(&Linkage.header, &g_resourceFile);
    InitializeEnvironment();
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleClockNotification);
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleFlightEvent);
    ImportTable.global.state->language_locale_id = GetUserDefaultLCID();
}

// Original: MAIN.DLL 0x20931080
// FUNCTION: MAIN 0x20931080
void ModuleDeinit(void)
{
    ImportTable.api.link->resource_file_unregister(g_resourceFile);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleFlightEvent);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleClockNotification);
    ImportTable.api.link->application_close();
    ShutdownEnvironment();
}
