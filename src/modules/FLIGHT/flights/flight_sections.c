#include <stdio.h>

#include "flights/flight_sections.h"

#define EVENT_SLEW_ON 0x100c3
#define EVENT_SLEW_OFF 0x100c2

// GLOBAL: FLIGHT 0x2075ece8
double g_pitch;
// GLOBAL: FLIGHT 0x2075ecf0
double g_heading;
// GLOBAL: FLIGHT 0x2075ed00
char g_aircraftTitle[MAX_PATH];
// GLOBAL: FLIGHT 0x2075ee08
double g_bank;

// Original: FLIGHT.DLL 0x20758af0
// FUNCTION: FLIGHT 0x20758af0
void LoadMainSection(FlightFile* file)
{
    LoadVariables("Main", g_mainVariables, file, file);
}

// Original: FLIGHT.DLL 0x20758b10
// FUNCTION: FLIGHT 0x20758b10
void SaveMainSection(FlightFile* file)
{
    SaveVariables("Main", g_mainVariables, file, file);
}

// Original: FLIGHT.DLL 0x20758b30
// FUNCTION: FLIGHT 0x20758b30
void ConvertApplicationVersion(void* value, char* text, int parse)
{
    FlightVersion* version = (FlightVersion*)value;

    if (parse)
        sscanf(text, "%d.%d.%d", &version->major, &version->minor, &version->build);
    else
        sprintf(text, "%d.%d.%d", version->major, version->minor, version->build);
}

