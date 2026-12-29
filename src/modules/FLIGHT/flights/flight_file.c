#include "flights/flight_sections.h"

enum {
    EVENT_FLIGHT = 0x14,
    FLIGHT_LOAD_SECTIONS = 0x24,
    FLIGHT_SECTIONS_LOADED = 0x25,
    FLIGHT_SECTIONS_SAVED = 0x26,
    FLIGHT_LOAD_BEGIN = 0x27,
    FLIGHT_LOAD_END = 0x28,
    FLIGHT_VERSION = 1,
    APPLICATION_BUILD = 5020
};

// GLOBAL: FLIGHT 0x2075e1c0
FlightFile g_flightFile;

// GLOBAL: FLIGHT 0x2075ebe0
FlightReference g_currentFlight;

// Original: FLIGHT.DLL 0x207583e0
// FUNCTION: FLIGHT 0x207583e0
int LoadStartupFlight(void)
{
    char* folder;
    char* name;

    if (!ImportTable.api.link->file_exist(ImportTable.global.state->startup_mode, TYPE_FLIGHT)) {
        ImportTable.api.link->string_copy(g_currentFlight.path, ImportTable.global.state->startup_mode);
        g_currentFlight.type = TYPE_FLIGHT;
        return LoadFlight(&g_currentFlight);
    }

    ImportTable.api.link->resource_string_get_alloc(FLIGHT_FOLDER_SITUATIONS, &folder);
    ImportTable.api.link->resource_string_get_alloc(FLIGHT_DEFAULT_NAME, &name);
    ImportTable.api.link->file_path_make(g_currentFlight.path, NULL, folder, name);
    g_currentFlight.type = TYPE_FLIGHT;
    ImportTable.api.link->memory_free((void**)&folder);
    ImportTable.api.link->memory_free((void**)&name);
    if (ImportTable.api.link->file_exist(g_currentFlight.path, g_currentFlight.type))
        ImportTable.utilities.link->message(8, 1, (const char*)FLIGHT_DEFAULT_MISSING, NULL, NULL, NULL, NULL, 0);
    return LoadFlight(&g_currentFlight);
}

// Original: FLIGHT.DLL 0x207584f0
// FUNCTION: FLIGHT 0x207584f0
int ReloadFlight(void)
{
    return LoadFlight(&g_currentFlight);
}

// Original: FLIGHT.DLL 0x20758500
// FUNCTION: FLIGHT 0x20758500
int LoadFlight(const FlightReference* flight)
{
    ImportTable.events.link->post(EVENT_FLIGHT, FLIGHT_LOAD_BEGIN, 0);
    ImportTable.api.link->string_copy(g_flightFile.path, (char*)flight->path);
    g_flightFile.type = flight->type;
    g_currentFlight = *flight;

    LoadMainSection(&g_flightFile);
    LoadTowerSection(&g_flightFile);
    LoadTrackSection(&g_flightFile);
    LoadControlsSection(&g_flightFile);
    LoadOptionsSection(&g_flightFile);
    LoadDynamicSection(&g_flightFile);
    LoadEFISSection(&g_flightFile);
    LoadAvionicsSection(&g_flightFile);
    LoadAutoPilotSection(&g_flightFile);
    LoadSlewSection(&g_flightFile);
    LoadRealismSection(&g_flightFile);
    LoadCrashSection(&g_flightFile);
    ImportTable.events.link->post(EVENT_FLIGHT, FLIGHT_LOAD_SECTIONS, (unsigned)&g_flightFile);
    LoadPlaneSection(&g_flightFile);
    ImportTable.events.link->post(EVENT_FLIGHT, FLIGHT_SECTIONS_LOADED, (unsigned)&g_flightFile);
    ImportTable.weather.link->createWeather();

    ImportTable.global.state->desired_altitude = ImportTable.global.state->plane0time.alt;
    ImportTable.global.state->desired_altitude_set = 1;
    ImportTable.global.state->fs_clamp = 15;
    ImportTable.events.link->post(EVENT_FLIGHT, FLIGHT_LOAD_END, 0);
    return 0;
}

