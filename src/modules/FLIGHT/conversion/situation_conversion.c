#include "conversion/situation_file.h"
#include "module/functions.h"

// Converts the binary situation files of earlier versions into flight files.

enum {
    NOTIFY_STARTUP = 0x36,
    FOLDER_PILOTS = 0x9002,
    FOLDER_SITUATIONS = 0x9004,
    FOLDER_ADVENTURES = 0x9009,
    FOLDER_CHALLENGES = 0x900a,
    FOLDER_LESSONS = 0x900b,
    TEXT_CONVERT_SITUATIONS = 0x9710,
    DIALOG_PROGRESS = 3
};

typedef struct ConversionProgress {
    int unknown00;
    int (*callback)(void*);
    int unknown08;
    int unknown0c;
    int unknown10;
    unsigned current;
    unsigned total;
    unsigned unknown1c;
    unsigned unknown20;
    char* message;
} ConversionProgress;

#define HANDLE_MAXIMUM 0x3fff

// The height above the ground is stored in 1/256 m.
#define SITUATION_HEIGHT_TO_FEET (3.28083 / 256.0)
#define SITUATION_HEIGHT_OFFSET 0x50

typedef struct LatitudeLongitude {
    SIF48 lat;
    ANGL48 lon;
} LATLON;

void ConvertFolder(unsigned folderId, FILETYPE type); // 0x20752600
void ConvertSituation(const FoundFlight* situation); // 0x207527c0
void ReadSituationHeader(const unsigned char* data, unsigned size, FlightFile* file, const FoundFlight* situation); // 0x20752a30
void ConvertHeader(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20752ae0
void ConvertOptions(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20752bc0
void ConvertDateTime(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20753110
void ConvertPlane(const unsigned char* data, unsigned size, const FlightFile* file); // 0x207532c0
void ConvertTower(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20753550
void ConvertTrack(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20753660
void ConvertDynamicTraffic(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20753770
void ConvertEfis(const unsigned char* data, unsigned size, const FlightFile* file); // 0x207538b0
void ConvertControls(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20753ad0
void ConvertFuel(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20754100
void ConvertAvionics(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20754600
void ConvertAutopilot(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20754840
void ConvertEngines(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20755000
void ConvertEngine(const unsigned char* record, const FlightFile* file, const char* section); // 0x20755130
void ConvertSlew(const unsigned char* data, unsigned size, const FlightFile* file); // 0x207555f0
void ConvertWeather(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20755780
void ConvertWeatherFront(const SituationFront* front, const FlightFile* file, const char* section); // 0x207559f0
void ConvertWeatherLayers(const unsigned char* record, const FlightFile* file, const char* section); // 0x20755e80
void ConvertCloudDetails(const unsigned char* record, const FlightFile* file, const char* section); // 0x207567f0
void ConvertPanels(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20756a10
void ConvertPanel(const unsigned char* record, const FlightFile* file, int number); // 0x20756ab0
void ConvertRealism(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20756c20
void ConvertWindows(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20756f80
void ConvertWindow(const unsigned char* record, const FlightFile* file, int number); // 0x20757020
void ConvertMessageWindow(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20757590
void ConvertSimulatorState(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20757670
void ConvertCrash(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20757bd0
void ConvertGauges(const unsigned char* data, unsigned size, const FlightFile* file); // 0x20757d00
void ConvertStarterSwitch(void* value, char* text, int parse); // 0x20758210
void ConvertCloudCoverage(void* value, char* text, int parse); // 0x20758290
void ConvertThunderstormCoverage(void* value, char* text, int parse); // 0x207582d0
int FindSituationRecord(unsigned short type, const unsigned char* data, unsigned size); // 0x20758140, offset or -1

// Names of the values that old situations store as numbers.

// GLOBAL: FLIGHT 0x2075b0d8
static VariableName g_crashDetections[] = {
    { 0, "Off" },
    { 1, "Detect" },
    { 2, "Analysis" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b0f8
static VariableName g_axisIndicators[] = {
    { 0, "Off" },
    { 1, "4 Dots" },
    { 2, "Small V" },
    { 3, "Large V" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b120
static VariableName g_propAdvance[] = {
    { 0, "Fixed" },
    { 1, "Auto" },
    { 2, "Manual" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b140
static VariableName g_complexity[] = {
    { 0, "Very Sparse" },
    { 1, "Sparse" },
    { 2, "Normal" },
    { 3, "Dense" },
    { 4, "Very Dense" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b170
static VariableName g_displays[] = {
    { 0, "Off" },
    { 1, "Coordinates" },
    { 2, "FrameRate" },
    { 3, "Coordinates And FrameRate" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b198
static VariableName g_seasons[] = {
    { 0, "Winter" },
    { 1, "Spring" },
    { 2, "Summer" },
    { 3, "Fall" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b1c0
static VariableName g_starterSwitches[] = {
    { 0, "Off" },
    { 1, "Start" },
    { 2, "Gen" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b1e0
static VariableName g_magnetoSwitches[] = {
    { 0, "Off" },
    { 1, "Right" },
    { 2, "Left" },
    { 3, "Both" },
    { 4, "Start" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b210
static VariableName g_viewTypes[] = {
    { 0, "Normal" },
    { 1, "Map" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b228
static VariableName g_viewModes[] = {
    { 0, "Cockpit" },
    { 1, "Virtual Cockpit" },
    { 2, "Tower" },
    { 3, "Track" },
    { 4, "Spot" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b258
static VariableName g_mapModes[] = {
    { 0, "Map" },
    { 1, "Symbolic Map" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b270
static VariableName g_viewDirections[] = {
    { 0, "Foreward" },
    { 1, "Foreward Right" },
    { 2, "Right" },
    { 3, "Rear Right" },
    { 4, "Rear" },
    { 5, "Rear Left" },
    { 6, "Left" },
    { 7, "Foreward Left" },
    { 8, "Down" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b2c0
static VariableName g_spotTransitions[] = {
    { 0, "Roll" },
    { 1, "Loop" },
    { 2, "Fixed" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b2e0
static VariableName g_efisModes[] = {
    { 2, "VOR" },
    { 4, "ILS" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b2f8
static VariableName g_efisTypes[] = {
    { 0, "Rectangles" },
    { 1, "Telephone Poles" },
    { 2, "Yellow Brick Road" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b318
static VariableName g_efisDensities[] = {
    { 0, "Thin" },
    { 1, "Medium" },
    { 2, "Thick" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b338
static VariableName g_efisRanges[] = {
    { 0, "Short" },
    { 1, "Medium" },
    { 2, "Long" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b358
static VariableName g_efisNavAids[] = {
    { 0, "VOR 1" },
    { 1, "VOR 2" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b370
static VariableName g_tankSelectors[] = {
    { 0, "Off" },
    { 1, "All" },
    { 2, "Left" },
    { 3, "Right" },
    { 4, "Left Aux" },
    { 5, "Right Aux" },
    { 6, "Center" },
    { 12, "Crossfeed Left to Right" },
    { 13, "Crossfeed Right to Left" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b3c0
static VariableName g_localizers[] = {
    { 0, "Auto Select" },
    { 1, "Localizer 1" },
    { 2, "Localizer 2" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b3e0
static VariableName g_gaugeStates[] = {
    { 0, "Operative" },
    { 1, "Inoperative" },
    { 2, "Blanked" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b400
static VariableName g_cloudCoverages[] = {
    { 0, "Haze Only" },
    { 1, "Few 1/8" },
    { 2, "Few 2/8" },
    { 3, "Scattered 3/8" },
    { 4, "Scattered 4/8" },
    { 5, "Broken 5/8" },
    { 6, "Broken 6/8" },
    { 7, "Broken 7/8" },
    { 8, "Overcast" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b450
static VariableName g_thunderstormCoverages[] = {
    { 0, "Widely Scattered" },
    { 1, "Scattered" },
    { 2, "Dense" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075b470
static VariableName g_cloudTypes[] = {
    { 0, "User Defined" },
    { 1, "Cirrus" },
    { 2, "Cirrostratus" },
    { 3, "Cirrocumulus" },
    { 4, "Altostratus" },
    { 5, "Altocumulus" },
    { 6, "Stratocumulus" },
    { 7, "Nimbostratus" },
    { 8, "Stratus" },
    { 9, "Cumulus" },
    { 10, "Cumulonimbus" },
    { -1, NULL }
};

// Original: FLIGHT.DLL 0x207525b0
// FUNCTION: FLIGHT 0x207525b0
void ConvertSituations(unsigned event, unsigned data)
{
    if (event == NOTIFY_STARTUP) {
        ConvertFolder(FOLDER_SITUATIONS, TYPE_SITUATION);
        ConvertFolder(FOLDER_CHALLENGES, TYPE_SITUATION);
        ConvertFolder(FOLDER_ADVENTURES, TYPE_SITUATION);
        ConvertFolder(FOLDER_LESSONS, TYPE_SITUATION);
        ConvertFolder(FOLDER_PILOTS, TYPE_SITUATION);
    }
}

// Original: FLIGHT.DLL 0x20752600
// FUNCTION: FLIGHT 0x20752600
void ConvertFolder(unsigned folderId, FILETYPE type)
{
    int showing = FALSE;
    char* folder;
    unsigned i;
    char* format;
    FoundFlight* flights;
    unsigned count;
    char message[1024];
    ConversionProgress progress = { 0, AcceptDialog, 2, 1, 1, 0, 0, 0, 100, message };

    folder = NULL;
    format = NULL;

    if (ImportTable.utilities.link->findFlights(0, folderId, type, &count, &flights, NULL, NULL, NULL, 0)) {
        for (i = 0; i < count; ++i) {
            if (ImportTable.api.link->file_exist(flights[i].path, TYPE_FLIGHT)) {
                if (!showing) {
                    ImportTable.api.link->resource_string_get_alloc(TEXT_CONVERT_SITUATIONS, &format);
                    ImportTable.api.link->resource_string_get_alloc(folderId, &folder);
                    wsprintf(message, format, folder);
                    showing = TRUE;
                    progress.total = count;
                    ImportTable.api.link->dialog_show_modeless(DIALOG_PROGRESS, &progress);
                }
                ConvertSituation(&flights[i]);
            }
            if (showing) {
                progress.current = i;
                ImportTable.api.link->dialog_update_modeless();
            }
        }
        ImportTable.api.link->memory_free((void**)&flights);
        if (showing) {
            progress.unknown0c = 0;
            ImportTable.api.link->dialog_update_modeless();
        }
    }
    if (showing) {
        ImportTable.api.link->memory_free((void**)&folder);
        ImportTable.api.link->memory_free((void**)&format);
    }
}

// Original: FLIGHT.DLL 0x207527c0
// FUNCTION: FLIGHT 0x207527c0
void ConvertSituation(const FoundFlight* situation)
{
    unsigned char* data;
    unsigned long size;
    AFILE* input;
    FlightFile file;

    ImportTable.api.link->file_open(&input, (char*)situation->path, TYPE_SITUATION, OPEN_READ);
    ImportTable.api.link->file_size_get(input, &size);
    ImportTable.api.link->memory_alloc(1, size, (void**)&data, TRUE);
    ImportTable.api.link->file_read(input, data, size, NULL);
    ImportTable.api.link->file_close(input);

    ReadSituationHeader(data, size, &file, situation);
    ConvertHeader(data, size, &file);
    ConvertOptions(data, size, &file);
    ConvertDateTime(data, size, &file);
    ConvertPlane(data, size, &file);
    ConvertTower(data, size, &file);
    ConvertTrack(data, size, &file);
    ConvertDynamicTraffic(data, size, &file);
    ConvertEfis(data, size, &file);
    ConvertControls(data, size, &file);
    ConvertFuel(data, size, &file);
    ConvertAvionics(data, size, &file);
    ConvertAutopilot(data, size, &file);
    ConvertEngines(data, size, &file);
    ConvertSlew(data, size, &file);
    ConvertWeather(data, size, &file);
    ConvertPanels(data, size, &file);
    ConvertRealism(data, size, &file);
    ConvertWindows(data, size, &file);
    ConvertMessageWindow(data, size, &file);
    ConvertSimulatorState(data, size, &file);
    ConvertCrash(data, size, &file);
    ConvertGauges(data, size, &file);
    ImportTable.api.link->memory_free((void**)&data);
}

// Original: FLIGHT.DLL 0x20752a30
// FUNCTION: FLIGHT 0x20752a30
void ReadSituationHeader(const unsigned char* data, unsigned size, FlightFile* file, const FoundFlight* situation)
{
    int offset;

    ImportTable.api.link->string_copy(file->path, (char*)situation->path);
    file->type = TYPE_FLIGHT;
    file->title[0] = 0;
    offset = FindSituationRecord(SITUATION_TITLE, data, size);
    if (offset != -1)
        ImportTable.api.link->string_copy(file->title, (char*)(data + offset));

    file->description[0] = 0;
    offset = FindSituationRecord(SITUATION_DESCRIPTION, data, size);
    if (offset != -1)
        ImportTable.api.link->string_copy(file->description, (char*)(data + offset));

    file->applicationVersion.major = 1;
    file->applicationVersion.minor = 0;
    file->applicationVersion.build = 5020;
    file->flightVersion = 1;
}

// Original: FLIGHT.DLL 0x20752ae0
// FUNCTION: FLIGHT 0x20752ae0
void ConvertHeader(const unsigned char* data, unsigned size, const FlightFile* file)
{
    FlightVariable variables[] = {
        { "Title", 0, VARIABLE_RECORD, VARIABLE_TEXT, (void*)MAX_PATH },
        { "Description", (void*)offsetof(FlightFile, description), VARIABLE_RECORD, VARIABLE_TEXT, (void*)0x800 },
        { "AppVersion", (void*)offsetof(FlightFile, applicationVersion), VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertApplicationVersion },
        { "FlightVersion", (void*)offsetof(FlightFile, flightVersion), VARIABLE_RECORD, VARIABLE_INT },
        { 0 }
    };

    SaveVariables("Main", variables, (void*)file, file);
}

// Original: FLIGHT.DLL 0x20752bc0
// FUNCTION: FLIGHT 0x20752bc0
void ConvertOptions(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_TITLES, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Titles", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SOUND, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Sound", 0, VARIABLE_RECORD, VARIABLE_BOOL_CHAR };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PAUSE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Pause", 0, VARIABLE_RECORD, VARIABLE_BOOL_CHAR };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_AXIS_INDICATOR, data, size);
    if (offset != -1) {
        FlightVariable variable = { "AxisIndicator", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_axisIndicators };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SMOKE_ATC, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "SmokeSystem", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "ATC", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { 0 }
        };
        SaveVariables("Options", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_LAND_ME, data, size);
    if (offset != -1) {
        FlightVariable variable = { "LandMe", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_STROBE_LIGHTS, data, size);
    if (offset != -1) {
        FlightVariable variable = { "StrobeLights", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_CHAR };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PROP_ADVANCE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "PropAdvanceSelect", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_propAdvance };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_MOONLIGHT, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Moonlight", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SIM_SPEED, data, size);
    if (offset != -1) {
        FlightVariable variable = { "SimSpeed", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_FIXED3X2_WORD };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SCENERY, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "ShowStars", 0, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "ApproachLights", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "SceneryComplexity", (void*)8, VARIABLE_RECORD, VARIABLE_NAME_INT, g_complexity },
            { 0 }
        };
        SaveVariables("Options", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PITOT_HEAT, data, size);
    if (offset != -1) {
        FlightVariable variable = { "PitotHeat", 0, VARIABLE_RECORD, VARIABLE_BOOL_INT };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_FLIGHT_DISPLAY, data, size);
    if (offset != -1) {
        FlightVariable variable = { "FlightDisplay", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_displays };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SLEW_DISPLAY, data, size);
    if (offset != -1) {
        FlightVariable variable = { "SlewDisplay", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_displays };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_LANDING_LIGHTS, data, size);
    if (offset != -1) {
        FlightVariable variable = { "LandingLights", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT };
        SaveVariable("Options", &variable, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20753110
// FUNCTION: FLIGHT 0x20753110
void ConvertDateTime(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_DATE, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Day", 0, VARIABLE_RECORD, VARIABLE_SHORT },
            { "Year", (void*)2, VARIABLE_RECORD, VARIABLE_SHORT },
            { 0 }
        };
        SaveVariables("DateTimeSeason", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_TIME, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Hours", 0, VARIABLE_RECORD, VARIABLE_CHAR },
            { "Minutes", (void*)1, VARIABLE_RECORD, VARIABLE_CHAR },
            { 0 }
        };
        SaveVariables("DateTimeSeason", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SECONDS, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Seconds", 0, VARIABLE_RECORD, VARIABLE_CHAR };
        SaveVariable("DateTimeSeason", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_SEASON, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Season", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_seasons };
        SaveVariable("DateTimeSeason", &variable, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x207532c0
// FUNCTION: FLIGHT 0x207532c0
void ConvertPlane(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_AIRCRAFT, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Aircraft", 0, VARIABLE_RECORD, VARIABLE_TEXT };
        SaveVariable("Plane", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PLANE, data, size);
    if (offset != -1) {
        SIF48 latitude;
        ANGL48 longitude;
        SIF48 altitude;
        double pitch;
        double bank;
        double heading;
        const SituationPlane* record = (const SituationPlane*)(data + offset);
        FlightVariable variables[] = {
            { "Latitude", &latitude, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
            { "Longitude", &longitude, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
            { "Altitude", &altitude, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
            { "Pitch", &pitch, VARIABLE_DIRECT, VARIABLE_DOUBLE },
            { "Bank", &bank, VARIABLE_DIRECT, VARIABLE_DOUBLE },
            { "Heading", &heading, VARIABLE_DIRECT, VARIABLE_DOUBLE },
            { 0 }
        };

        latitude.f = record->position.latitudeFraction;
        latitude.i = record->position.latitude;
        longitude.lo = record->position.longitudeFraction;
        longitude.hi = record->position.longitude;
        altitude.f = record->position.altitudeFraction;
        altitude.i = record->position.altitude;
        pitch = 360.0 * (record->pitch / 4294967296.0);
        bank = 360.0 * (record->bank / 4294967296.0);
        heading = 360.0 * (record->heading / 4294967296.0);
        SaveVariables("Plane", variables, 0, file);
    }
}

// Original: FLIGHT.DLL 0x20753550
// FUNCTION: FLIGHT 0x20753550
void ConvertTower(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset = FindSituationRecord(SITUATION_TOWER, data, size);

    if (offset != -1) {
        LATLONALT position;
        const SituationPosition* record = (const SituationPosition*)(data + offset);
        FlightVariable variables[] = {
            { "Latitude", &position.lat, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
            { "Longitude", &position.lon, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
            { "Altitude", &position.alt, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
            { 0 }
        };

        position.lat.f = record->latitudeFraction;
        position.lat.i = record->latitude;
        position.lon.lo = record->longitudeFraction;
        position.lon.hi = record->longitude;
        position.alt.f = record->altitudeFraction;
        position.alt.i = record->altitude;
        SaveVariables("Tower", variables, 0, file);
    }
}

// Original: FLIGHT.DLL 0x20753660
// FUNCTION: FLIGHT 0x20753660
void ConvertTrack(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset = FindSituationRecord(SITUATION_TRACK, data, size);

    if (offset != -1) {
        LATLONALT position;
        const SituationPosition* record = (const SituationPosition*)(data + offset);
        FlightVariable variables[] = {
            { "Latitude", &position.lat, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
            { "Longitude", &position.lon, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
            { "Altitude", &position.alt, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
            { 0 }
        };

        position.lat.f = record->latitudeFraction;
        position.lat.i = record->latitude;
        position.lon.lo = record->longitudeFraction;
        position.lon.hi = record->longitude;
        position.alt.f = record->altitudeFraction;
        position.alt.i = record->altitude;
        SaveVariables("Track", variables, 0, file);
    }
}

// Original: FLIGHT.DLL 0x20753770
// FUNCTION: FLIGHT 0x20753770
void ConvertDynamicTraffic(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_DYNAMIC_TRAFFIC, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "AirTraffic", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "GroundTraffic", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "ServiceTraffic", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "OtherTraffic", (void*)6, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "Density", (void*)8, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_complexity },
            { 0 }
        };
        SaveVariables("Dynamic", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x207538b0
// FUNCTION: FLIGHT 0x207538b0
void ConvertEfis(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_EFIS_ACTIVE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Active", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_MODE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Mode", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_efisModes };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_TYPE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Type", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_efisTypes };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_DENSITY, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Density", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_efisDensities };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_RANGE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Range", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_efisRanges };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_NAV_AID, data, size);
    if (offset != -1) {
        FlightVariable variable = { "NavAid", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_efisNavAids };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_EFIS_ALTITUDE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "Altitude", 0, VARIABLE_RECORD, VARIABLE_SHORT };
        SaveVariable("EFIS", &variable, (void*)(data + offset), file);
    }
}

// Older files hold the handles in separate records.
// Original: FLIGHT.DLL 0x20753ad0
// FUNCTION: FLIGHT 0x20753ad0
void ConvertControls(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_SURFACES, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "SpoilersHandle", (void*)0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "LeftSpoiler", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "RightSpoiler", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "FlapsHandle", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "LeftFlap", (void*)0x10, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "RightFlap", (void*)0x14, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "GearsHandle", (void*)0x18, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "Gear1", (void*)0x1c, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "Gear2", (void*)0x20, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { "Gear3", (void*)0x24, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
            { 0 }
        };
        SaveVariables("Controls", variables, (void*)(data + offset), file);
    } else {
        offset = FindSituationRecord(SITUATION_SPOILERS, data, size);
        if (offset != -1) {
            int position;
            FlightVariable variables[] = {
                { "SpoilersHandle", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "LeftSpoiler", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "RightSpoiler", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { 0 }
            };

            position = *(const unsigned short*)(data + offset);
            if (position)
                position = HANDLE_MAXIMUM;
            SaveVariables("Controls", variables, (void*)(data + offset), file);
        }

        offset = FindSituationRecord(SITUATION_GEARS, data, size);
        if (offset != -1) {
            int position;
            FlightVariable variables[] = {
                { "GearsHandle", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "Gear1", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "Gear2", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "Gear3", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { 0 }
            };

            position = data[offset];
            if (position)
                position = HANDLE_MAXIMUM;
            SaveVariables("Controls", variables, (void*)(data + offset), file);
        }

        offset = FindSituationRecord(SITUATION_FLAPS, data, size);
        if (offset != -1) {
            int position;
            FlightVariable variables[] = {
                { "FlapsHandle", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "LeftFlap", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { "RightFlap", &position, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
                { 0 }
            };

            position = *(const unsigned short*)(data + offset) >> 1;
            SaveVariables("Controls", variables, (void*)(data + offset), file);
        }
    }

    offset = FindSituationRecord(SITUATION_YOKE, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "YokeY", (void*)0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
            { "YokeX", (void*)2, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
            { "Rudder", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
            { "ElevatorTrim", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
            { "LeftBrake", (void*)0xa, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
            { "RightBrake", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
            { "ParkingBrake", (void*)0xe, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
            { 0 }
        };
        SaveVariables("Controls", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20754100
// FUNCTION: FLIGHT 0x20754100
void ConvertFuel(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_TANK_SELECTOR, data, size);
    if (offset != -1) {
        FlightVariable variable = { "TankSelector", 0, VARIABLE_RECORD, VARIABLE_NAME_INT, g_tankSelectors };
        SaveVariable("Fuel", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_FUEL_ALL_TANKS, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Center", (void*)0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "LeftMain", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightMain", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "LeftAux", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightAux", (void*)0x10, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "LeftTip", (void*)0x14, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightTip", (void*)0x18, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { 0 }
        };
        SaveVariables("Fuel", variables, (void*)(data + offset), file);
        return;
    }

    offset = FindSituationRecord(SITUATION_FUEL_TANKS, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "LeftMain", (void*)0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightMain", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "LeftAux", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightAux", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "LeftTip", (void*)0x10, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightTip", (void*)0x14, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { 0 }
        };
        SaveVariables("Fuel", variables, (void*)(data + offset), file);
        return;
    }

    offset = FindSituationRecord(SITUATION_FUEL_LEFT, data, size);
    if (offset != -1) {
        FlightVariable variable = { "LeftMain", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT7 };
        SaveVariable("Fuel", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_FUEL_RIGHT, data, size);
    if (offset != -1) {
        FlightVariable variable = { "RightMain", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT7 };
        SaveVariable("Fuel", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_FUEL_AUXILIARY, data, size);
    if (offset != -1) {
        int left;
        int right;
        FlightVariable variables[] = {
            { "LeftAux", &left, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { "RightAux", &right, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_PERCENT23 },
            { 0 }
        };

        right = 0;
        left = 0;
        ImportTable.api.link->memory_copy(&left, (void*)(data + offset), 3);
        ImportTable.api.link->memory_copy(&right, (void*)(data + offset + 3), 3);
        SaveVariables("Fuel", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20754600
// FUNCTION: FLIGHT 0x20754600
void ConvertAvionics(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_FREQUENCIES_OLD, data, size);
    offset = FindSituationRecord(SITUATION_FREQUENCIES, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "ADFActive", 0, VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertAdfFrequency },
            { "Comm1Active", (void*)2, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_COM_FREQUENCY },
            { "Nav1Active", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_NAV_FREQUENCY },
            { "Nav2Active", (void*)6, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_NAV_FREQUENCY },
            { "Transponder", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRANSPONDER },
            { 0 }
        };
        SaveVariables("Avionics", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_COURSES, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "OBS1", 0, VARIABLE_RECORD, VARIABLE_SHORT },
            { "OBS2", (void*)2, VARIABLE_RECORD, VARIABLE_SHORT },
            { 0 }
        };
        SaveVariables("Avionics", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_LOCALIZER, data, size);
    if (offset != -1) {
        FlightVariable variable = { "LocalizerSelect", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_localizers };
        SaveVariable("Avionics", &variable, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20754840
// FUNCTION: FLIGHT 0x20754840
void ConvertAutopilot(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_AUTOPILOT, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "MasterSwitch", 0, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "WingLeveler", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "Nav1Lock", (void*)8, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "HeadingLock", (void*)0xc, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "HeadingValue", (void*)0x10, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_COURSE },
            { "AltitudeLock", (void*)0x12, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "AltitudeValue", (void*)0x16, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_LENGTH_FEET },
            { "AttitudeHold", (void*)0x1a, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "AirspeedHold", (void*)0x1e, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "AirspeedValue", (void*)0x22, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_DISTANCE_METERS },
            { "MachHold", (void*)0x26, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "MachValue", (void*)0x2a, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_SMALL_FIXED32 },
            { "VerticalSpeedHold", (void*)0x2e, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "VerticalSpeedValue", (void*)0x32, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_LENGTH_METERS },
            { "RPMHold", (void*)0x36, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "RPMValue", (void*)0x3a, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_DISTANCE_METERS },
            { "GlideslopeHold", (void*)0x3e, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "ApproachHold", (void*)0x42, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "BackCourseHold", (void*)0x46, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "YawDamper", (void*)0x4a, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "ToGa", (void*)0x4e, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { "AutoThrottleArm", (void*)0x52, VARIABLE_RECORD, VARIABLE_BOOL_INT },
            { 0 }
        };
        SaveVariables("AutoPilot", variables, (void*)(data + offset), file);
        return;
    }

    offset = FindSituationRecord(SITUATION_AUTOPILOT_OLD, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "MasterSwitch", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "WingLeveler", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "Nav1Lock", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "HeadingLock", (void*)6, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "HeadingValue", (void*)8, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_COURSE },
            { "AltitudeLock", (void*)0xa, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "AltitudeValue", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_HEIGHT_FEET },
            { "AttitudeHold", (void*)0xe, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "GlideslopeHold", (void*)0x10, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "ApproachHold", (void*)0x12, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "BackCourseHold", (void*)0x14, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { 0 }
        };
        SaveVariables("AutoPilot", variables, (void*)(data + offset), file);

        offset = FindSituationRecord(SITUATION_AUTOPILOT_ALTITUDE, data, size);
        if (offset != -1) {
            FlightVariable variable = { "AltitudeValue", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_LENGTH_FEET };
            SaveVariable("AutoPilot", &variable, (void*)(data + offset), file);
        }

        offset = FindSituationRecord(SITUATION_YAW_DAMPER, data, size);
        if (offset != -1) {
            FlightVariable variable = { "YawDamper", 0, VARIABLE_RECORD, VARIABLE_BOOL_INT };
            SaveVariable("AutoPilot", &variable, (void*)(data + offset), file);
        }
    }
}

// Original: FLIGHT.DLL 0x20755000
// FUNCTION: FLIGHT 0x20755000
void ConvertEngines(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_ENGINE1, data, size);
    if (offset != -1)
        ConvertEngine(data + offset, file, "Engine.1");
    offset = FindSituationRecord(SITUATION_ENGINE2, data, size);
    if (offset != -1)
        ConvertEngine(data + offset, file, "Engine.2");
    offset = FindSituationRecord(SITUATION_ENGINE3, data, size);
    if (offset != -1)
        ConvertEngine(data + offset, file, "Engine.3");
    offset = FindSituationRecord(SITUATION_ENGINE4, data, size);
    if (offset != -1)
        ConvertEngine(data + offset, file, "Engine.4");

    // Newer files hold the thrust as four integers.
    offset = FindSituationRecord(SITUATION_THRUST, data, size);
    if (offset != -1) {
        ImportTable.api.link->configuration_int_set_private("Engine.1", "Thrust", ((const unsigned long*)(data + offset))[0], (char*)file->path, file->type);
        ImportTable.api.link->configuration_int_set_private("Engine.2", "Thrust", ((const unsigned long*)(data + offset))[1], (char*)file->path, file->type);
        ImportTable.api.link->configuration_int_set_private("Engine.3", "Thrust", ((const unsigned long*)(data + offset))[2], (char*)file->path, file->type);
        ImportTable.api.link->configuration_int_set_private("Engine.4", "Thrust", ((const unsigned long*)(data + offset))[3], (char*)file->path, file->type);
    }
}

// Original: FLIGHT.DLL 0x20755130
// FUNCTION: FLIGHT 0x20755130
void ConvertEngine(const unsigned char* record, const FlightFile* file, const char* section)
{
    FlightVariable variables[] = {
        { "ThrottleLever", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "PropellerLever", (void*)2, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "MixtureLever", (void*)4, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "StarterSwitch", (void*)6, VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertStarterSwitch },
        { "Combustion", (void*)8, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "N1RPM", (void*)0xa, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "N2RPM", (void*)0xc, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "FuelFlow", (void*)0xe, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "FuelFlowStandard", (void*)0x10, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "Torque", (void*)0x12, VARIABLE_RECORD, VARIABLE_SHORT },
        { "AbsorbedTorque", (void*)0x14, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Thrust", (void*)0x16, VARIABLE_RECORD, VARIABLE_SHORT },
        { "BladeAngle", (void*)0x18, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "LeftMagneto", (void*)0x1a, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "RightMagneto", (void*)0x1c, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "AntiIce", (void*)0x1e, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "EPRBug", (void*)0x20, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "EGTBug", (void*)0x22, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "OilTemp", (void*)0x24, VARIABLE_RECORD, VARIABLE_SHORT },
        { "OilPressure", (void*)0x26, VARIABLE_RECORD, VARIABLE_SHORT },
        { "EPR", (void*)0x28, VARIABLE_RECORD, VARIABLE_SHORT },
        { "EGT", (void*)0x2a, VARIABLE_RECORD, VARIABLE_SHORT },
        { "ManifoldPressure", (void*)0x2c, VARIABLE_RECORD, VARIABLE_SHORT },
        { 0 }
    };

    SaveVariables(section, variables, (void*)record, file);
}

// Original: FLIGHT.DLL 0x207555f0
// FUNCTION: FLIGHT 0x207555f0
void ConvertSlew(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_SLEW, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Active", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "BankIncrement", (void*)2, VARIABLE_RECORD, VARIABLE_SHORT },
            { "HeadingIncrement", (void*)4, VARIABLE_RECORD, VARIABLE_SHORT },
            { "AltitudeIncrement", (void*)6, VARIABLE_RECORD, VARIABLE_SHORT },
            { "ForewardIncrement", (void*)8, VARIABLE_RECORD, VARIABLE_SHORT },
            { "SideIncrement", (void*)0xa, VARIABLE_RECORD, VARIABLE_SHORT },
            { "PitchIncrement", (void*)0xc, VARIABLE_RECORD, VARIABLE_SHORT },
            { 0 }
        };
        SaveVariables("Slew", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20755780
// FUNCTION: FLIGHT 0x20755780
void ConvertWeather(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_WEATHER, data, size);
    if (offset != -1) {
        const SituationWeather* record;
        FlightVariable variables[] = {
            { "AutoClouds", 0, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
            { "AutoWinds", (void*)1, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
            { "AutoFronts", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
            { "AutoTurb", (void*)3, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
            { "TemperatureVariance", (void*)0x1ca, VARIABLE_RECORD, VARIABLE_SHORT },
            { "CloudDeviation", (void*)0x1cc, VARIABLE_RECORD, VARIABLE_SHORT },
            { 0 }
        };
        record = (const SituationWeather*)(data + offset);
        SaveVariables("Weather.Global", variables, (void*)record, file);
        ConvertWeatherFront(&record->fronts[0], file, "Weather.Local1");
        ConvertWeatherFront(&record->fronts[1], file, "Weather.Local2");
        ConvertWeatherLayers(record->areas[0], file, "Weather.Global");
        ConvertWeatherLayers(record->areas[1], file, "Weather.Local1");
        ConvertWeatherLayers(record->areas[2], file, "Weather.Local2");
    }

    offset = FindSituationRecord(SITUATION_CLOUD_TURBULENCE, data, size);
    if (offset != -1) {
        FlightVariable variable = { "InCloudTurbulence", 0, VARIABLE_RECORD, VARIABLE_SHORT };
        SaveVariable("Weather.Global", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_CLOUD_DETAILS, data, size);
    if (offset != -1) {
        const unsigned char* record = data + offset;

        ConvertCloudDetails(record, file, "Weather.Global");
        ConvertCloudDetails(record + SITUATION_CLOUD_DETAILS_SIZE, file, "Weather.Local1");
        ConvertCloudDetails(record + 2 * SITUATION_CLOUD_DETAILS_SIZE, file, "Weather.Local2");
    }

    FindSituationRecord(SITUATION_WEATHER_UNUSED, data, size);
}

// Original: FLIGHT.DLL 0x207559f0
// FUNCTION: FLIGHT 0x207559f0
void ConvertWeatherFront(const SituationFront* front, const FlightFile* file, const char* section)
{
    LATLON begin;
    LATLON end;
    LATLON center;
    FlightVariable variables[] = {
        { "Active", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "BeginLatitude", &begin.lat, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
        { "BeginLongitude", &begin.lon, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
        { "EndLatitude", &end.lat, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
        { "EndLongitude", &end.lon, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
        { "Width", (void*)0x12, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_NAUTICAL_MILES },
        { "Transition", (void*)0x16, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_NAUTICAL_MILES },
        { "Course", (void*)0x1a, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "Speed", (void*)0x1c, VARIABLE_RECORD, VARIABLE_SHORT },
        { "AutoClouds", (void*)0x1e, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
        { "AutoWinds", (void*)0x1f, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
        { "AutoFronts", (void*)0x20, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
        { "AutoTurb", (void*)0x21, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
        { "CenterLatitude", &center.lat, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
        { "CenterLongitude", &center.lon, VARIABLE_DIRECT, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
        { "Angle", (void*)0x2e, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "NorthDZ", (void*)0x30, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_FIXED32 },
        { "GlobalMix", (void*)0x34, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
        { "Name", (void*)0x36, VARIABLE_RECORD, VARIABLE_TEXT, (void*)0x20 },
        { 0 }
    };

    begin.lat.i = front->beginLatitude;
    begin.lon.hi = front->beginLongitude;
    end.lat.i = front->endLatitude;
    end.lon.hi = front->endLongitude;
    begin.lat.f = end.lat.f = begin.lon.lo = end.lon.lo = 0;
    center.lat.f = front->centerLatitudeFraction;
    center.lat.i = front->centerLatitude;
    center.lon.lo = front->centerLongitudeFraction;
    center.lon.hi = front->centerLongitude;
    SaveVariables(section, variables, (void*)front, file);
}

// Original: FLIGHT.DLL 0x20755e80
// FUNCTION: FLIGHT 0x20755e80
void ConvertWeatherLayers(const unsigned char* record, const FlightFile* file, const char* section)
{
    FlightVariable variables[] = {
        { "Cloud.Layer2.Top", 0, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer2.Bottom", (void*)2, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer2.Coverage", (void*)4, VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertCloudCoverage },
        { "Cloud.Layer2.Deviation", (void*)6, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer1.Top", (void*)8, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer1.Bottom", (void*)0xa, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer1.Coverage", (void*)0xc, VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertCloudCoverage },
        { "Cloud.Layer1.Deviation", (void*)0xe, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.ThunderLayer.Top", (void*)0x10, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.ThunderLayer.Bottom", (void*)0x12, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.ThunderLayer.Coverage", (void*)0x14, VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertThunderstormCoverage },
        { "Cloud.ThunderLayer.Deviation", (void*)0x16, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.Layer2.Altitude", (void*)0x18, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.Layer2.Temperature", (void*)0x1a, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.Layer1.Altitude", (void*)0x1c, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.Layer1.Temperature", (void*)0x1e, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.LowLayer.Altitude", (void*)0x20, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.LowLayer.Temperature", (void*)0x22, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.SurfaceLayer.Altitude", (void*)0x24, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.SurfaceLayer.Temperature", (void*)0x26, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Temperature.Variation", (void*)0x28, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Temperature.VariationRange", (void*)0x2a, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Pressure.BarometricPressure", (void*)0x2c, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Pressure.BarometricDrift", (void*)0x2e, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Wind.Layer2.Top", (void*)0x30, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer2.Bottom", (void*)0x32, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer2.Velocity", (void*)0x34, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer2.Direction", (void*)0x36, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "Wind.Layer2.Turbulence", (void*)0x38, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer2.Gusting", (void*)0x3a, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Wind.Layer1.Top", (void*)0x3c, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer1.Bottom", (void*)0x3e, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer1.Velocity", (void*)0x40, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer1.Direction", (void*)0x42, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "Wind.Layer1.Turbulence", (void*)0x44, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.Layer1.Gusting", (void*)0x46, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Wind.LowLayer.Top", (void*)0x48, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.LowLayer.Bottom", (void*)0x4a, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.LowLayer.Velocity", (void*)0x4c, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.LowLayer.Direction", (void*)0x4e, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "Wind.LowLayer.Turbulence", (void*)0x50, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.LowLayer.Gusting", (void*)0x52, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Wind.SurfaceLayer.Depth", (void*)0x54, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.SurfaceLayer.Velocity", (void*)0x56, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.SurfaceLayer.Direction", (void*)0x58, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "Wind.SurfaceLayer.Turbulence", (void*)0x5a, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Wind.SurfaceLayer.Gusting", (void*)0x5c, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { 0 }
    };

    SaveVariables(section, variables, (void*)record, file);
}

// Original: FLIGHT.DLL 0x207567f0
// FUNCTION: FLIGHT 0x207567f0
void ConvertCloudDetails(const unsigned char* record, const FlightFile* file, const char* section)
{
    FlightVariable variables[] = {
        { "Cloud.Layer2.CloudType", 0, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_cloudTypes },
        { "Cloud.Layer2.Icing", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Cloud.Layer2.Turbulence", (void*)4, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.Layer1.CloudType", (void*)6, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_cloudTypes },
        { "Cloud.Layer1.Icing", (void*)8, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Cloud.Layer1.Turbulence", (void*)0xa, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Cloud.ThunderLayer.CloudType", (void*)0xc, VARIABLE_RECORD, VARIABLE_NAME_SHORT, g_cloudTypes },
        { "Cloud.ThunderLayer.Icing", (void*)0xe, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
        { "Cloud.ThunderLayer.Turbulence", (void*)0x10, VARIABLE_RECORD, VARIABLE_SHORT },
        { "Visibility", (void*)0x12, VARIABLE_RECORD, VARIABLE_SHORT },
        { 0 }
    };

    SaveVariables(section, variables, (void*)record, file);
}

// Retail compares the size of the whole situation with the size of one panel, so panels
// are never converted from real files.
// Original: FLIGHT.DLL 0x20756a10
// FUNCTION: FLIGHT 0x20756a10
void ConvertPanels(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int number = 1;
    int offset;
    int position;

    offset = FindSituationRecord(SITUATION_PANEL, data, size);
    if (offset != -1 && size == SITUATION_PANEL_SIZE) {
        ConvertPanel(data + offset, file, number);
        position = offset - SITUATION_HEADER_SIZE + ((const unsigned short*)(data + offset))[-1];
        offset = FindSituationRecord(SITUATION_PANEL, data + position, size - position);
        while (offset != -1) {
            offset += position;
            ++number;
            ConvertPanel(data + offset, file, number);
            position = offset - SITUATION_HEADER_SIZE + ((const unsigned short*)(data + offset))[-1];
            offset = FindSituationRecord(SITUATION_PANEL, data + position, size - position);
        }
    }
}

// Original: FLIGHT.DLL 0x20756ab0
// FUNCTION: FLIGHT 0x20756ab0
void ConvertPanel(const unsigned char* record, const FlightFile* file, int number)
{
    char section[28];
    FlightVariable variables[] = {
        { "ScreenUniCoords", 0, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
        { "UndocCoords", (void*)0x10, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
        { "Visible", (void*)0x20, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_VISIBLE },
        { "Undocked", (void*)0x20, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_UNDOCKED },
        { "HiddenOn", (void*)0x20, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_HIDDEN },
        { "ID", (void*)0x24, VARIABLE_RECORD, VARIABLE_INT },
        { 0 }
    };

    wsprintfA(section, "Panel.%d", number);
    SaveVariables(section, variables, (void*)record, file);
}

// Original: FLIGHT.DLL 0x20756c20
// FUNCTION: FLIGHT 0x20756c20
void ConvertRealism(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_REALISM_FLAGS, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "ElevatorTrim", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)2 },
            { "GyroDrift", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)4 },
            { "LightsBurnout", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)8 },
            { "FastThrottleKill", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)0x10 },
            { "InstrumentLights", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)0x20 },
            { "BarometricDrift", 0, VARIABLE_RECORD, VARIABLE_FLAG_CHAR, (void*)0x40 },
            { 0 }
        };
        SaveVariables("Realism", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_REALISM_ENGINES, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "AirframeStress", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "TankSelection", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "EnginesStopNoFuel", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "EnginesFlameout", (void*)6, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "MagnetosEnabled", (void*)8, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "MixtureEnabled", (void*)0xa, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { 0 }
        };
        SaveVariables("Realism", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_RELIABILITY, data, size);
    if (offset != -1) {
        FlightVariable variable = { "ReliabilityLevel", 0, VARIABLE_RECORD, VARIABLE_SHORT };
        SaveVariable("Realism", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_REALISM_LEVEL, data, size);
    if (offset != -1) {
        FlightVariable variable = { "RealismLevel", 0, VARIABLE_RECORD, VARIABLE_SHORT };
        SaveVariable("Realism", &variable, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20756f80
// FUNCTION: FLIGHT 0x20756f80
void ConvertWindows(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int number = 1;
    int offset;
    int position;

    offset = FindSituationRecord(SITUATION_WINDOW, data, size);
    if (offset != -1) {
        ConvertWindow(data + offset, file, number);
        position = offset - SITUATION_HEADER_SIZE + ((const unsigned short*)(data + offset))[-1];
        offset = FindSituationRecord(SITUATION_WINDOW, data + position, size - position);
        while (offset != -1) {
            offset += position;
            ++number;
            ConvertWindow(data + offset, file, number);
            position = offset - SITUATION_HEADER_SIZE + ((const unsigned short*)(data + offset))[-1];
            offset = FindSituationRecord(SITUATION_WINDOW, data + position, size - position);
        }
    }
}

// Original: FLIGHT.DLL 0x20757020
// FUNCTION: FLIGHT 0x20757020
void ConvertWindow(const unsigned char* record, const FlightFile* file, int number)
{
    char section[28];
    int mapMode = 0;
    FlightVariable variables[] = {
        { "Order", 0, VARIABLE_RECORD, VARIABLE_INT },
        { "Active", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_INT },
        { "Undocked", (void*)8, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_UNDOCKED },
        { "Maximized", (void*)8, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_MAXIMIZED },
        { "ScreenUniCoords", (void*)0xc, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
        { "UndocCoords", (void*)0x1c, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
        { "ViewType", (void*)0x2c, VARIABLE_RECORD, VARIABLE_NAME_INT, g_viewTypes },
        { "ViewMode", (void*)0x30, VARIABLE_RECORD, VARIABLE_NAME_INT, g_viewModes },
        { "ViewDir", (void*)0x34, VARIABLE_RECORD, VARIABLE_NAME_INT, g_viewDirections },
        { "CockpitZoom", (void*)0x38, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "VirtualZoom", (void*)0x3a, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "TowerZoom", (void*)0x3c, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "TrackZoom", (void*)0x3e, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "SpotZoom", (void*)0x40, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "MapZoom", (void*)0x42, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_ZOOM },
        { "SpotDirection", (void*)0x44, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "SpotDistance", (void*)0x46, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_LENGTH },
        { "SpotTransitionType", (void*)0x4a, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_spotTransitions },
        { "SpotFastTransition", (void*)0x4b, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
        { "SpotAltitude", (void*)0x4c, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_LENGTH },
        { "PanHeading", (void*)0x54, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "PanPitch", (void*)0x56, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "PanBank", (void*)0x58, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_TRUE_HEADING },
        { "AutoFullScreen", (void*)0x5c, VARIABLE_RECORD, VARIABLE_BOOL_INT },
        { "MapMode", &mapMode, VARIABLE_DIRECT, VARIABLE_NAME_INT, g_mapModes },
        { 0 }
    };

    wsprintfA(section, "Window.%d", number);
    SaveVariables(section, variables, (void*)record, file);
}

// Original: FLIGHT.DLL 0x20757590
// FUNCTION: FLIGHT 0x20757590
void ConvertMessageWindow(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_MESSAGE_WINDOW, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Undocked", 0, VARIABLE_RECORD, VARIABLE_FLAG_INT, (void*)SITUATION_UNDOCKED },
            { "ScreenUniCoords", (void*)4, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
            { "UndocCoords", (void*)0x14, VARIABLE_RECORD, VARIABLE_INT_ARRAY, (void*)4 },
            { 0 }
        };
        SaveVariables("MessageWindow", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20757670
// FUNCTION: FLIGHT 0x20757670
void ConvertSimulatorState(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_DYNAMICS, data, size);
    if (offset != -1) {
        double height;
        FlightVariable variables[] = {
            { "Pitch", 0, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "Bank", (void*)8, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "Heading", (void*)0x10, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "PVelBodyAxis", (void*)0x18, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "BVelBodyAxis", (void*)0x20, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "HVelBodyAxis", (void*)0x28, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "XVelBodyAxis", (void*)0x30, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "YVelBodyAxis", (void*)0x38, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "ZVelBodyAxis", (void*)0x40, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "DynPres", (void*)0x48, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "AGL", &height, VARIABLE_DIRECT, VARIABLE_DOUBLE },
            { "SimOnGround", (void*)0x54, VARIABLE_RECORD, VARIABLE_BOOL_CHAR },
            { "PAccBodyAxis", (void*)0x58, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "BAccBodyAxis", (void*)0x60, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "HAccBodyAxis", (void*)0x68, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "XAccBodyAxis", (void*)0x70, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "YAccBodyAxis", (void*)0x78, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "ZAccBodyAxis", (void*)0x80, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "PVelWorld", (void*)0x88, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "BVelWorld", (void*)0x90, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "HVelWorld", (void*)0x98, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "XVelWorld", (void*)0xa0, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "YVelWorld", (void*)0xa8, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "ZVelWorld", (void*)0xb0, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { "IceAccum", (void*)0xb8, VARIABLE_RECORD, VARIABLE_DOUBLE },
            { 0 }
        };

        height = *(const unsigned long*)(data + offset + SITUATION_HEIGHT_OFFSET) * SITUATION_HEIGHT_TO_FEET;
        SaveVariables("SimVars", variables, (void*)(data + offset), file);
        return;
    }
    FindSituationRecord(SITUATION_DYNAMICS_OLD, data, size);
}

// Original: FLIGHT.DLL 0x20757bd0
// FUNCTION: FLIGHT 0x20757bd0
void ConvertCrash(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_CRASH_DETECTION, data, size);
    if (offset != -1) {
        FlightVariable variable = { "CrashDetection", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_crashDetections };
        SaveVariable("Crash", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_CRASH, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "AircraftDamage", 0, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "OffRunway", (void*)2, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { "WithOthers", (void*)4, VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
            { 0 }
        };
        SaveVariables("Crash", variables, (void*)(data + offset), file);
    }
}

// Original: FLIGHT.DLL 0x20757d00
// FUNCTION: FLIGHT 0x20757d00
void ConvertGauges(const unsigned char* data, unsigned size, const FlightFile* file)
{
    int offset;

    offset = FindSituationRecord(SITUATION_GAUGES, data, size);
    if (offset != -1) {
        FlightVariable variables[] = {
            { "Airspeed", 0, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "TurnCoordinator", (void*)1, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "DG", (void*)2, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Altimeter", (void*)3, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "AI", (void*)4, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "VSI", (void*)5, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Comm", (void*)6, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Nav", (void*)7, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Transponder", (void*)8, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "ADF", (void*)9, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Compass", (void*)0xa, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "PitotSystem", (void*)0xb, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "VacuumSystem", (void*)0xc, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Fuel", (void*)0xd, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Engine", (void*)0xe, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { "Electrical", (void*)0xf, VARIABLE_RECORD, VARIABLE_NAME_CHAR, g_gaugeStates },
            { 0 }
        };
        SaveVariables("Gauges", variables, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_KOLLSMAN, data, size);
    if (offset != -1) {
        FlightVariable variable = { "KollsmanSetting", 0, VARIABLE_RECORD, VARIABLE_NUMBER, (void*)NUMBER_PRESSURE_INCHES };
        SaveVariable("Gauges", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PANEL_LIGHTS_OLD, data, size);
    if (offset != -1) {
        FlightVariable variable = { "PanelLights", 0, VARIABLE_RECORD, VARIABLE_BOOL_CHAR };
        SaveVariable("Gauges", &variable, (void*)(data + offset), file);
    }

    offset = FindSituationRecord(SITUATION_PANEL_LIGHTS, data, size);
    if (offset != -1) {
        FlightVariable variable = { "PanelLights", 0, VARIABLE_RECORD, VARIABLE_BOOL_INT };
        SaveVariable("Gauges", &variable, (void*)(data + offset), file);
    }
}

// Returns the offset of the data of the first record with the type, or -1. The size of a
// record includes its header: two words, or a word and a doubleword from type 1000 on.
// Original: FLIGHT.DLL 0x20758140
// FUNCTION: FLIGHT 0x20758140
int FindSituationRecord(unsigned short type, const unsigned char* data, unsigned size)
{
    unsigned short recordType;
    unsigned recordSize;
    unsigned position = 0;

    while (position < size) {
        ImportTable.api.link->memory_copy(&recordType, (void*)(data + position), 2);
        position += 2;
        if (recordType != END_OF_SITUATION && position < size) {
            if (recordType < FIRST_LARGE_RECORD) {
                recordSize = 0;
                ImportTable.api.link->memory_copy(&recordSize, (void*)(data + position), 2);
                position += 2;
                recordSize -= 4;
            } else {
                recordSize = 0;
                ImportTable.api.link->memory_copy(&recordSize, (void*)(data + position), 4);
                position += 4;
                recordSize -= 6;
            }
        }
        if (recordType == type)
            return position;
        position += recordSize;
    }
    return -1;
}

// Original: FLIGHT.DLL 0x20758210
// FUNCTION: FLIGHT 0x20758210
void ConvertStarterSwitch(void* value, char* text, int parse)
{
    int position = *(unsigned short*)value;

    if (ImportTable.global.state->engine_type == 1)
        ImportTable.utilities.link->convertName(g_starterSwitches, &position, text, parse);
    else
        ImportTable.utilities.link->convertName(g_magnetoSwitches, &position, text, parse);
    *(unsigned short*)value = position;
}

// The coverage in eighths is in the upper three bits.
// Original: FLIGHT.DLL 0x20758290
// FUNCTION: FLIGHT 0x20758290
void ConvertCloudCoverage(void* value, char* text, int parse)
{
    int coverage = *(unsigned short*)value >> 13;

    ImportTable.utilities.link->convertName(g_cloudCoverages, &coverage, text, parse);
    coverage <<= 13;
    *(unsigned short*)value = coverage;
}

// Original: FLIGHT.DLL 0x207582d0
// FUNCTION: FLIGHT 0x207582d0
void ConvertThunderstormCoverage(void* value, char* text, int parse)
{
    int coverage = *(unsigned short*)value;

    ImportTable.utilities.link->convertName(g_thunderstormCoverages, &coverage, text, parse);
    *(unsigned short*)value = coverage;
}

// The text is "dddd.d". The value holds the middle three digits, GLOBAL::adf_ext_freq the
// first and the last one, all in BCD.
// Original: FLIGHT.DLL 0x20758310
// FUNCTION: FLIGHT 0x20758310
void ConvertAdfFrequency(void* value, char* text, int parse)
{
    if (parse) {
        ImportTable.global.state->adf_ext_freq = ((text[0] - '0') << 8) + (text[5] - '0');
        *(unsigned short*)value = ((text[1] - '0') << 8) + ((text[2] - '0') << 4) + (text[3] - '0');
    } else {
        ImportTable.numeric.link->formatValue(value, NUMBER_TRANSPONDER, text);
        text[0] = ((ImportTable.global.state->adf_ext_freq >> 8) & 0xf) + '0';
        text[1] = ((*(unsigned short*)value >> 8) & 0xf) + '0';
        text[2] = ((*(unsigned short*)value >> 4) & 0xf) + '0';
        text[3] = (*(unsigned short*)value & 0xf) + '0';
        text[4] = '.';
        text[5] = (ImportTable.global.state->adf_ext_freq & 0xf) + '0';
        text[6] = '\0';
    }
}
