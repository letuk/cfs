#include "flights/flight_sections.h"

// GLOBAL: FLIGHT 0x2075d848
static char g_mainSection[] = "MAIN";

// Original: FLIGHT.DLL 0x207590e0
// FUNCTION: FLIGHT 0x207590e0
int ReadFlightTitle(char* path, char* title)
{
    title[0] = '\0';
    ImportTable.api.link->configuration_string_get_private(g_mainSection, "Title", title, MAX_PATH, path, TYPE_FLIGHT);
    return title[0] != '\0';
}

// Original: FLIGHT.DLL 0x20759120
// FUNCTION: FLIGHT 0x20759120
int ReadFlightDescription(char* path, char* description)
{
    description[0] = '\0';
    ImportTable.api.link->configuration_string_get_private(g_mainSection, "Description", description, 0x800, path, TYPE_FLIGHT);
    return description[0] != '\0';
}

// Original: FLIGHT.DLL 0x20759160
// FUNCTION: FLIGHT 0x20759160
int SaveTemporaryFlight(void)
{
    char title[MAX_PATH] = "Temporary Flight";

    ImportTable.api.link->resource_string_get(FLIGHT_TEMPORARY_NAME, title, sizeof(title));
    return SaveFlight(title, g_emptyText);
}

// Original: FLIGHT.DLL 0x207591e0
// FUNCTION: FLIGHT 0x207591e0
int DeleteTemporaryFlight(void)
{
    char title[MAX_PATH] = "Temporary Flight";
    char path[MAX_PATH];

    ImportTable.api.link->resource_string_get(FLIGHT_TEMPORARY_NAME, title, sizeof(title));
    ImportTable.api.link->resource_string_get(FLIGHT_FOLDER_PILOTS, path, sizeof(path));
    ImportTable.api.link->file_path_make(path, NULL, path, title);
    return ImportTable.api.link->file_delete(path, TYPE_FLIGHT);
}

// Original: FLIGHT.DLL 0x207592a0
// FUNCTION: FLIGHT 0x207592a0
int IsStartupFlight(const char* path)
{
    return ImportTable.api.link->string_compare((char*)path, ImportTable.global.state->startup_mode) == 0;
}
