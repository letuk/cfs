#include "module/functions.h"
#include "module/events.h"
#include "module/frame_timing.h"
#include "commands/main_menu.h"
#include "commands/menu_commands.h"
#include "commands/menu_state.h"
#include <fs6/game_mode.h>
#include <stdlib.h>

// Texts of ENGLISH.FLL. The first is "1" in versions that replace the web menu
// by a single home page entry.
typedef enum StartupText {
    TEXT_PREVIOUS_FLIGHT_TITLE = 0x2202,
    TEXT_PREVIOUS_FLIGHT_DESCRIPTION = 0x2203,
    TEXT_FONT_FILE = 0x9022,
    TEXT_SETUP_FOLDER = 0x9027,
    TEXT_SINGLE_WEB_ENTRY = 0xc000
} StartupText;

// DLG_SPIT_OPENING_SCREEN::target. AI_PLAYR opens the multiplayer wizard with
// MP_WIZARD_STARTUP_ZONE_LAUNCH for the first value.
typedef enum OpeningScreenTarget {
    OPENING_SCREEN_ZONE_LAUNCH = 5,
    OPENING_SCREEN_NORMAL = 6
} OpeningScreenTarget;

// GLOBAL: MAIN 0x20956480
static int g_menuDelayFrames = 0;

static void DelayMenus(void);

// Original: MAIN.DLL 0x20942920
// FUNCTION: MAIN 0x20942920
void StartMain(void)
{
    char argument[MAX_PATH];
    char fontPath[MAX_PATH];
    char name[_MAX_FNAME];
    char fontFile[MAX_PATH];
    char extension[_MAX_EXT];
    char setupFolder[MAX_PATH];
    char folder[_MAX_DRIVE + _MAX_DIR];
    char missionPath[MAX_PATH];
    FILETYPE type;
    int startMission = FALSE;
    int zoneLaunch;

    LoadPreferences();
    ImportTable.api.link->resource_string_get(TEXT_SINGLE_WEB_ENTRY, argument, sizeof(argument));
    if (argument[0] == '1') {
        g_helpMenu[7].MenuID = g_webMenu[5].MenuID;
        g_helpMenu[7].StringID = g_webMenu[5].StringID;
        g_helpMenu[7].Child = NULL;
    }
    ImportTable.api.link->menu_create(g_mainMenu);
    InitializeWeatherData();
    ImportTable.sound.link->initialize();
    CreateChecklistWindow();
    CreateOverlayMenu();

    if (ImportTable.api.link->command_line_string_get("MIS", argument, sizeof(argument)) == 0) {
        ImportTable.api.link->file_path_split(argument, folder, name, extension, &type);
        if (type == TYPE_MISSION || type == TYPE_NONE) {
            startMission = TRUE;
            ImportTable.api.link->file_path_make(missionPath, folder, name, extension);
        }
    }

    DelayMenus();
    ImportTable.graphics2d.link->updatePalette();
    InitializeClock();
    UpdateTimeZone(1, ImportTable.global.state->zulu_day);
    InitializeNavigation();
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleMenuNotification);
    ImportTable.events.link->add(CHAIN_18_HZ, HandleClockTick);
    if (ImportTable.global.state->weather_check) {
        ImportTable.global.state->global_auto_clouds = 1;
        ImportTable.global.state->global_auto_winds = 1;
        ImportTable.weather.link->createWeather();
    }
    ImportTable.controls.link->loadKeyboard();
    ImportTable.api.link->dialog_update_modeless();
    ImportTable.api.link->dialog_update_modeless();
    ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_STARTUP, 0);
    ImportTable.global.state->do_chain_18 = 1;
    ImportTable.global.state->do_chain_6 = 1;
    ImportTable.global.state->do_chain_1 = 1;
    RunFrame();

    if (startMission) {
        ImportTable.aiPlayer.link->startMission(missionPath, GAMEMODE_SINGLEMISSION, 0);
        return;
    }

    ImportTable.api.link->file_app_dir(fontPath);
    ImportTable.api.link->resource_string_get(TEXT_FONT_FILE, fontFile, sizeof(fontFile));
    ImportTable.api.link->resource_string_get(TEXT_SETUP_FOLDER, setupFolder, sizeof(setupFolder));
    ImportTable.api.link->file_path_make(fontPath, fontPath, setupFolder, fontFile);
    AddFontResource(fontPath);
    ImportTable.api.link->application_fullscreen_set(ImportTable.global.state->fullscreen_flag);

    zoneLaunch = FALSE;
    switch (ImportTable.api.link->command_line_switch_exists("ZoneLaunch")) {
    case SWITCH_NOT_FOUND:
        zoneLaunch = FALSE;
        break;
    case SWITCH_FOUND_NO_DATA:
        zoneLaunch = TRUE;
        break;
    case SWITCH_FOUND_WITH_DATA:
        zoneLaunch = TRUE;
        break;
    }
    if (zoneLaunch && (ImportTable.multiplayer.link->getStatus() & 1)) {
        ImportTable.aiPlayer.link->showOpeningScreen(OPENING_SCREEN_ZONE_LAUNCH);
        return;
    }
    ImportTable.aiPlayer.link->showOpeningScreen(OPENING_SCREEN_NORMAL);
}

