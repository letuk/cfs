#include "module/assembler.h"
#include "database/database.h"
#include "library/library.h"
#include "module/functions.h"

// Chain of CHAIN.DLL that runs once per second.
enum { CHAIN_1_HZ = 3 };

// Bits of GLOBAL::database_reinterrogate: areas, boosters and files.
enum { UPDATE_EVERYTHING = 0x32 };

// Name of the world file as it is stored in the configuration.
// GLOBAL: FE 0x20741754
static char s_worldFile[256];
// GLOBAL: FE 0x20741854
static char s_preferencesSection[] = "PREFS";
// GLOBAL: FE 0x2074185a
static char s_worldFileKey[] = "VIS_FILE";
// GLOBAL: FE 0x20741863
static char s_worldFileSwitch[] = "VIS";

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731020
// FUNCTION: FE 0x20731020
void ModuleInit(void)
{
    GLOBAL* state = ImportTable.global.state;
    FS6API* api = ImportTable.api.link;

    // The switch /VIS:<file> takes precedence over the configuration. The default is
    // the name MAIN.DLL left in the shared state.
    api->string_copy(s_worldFile, state->world_file);
    if (api->command_line_switch_exists(s_worldFileSwitch) == SWITCH_FOUND_WITH_DATA)
        api->command_line_string_get(s_worldFileSwitch, s_worldFile, sizeof(s_worldFile));
    else
        api->configuration_string_get(s_preferencesSection, s_worldFileKey, s_worldFile, sizeof(s_worldFile));
    api->string_copy(state->world_file, s_worldFile);

    ImportTable.events.link->add(CHAIN_1_HZ, HandleBoosterTimer);
    api->resource_string_get(0x9003, g_sceneryDirectory, sizeof(g_sceneryDirectory));
    api->resource_string_get(0x9006, g_textureDirectory, sizeof(g_textureDirectory));
    state->database_reinterrogate |= UPDATE_EVERYTHING;
    InitializeCriticalSection(&g_databaseLock);
    InitializeLibrary();
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207311f3
// FUNCTION: FE 0x207311f3
void ModuleDeinit(void)
{
    GLOBAL* state = ImportTable.global.state;
    FS6API* api = ImportTable.api.link;

    ImportTable.events.link->remove(CHAIN_1_HZ, HandleBoosterTimer);
    ResetSearches(0);
    ReleaseAreas();
    DeleteCriticalSection(&g_databaseLock);
    if (g_boosters)
        api->memory_free((void**)&g_boosters);
    ReleaseLibrary();
    if (api->string_compare(s_worldFile, state->world_file) != 0)
        api->configuration_string_set(s_preferencesSection, s_worldFileKey, state->world_file);
}