// Original: FLIGHT.DLL 0x20758650
// FUNCTION: FLIGHT 0x20758650
int SaveFlight(const char* title, const char* description)
{
    char folder[256];

    ImportTable.api.link->resource_string_get(FLIGHT_FOLDER_PILOTS, folder, sizeof(folder));
    ImportTable.api.link->file_path_make(g_flightFile.path, NULL, folder, (char*)title);
    g_flightFile.type = TYPE_FLIGHT;
    ImportTable.api.link->string_copy(g_flightFile.title, (char*)title);
    ImportTable.api.link->string_copy(g_flightFile.description, (char*)description);
    g_flightFile.applicationVersion.major = 1;
    g_flightFile.applicationVersion.minor = 0;
    g_flightFile.applicationVersion.build = APPLICATION_BUILD;
    g_flightFile.flightVersion = FLIGHT_VERSION;
    ImportTable.api.link->string_copy(g_currentFlight.path, g_flightFile.path);
    g_currentFlight.type = TYPE_FLIGHT;

    if (!ImportTable.api.link->file_exist(g_flightFile.path, g_flightFile.type))
        ImportTable.api.link->file_delete(g_flightFile.path, g_flightFile.type);

    SaveMainSection(&g_flightFile);
    SaveTowerSection(&g_flightFile);
    SaveTrackSection(&g_flightFile);
    SaveControlsSection(&g_flightFile);
    SaveOptionsSection(&g_flightFile);
    SaveDynamicSection(&g_flightFile);
    SaveEFISSection(&g_flightFile);
    SaveAvionicsSection(&g_flightFile);
    SaveAutoPilotSection(&g_flightFile);
    SaveSlewSection(&g_flightFile);
    SaveRealismSection(&g_flightFile);
    SaveCrashSection(&g_flightFile);
    SavePlaneSection(&g_flightFile);
    ImportTable.events.link->post(EVENT_FLIGHT, FLIGHT_SECTIONS_SAVED, (unsigned)&g_flightFile);
    return 0;
}

// Original: FLIGHT.DLL 0x207587e0
// FUNCTION: FLIGHT 0x207587e0
int LoadCurrentVariables(const char* section, FlightVariable* variables, void* record)
{
    FlightFile file;

    ImportTable.api.link->string_copy(file.path, g_currentFlight.path);
    file.type = g_currentFlight.type;
    return LoadVariables(section, variables, record, &file);
}

// Original: FLIGHT.DLL 0x20758840
// FUNCTION: FLIGHT 0x20758840
int LoadVariables(const char* section, FlightVariable* variables, void* record, const FlightFile* file)
{
    int result = -1;
    int i;

    if (ImportTable.api.link->configuration_section_exists_private((char*)section, g_overridePath, g_overrideType)) {
        for (i = 0; variables[i].name; ++i) {
            variables[i].source = VARIABLE_MISSING;
            if (!ImportTable.utilities.link->loadVariable(section, &variables[i], record, g_overridePath, g_overrideType))
                variables[i].source = VARIABLE_FROM_OVERRIDE;
            else if (!ImportTable.utilities.link->loadVariable(section, &variables[i], record, file->path, file->type))
                variables[i].source = VARIABLE_FROM_FILE;
        }
        result = 0;
    } else if (ImportTable.api.link->configuration_section_exists_private((char*)section, (char*)file->path, file->type)) {
        for (i = 0; variables[i].name; ++i) {
            variables[i].source = VARIABLE_MISSING;
            if (!ImportTable.utilities.link->loadVariable(section, &variables[i], record, file->path, file->type))
                variables[i].source = VARIABLE_FROM_FILE;
        }
        result = 0;
    }
    return result;
}

// Original: FLIGHT.DLL 0x20758960
// FUNCTION: FLIGHT 0x20758960
int SaveVariables(const char* section, FlightVariable* variables, void* record, const FlightFile* file)
{
    return ImportTable.utilities.link->saveVariables(section, variables, record, file->path, file->type);
}

// Original: FLIGHT.DLL 0x20758990
// FUNCTION: FLIGHT 0x20758990
void LoadVariable(const char* section, FlightVariable* variable, void* record, const FlightFile* file)
{
    variable->source = VARIABLE_MISSING;
    if (!ImportTable.utilities.link->loadVariable(section, variable, record, g_overridePath, g_overrideType)) {
        variable->source = VARIABLE_FROM_OVERRIDE;
        return;
    }
    if (!ImportTable.utilities.link->loadVariable(section, variable, record, file->path, file->type))
        variable->source = VARIABLE_FROM_FILE;
}

// Original: FLIGHT.DLL 0x20758a10
// FUNCTION: FLIGHT 0x20758a10
int SaveVariable(const char* section, FlightVariable* variable, void* record, const FlightFile* file)
{
    return ImportTable.utilities.link->saveVariable(section, variable, record, file->path, file->type);
}

// Original: FLIGHT.DLL 0x20758a40
// FUNCTION: FLIGHT 0x20758a40
void ReadValue(const char* section, const char* keyword, void* value, int format, const void* conversion, const FlightFile* file)
{
    if (ImportTable.utilities.link->readValue(section, keyword, value, format, conversion, g_overridePath, g_overrideType))
        ImportTable.utilities.link->readValue(section, keyword, value, format, conversion, file->path, file->type);
}

// Original: FLIGHT.DLL 0x20758ab0
// FUNCTION: FLIGHT 0x20758ab0
int WriteValue(const char* section, const char* keyword, const void* value, int format, const void* conversion, const FlightFile* file)
{
    return ImportTable.utilities.link->writeValue(section, keyword, value, format, conversion, file->path, file->type);
}