// Original: FLIGHT.DLL 0x20758b80
// FUNCTION: FLIGHT 0x20758b80
void LoadTowerSection(FlightFile* file)
{
    LoadVariables("Tower", g_towerVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758ba0
// FUNCTION: FLIGHT 0x20758ba0
void SaveTowerSection(FlightFile* file)
{
    SaveVariables("Tower", g_towerVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758bc0
// FUNCTION: FLIGHT 0x20758bc0
void LoadTrackSection(FlightFile* file)
{
    LoadVariables("Track", g_trackVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758be0
// FUNCTION: FLIGHT 0x20758be0
void SaveTrackSection(FlightFile* file)
{
    SaveVariables("Track", g_trackVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758c00
// FUNCTION: FLIGHT 0x20758c00
void LoadControlsSection(FlightFile* file)
{
    LoadVariables("Controls", g_controlVariables, 0, file);
    ImportTable.controls.link->unknown28(0);
    ImportTable.controls.link->unknown2c(0);
    ImportTable.controls.link->unknown30(0);
    ImportTable.controls.link->unknown34(0);
    ImportTable.controls.link->unknown38(0, 0);
    ImportTable.controls.link->unknown38(0, 1);
    ImportTable.controls.link->unknown38(0, 2);
}

// Original: FLIGHT.DLL 0x20758c70
// FUNCTION: FLIGHT 0x20758c70
void SaveControlsSection(FlightFile* file)
{
    SaveVariables("Controls", g_controlVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758c90
// FUNCTION: FLIGHT 0x20758c90
void LoadOptionsSection(FlightFile* file)
{
    LoadVariables("Options", g_optionVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758cb0
// FUNCTION: FLIGHT 0x20758cb0
void SaveOptionsSection(FlightFile* file)
{
    SaveVariables("Options", g_optionVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758cd0
// FUNCTION: FLIGHT 0x20758cd0
void SaveDynamicSection(FlightFile* file)
{
    SaveVariables("Dynamic", g_dynamicVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758cf0
// FUNCTION: FLIGHT 0x20758cf0
void LoadDynamicSection(FlightFile* file)
{
    LoadVariables("Dynamic", g_dynamicVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758d10
// FUNCTION: FLIGHT 0x20758d10
void LoadEFISSection(FlightFile* file)
{
    LoadVariables("EFIS", g_efisVariables, 0, file);
    ImportTable.global.state->efis_init_flag = 1;
}

// Original: FLIGHT.DLL 0x20758d40
// FUNCTION: FLIGHT 0x20758d40
void SaveEFISSection(FlightFile* file)
{
    SaveVariables("EFIS", g_efisVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758d60
// FUNCTION: FLIGHT 0x20758d60
void LoadAvionicsSection(FlightFile* file)
{
    LoadVariables("Avionics", g_avionicsVariables, 0, file);
    ImportTable.controls.link->unknown48();
}

// Original: FLIGHT.DLL 0x20758d90
// FUNCTION: FLIGHT 0x20758d90
void SaveAvionicsSection(FlightFile* file)
{
    SaveVariables("Avionics", g_avionicsVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758db0
// FUNCTION: FLIGHT 0x20758db0
void SaveAutoPilotSection(FlightFile* file)
{
    SaveVariables("AutoPilot", g_autopilotVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758dd0
// FUNCTION: FLIGHT 0x20758dd0
void LoadAutoPilotSection(FlightFile* file)
{
    LoadVariables("AutoPilot", g_autopilotVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758df0
// FUNCTION: FLIGHT 0x20758df0
void SaveSlewSection(FlightFile* file)
{
    SaveVariables("Slew", g_slewVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758e10
// FUNCTION: FLIGHT 0x20758e10
void LoadSlewSection(FlightFile* file)
{
    LoadVariables("Slew", g_slewVariables, 0, file);
    if (ImportTable.global.state->slew_active)
        ImportTable.api.link->application_event(EVENT_SLEW_ON, 0);
    else
        ImportTable.api.link->application_event(EVENT_SLEW_OFF, 0);
}

// Original: FLIGHT.DLL 0x20758e60
// FUNCTION: FLIGHT 0x20758e60
void SaveRealismSection(FlightFile* file)
{
    SaveVariables("Realism", g_realismVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758e80
// FUNCTION: FLIGHT 0x20758e80
void LoadRealismSection(FlightFile* file)
{
    LoadVariables("Realism", g_realismVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758ea0
// FUNCTION: FLIGHT 0x20758ea0
void LoadCrashSection(FlightFile* file)
{
    LoadVariables("Crash", g_crashVariables, 0, file);
    ImportTable.global.state->analysis_mode = 0;
    ImportTable.global.state->analysis_course_clear = 1;
    ImportTable.global.state->analysis_course_record = 0;
    ImportTable.global.state->analysis_course_display = 0;
    ImportTable.global.state->emergency = 0;
}

// Original: FLIGHT.DLL 0x20758f00
// FUNCTION: FLIGHT 0x20758f00
void SaveCrashSection(FlightFile* file)
{
    SaveVariables("Crash", g_crashVariables, 0, file);
}

// Original: FLIGHT.DLL 0x20758f20
// FUNCTION: FLIGHT 0x20758f20
void LoadPlaneSection(FlightFile* file)
{
    g_aircraftTitle[0] = '\0';
    g_heading = 0;
    g_bank = 0;
    g_pitch = 0;
    if (!LoadVariables("Plane", g_planeVariables, 0, file)) {
        ImportTable.global.state->plane0time.pitch = (unsigned long)(4294967296.0 * (g_pitch / 360.0));
        ImportTable.global.state->plane0time.bank = (unsigned long)(4294967296.0 * (g_bank / 360.0));
        ImportTable.global.state->plane0time.heading = (unsigned long)(4294967296.0 * (g_heading / 360.0));
        if (ImportTable.global.state->stn_load_aircraft_flag && ImportTable.api.link->string_length(g_aircraftTitle))
            ImportTable.aircraft.link->loadAircraft(g_aircraftTitle);
    }
}

// Original: FLIGHT.DLL 0x20759020
// FUNCTION: FLIGHT 0x20759020
void SavePlaneSection(FlightFile* file)
{
    ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 1, g_aircraftTitle, sizeof(g_aircraftTitle));
    g_pitch = 360.0 * (ImportTable.global.state->plane0time.pitch / 4294967296.0);
    g_bank = 360.0 * (ImportTable.global.state->plane0time.bank / 4294967296.0);
    g_heading = 360.0 * (ImportTable.global.state->plane0time.heading / 4294967296.0);
    SaveVariables("Plane", g_planeVariables, 0, file);
}