// Original: MAIN.DLL 0x20942c10
// FUNCTION: MAIN 0x20942c10
static void SavePreviousFlight(void)
{
    char title[MAX_PATH];
    char description[512];

    ImportTable.api.link->resource_string_get(TEXT_PREVIOUS_FLIGHT_TITLE, title, sizeof(title));
    ImportTable.api.link->resource_string_get(TEXT_PREVIOUS_FLIGHT_DESCRIPTION, description, sizeof(description));
    ImportTable.flight.link->saveFlight(title, description);
}

// Original: MAIN.DLL 0x20942c70
// FUNCTION: MAIN 0x20942c70
void ShutdownMain(void)
{
    char fontPath[MAX_PATH];
    char fontFile[MAX_PATH];
    char setupFolder[MAX_PATH];

    ImportTable.api.link->file_app_dir(fontPath);
    ImportTable.api.link->resource_string_get(TEXT_FONT_FILE, fontFile, sizeof(fontFile));
    ImportTable.api.link->resource_string_get(TEXT_SETUP_FOLDER, setupFolder, sizeof(setupFolder));
    ImportTable.api.link->file_path_make(fontPath, fontPath, setupFolder, fontFile);
    RemoveFontResource(fontPath);
    SavePreviousFlight();
    ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_SHUTDOWN, 0);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleMenuNotification);
    ImportTable.aircraft.link->unloadAircraft();
    ImportTable.api.link->memory_free(&ImportTable.global.state->sim_state_ptr);
    ShutdownNavigation();
    ImportTable.windows.link->closeViews();
    ImportTable.controls.link->unloadKeyboard();
    ImportTable.api.link->menu_destroy();
    ImportTable.sound.link->shutdown();
    DestroyChecklistWindow();
    DestroyOverlayMenu();
    SavePreferences();
    ImportTable.flight.link->deleteTemporaryFlight();
}

static void EnableMenusAfterDelay(unsigned, unsigned);

// Original: MAIN.DLL 0x20942d80
// FUNCTION: MAIN 0x20942d80
static void DelayMenus(void)
{
    DisableMenus();
    ImportTable.api.link->application_show_wait(TRUE);
    ImportTable.events.link->add(CHAIN_FRAME, EnableMenusAfterDelay);
}

// Original: MAIN.DLL 0x20942da0
// FUNCTION: MAIN 0x20942da0
void DisableMenus(void)
{
    ImportTable.api.link->menu_attribute_set(MENU_FLIGHTS, MENU_DISABLED);
    ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT, MENU_DISABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD, MENU_DISABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS, MENU_DISABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS, MENU_DISABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP, MENU_DISABLED);
}

// Original: MAIN.DLL 0x20942e20
// FUNCTION: MAIN 0x20942e20
void EnableMenus(void)
{
    ImportTable.api.link->menu_attribute_set(MENU_FLIGHTS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP, MENU_ENABLED);
}

// Original: MAIN.DLL 0x20942ea0
// FUNCTION: MAIN 0x20942ea0
static void EnableMenusAfterDelay(unsigned event, unsigned data)
{
    if (++g_menuDelayFrames > 15) {
        EnableMenus();
        ImportTable.api.link->application_show_wait(FALSE);
        g_menuDelayFrames = 0;
        ImportTable.events.link->remove(CHAIN_FRAME, EnableMenusAfterDelay);
    }
}
