#include "module/functions.h"
#include "module/events.h"
#include "commands/key_events.h"
#include "commands/menu_commands.h"
#include "commands/menu_state.h"
#include <fs6/application_events.h>
#include <fs6/frontend_startup.h>
#include <fs6/game_mode.h>
#include <fs6/view_block.h>

// Commands of this range go to HandleControlCommand first.
typedef enum ControlCommand {
    CONTROL_COMMAND_FIRST = 0x80000,
    CONTROL_COMMAND_PANEL_SELECT_2 = 0x80001,
    CONTROL_COMMAND_SITUATION_RESET = 0x80005,
    CONTROL_COMMAND_LAST = 0x8ffff
} ControlCommand;

// AWIND::window_flags, verified in PANELS.DLL and WINDOW.DLL.
typedef enum WindowFlag {
    WINDOW_UNDOCKED = 0x40000000,
    WINDOW_VISIBLE = 0x80000000
} WindowFlag;

// GLOBAL::checklist_type when no checklist is shown. The menu code of COMBATFS
// adds MENU_CHECKLIST_FIRST to it, which gives MENU_CHECKLIST_NONE.
enum { CHECKLIST_TYPE_NONE = MENU_CHECKLIST_NONE - MENU_CHECKLIST_FIRST };

// Result bits of MULTIPLAYER.DLL +0x38.
enum { MULTIPLAYER_SESSION_ACTIVE = 2 };

// Data of the events on CHAIN_COMMAND. A handler sets handled.
typedef struct CommandMessage {
    unsigned command;
    int handled;
    unsigned data;
} CommandMessage;

// Memory block sent with EVENT_SHOW_ALERT. The receiver frees it.
typedef struct AlertMessage {
    int buttons;
    int icon;
    int fatal;
    char text[1];
} AlertMessage;

// Handles the menu commands and the application events of COMBATFS. Returns 0
// for a command nobody handled.
// Original: MAIN.DLL 0x20939dd0
// FUNCTION: MAIN 0x20939dd0
int HandleCommand(unsigned command, unsigned data)
{
    CommandMessage message;
    AWIND* window;
    SettingsDialogOptions options;
    message.command = command;
    message.handled = FALSE;
    message.data = data;
    window = (AWIND*)data;

    if (command >= CONTROL_COMMAND_FIRST && command <= CONTROL_COMMAND_LAST)
        HandleControlCommand(command, data);

    switch (command) {
    case MENU_FLIGHTS_END_FLIGHT:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_END_FLIGHT, 0);
        break;
    case MENU_MULTIPLAYER_CONNECT:
        ImportTable.multiplayer.link->showConnection(MULTIPLAYER_UI_STARTUP_IMMEDIATE, MP_WIZARD_STARTUP_NEW);
        break;
    case MENU_AIRCRAFT_CHANGE:
        ImportTable.aiPlayer.link->showAircraftDialog();
        break;
    case MENU_AIRCRAFT_SLEW:
        ImportTable.api.link->application_event(KEY_SLEW_TOGGLE, 0);
        break;
    case MENU_WORLD_GO_TO:
        if (ImportTable.aiPlayer.link->getGameMode() == GAMEMODE_QUICKCOMBAT)
            ImportTable.aiPlayer.link->showGoToDialog(GOTO_DIALOG_STARTUP_QC);
        else
            ImportTable.aiPlayer.link->showGoToDialog(GOTO_DIALOG_STARTUP_NORMAL);
        break;
    case MENU_WORLD_SCENERY_LIBRARY:
        ImportTable.facilities.link->showSceneryLibrary();
        break;
    case MENU_WORLD_SKIP_TO_NEXT_ACTION:
        ImportTable.api.link->application_event(KEY_SKIP_ACTION, 0);
        break;
    case MENU_WORLD_TIME_AND_WEATHER:
        ImportTable.aiPlayer.link->showTimeAndWeatherDialog();
        break;
    case MENU_OPTIONS_PAUSE:
        ImportTable.api.link->application_event(KEY_PAUSE_TOGGLE, 0);
        break;
    case MENU_OPTIONS_SOUND:
        ImportTable.api.link->application_event(KEY_SOUND_TOGGLE, 0);
        break;
    case MENU_OPTIONS_RADIO:
        ImportTable.api.link->application_event(KEY_TOGGLE_RADIO, 0);
        break;
    case MENU_OPTIONS_SETTINGS:
        ImportTable.api.link->memory_set(&options, 0, sizeof(options));
        if (ImportTable.multiplayer.link->getStatus() & MULTIPLAYER_SESSION_ACTIVE)
            options.allowRealismChanges = FALSE;
        else
            options.allowRealismChanges = TRUE;
        ImportTable.aiPlayer.link->showSettingsDialog(&options);
        break;

    // GLOBAL::sim_speed is the simulation rate with 8 fraction bits.
    case MENU_RATE_MINIMUM:
        ImportTable.global.state->sim_speed = 0x40;
        break;
    case MENU_RATE_HALF:
        ImportTable.global.state->sim_speed = 0x80;
        break;
    case MENU_RATE_NORMAL:
        ImportTable.global.state->sim_speed = 0x100;
        break;
    case MENU_RATE_2X:
        ImportTable.global.state->sim_speed = 0x200;
        break;
    case MENU_RATE_4X:
        ImportTable.global.state->sim_speed = 0x400;
        break;
    case MENU_RATE_8X:
        ImportTable.global.state->sim_speed = 0x800;
        break;
    case MENU_RATE_16X:
        ImportTable.global.state->sim_speed = 0x1000;
        break;
    case MENU_RATE_32X:
        ImportTable.global.state->sim_speed = 0x2000;
        break;
    case MENU_RATE_64X:
        ImportTable.global.state->sim_speed = 0x4000;
        break;
    case MENU_RATE_MAXIMUM:
        ImportTable.global.state->sim_speed = 0x8000;
        break;

    case MENU_VIEWS_FULL_SCREEN:
        ImportTable.events.link->post(CHAIN_COMMAND, MENU_VIEWS_FULL_SCREEN, (unsigned)&message);
        ImportTable.global.state->fullscreen_flag = !ImportTable.global.state->fullscreen_flag;
        ImportTable.api.link->application_fullscreen_set(ImportTable.global.state->fullscreen_flag);
        break;
    case MENU_VIEWS_TACTICAL_DISPLAY:
        ImportTable.api.link->application_event(KEY_TOGGLE_RADAR, 0);
        break;
    case MENU_VIEWS_ENEMY_INDICATOR:
        ImportTable.api.link->application_event(KEY_TOGGLE_ENEMY_INDICATOR, 0);
        break;
    case MENU_VIEWS_AIRCRAFT_LABELS:
        ImportTable.api.link->application_event(KEY_TOGGLE_AIRCRAFT_LABELS, 0);
        break;
    case MENU_VIEWS_STATUS_MESSAGES:
        ImportTable.api.link->application_event(KEY_TOGGLE_DAMAGE_TEXT, 0);
        break;
    case MENU_VIEWS_UNDOCK:
        ImportTable.api.link->application_event(EVENT_WINDOW_UNDOCK, (unsigned)ImportTable.global.state->pactive_awind);
        break;
    case MENU_VIEWS_CLOSE:
        ImportTable.api.link->application_event(KEY_CLOSE_VIEW, 0);
        break;
    case MENU_FORWARD_INSTRUMENT_PANEL:
        ImportTable.windows.link->showInstrumentPanel(ImportTable.global.state->pactive_awind, TRUE);
        break;
    case MENU_FORWARD_HUD:
        ImportTable.windows.link->showHud(ImportTable.global.state->pactive_awind, TRUE);
        break;
    case MENU_FORWARD_MAXIMIZED:
        ImportTable.windows.link->showForwardMaximized(ImportTable.global.state->pactive_awind, TRUE);
        break;
    case MENU_PANEL_ALL_ON:
        ImportTable.api.link->application_event(KEY_PANEL_TOGGLE, 0);
        break;

    case MENU_NEW_VIEW_COCKPIT:
        ImportTable.api.link->application_event(KEY_NEW_VIEW, VIEW_MODE_COCKPIT);
        break;
    case MENU_NEW_VIEW_VIRTUAL_COCKPIT:
        ImportTable.api.link->application_event(KEY_NEW_VIEW, VIEW_MODE_VIRTUAL_COCKPIT);
        break;
    case MENU_NEW_VIEW_SPOT_PLANE:
        ImportTable.api.link->application_event(KEY_NEW_VIEW, VIEW_MODE_SPOT);
        break;
    case MENU_NEW_VIEW_MAP:
        ImportTable.api.link->application_event(KEY_NEW_MAP, 0);
        break;
    case MENU_VIEW_MODE_COCKPIT:
        ImportTable.api.link->application_event(EVENT_WINDOW_COCKPIT, (unsigned)ImportTable.global.state->pactive_awind);
        break;
    case MENU_VIEW_MODE_MAP:
        ImportTable.api.link->application_event(EVENT_WINDOW_MAP, (unsigned)ImportTable.global.state->pactive_awind);
        break;
    case MENU_VIEW_MODE_SPOT_PLANE:
        ImportTable.api.link->application_event(EVENT_WINDOW_SPOT, (unsigned)ImportTable.global.state->pactive_awind);
        break;
    case MENU_VIEW_MODE_VIRTUAL_COCKPIT:
        ImportTable.api.link->application_event(EVENT_WINDOW_VIRTUAL, (unsigned)ImportTable.global.state->pactive_awind);
        break;

    case MENU_HELP_KEYBOARD_REFERENCE:
        ToggleOverlayMenu();
        break;
    case MENU_HELP_ABOUT:
        ShowAboutDialog();
        break;
    case MENU_CHECKLIST_NONE:
        ShowChecklist(FALSE);
        ImportTable.global.state->checklist_type = CHECKLIST_TYPE_NONE;
        break;
    case KEY_INVOKE_HELP:
        ImportTable.api.link->application_event(MENU_HELP_CONTENTS, 0);
        break;

    case EVENT_MENU_MODE_START:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_MENU_MODE_START, 0);
        break;
    case EVENT_MENU_MODE_STOP:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_MENU_MODE_STOP, 0);
        break;
    case EVENT_CONTEXT_MENU_MODE_START:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_CONTEXT_MENU_MODE_START, 0);
        break;
    case EVENT_CONTEXT_MENU_MODE_STOP:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_CONTEXT_MENU_MODE_STOP, 0);
        break;
    case EVENT_DIALOG_MODE_START:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_DIALOG_MODE_START, 0);
        break;
    case EVENT_DIALOG_MODE_STOP:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_DIALOG_MODE_STOP, 0);
        break;
    case EVENT_DIALOG_FRAME:
        ImportTable.events.link->post(CHAIN_DIALOG_FRAME, 0, 0);
        break;
    case EVENT_ACTIVATE:
        if (!data && ImportTable.global.state->frame_count
            && !(ImportTable.multiplayer.link->getStatus() & MULTIPLAYER_SESSION_ACTIVE)
            && ImportTable.global.state->pause_on_lost_focus)
            ImportTable.api.link->application_event(KEY_PAUSE_ON, 0);
        break;
    case EVENT_MEMORY_LOW:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_MEMORY_LOW, 0);
        break;

    case EVENT_WINDOW_SELECT:
        if (window->window_type == WINDOW_TYPE_VIEW)
            ImportTable.windows.link->activateView(window);
        break;
    case EVENT_WINDOW_COCKPIT:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_NORMAL);
        ImportTable.windows.link->setViewMode(window, VIEW_MODE_COCKPIT);
        break;
    case EVENT_WINDOW_VIRTUAL:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_NORMAL);
        ImportTable.windows.link->setViewMode(window, VIEW_MODE_VIRTUAL_COCKPIT);
        break;
    case EVENT_WINDOW_TOWER:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_NORMAL);
        ImportTable.windows.link->setViewMode(window, VIEW_MODE_TOWER);
        break;
    case EVENT_WINDOW_SPOT:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_NORMAL);
        ImportTable.windows.link->setViewMode(window, VIEW_MODE_SPOT);
        break;
    case EVENT_WINDOW_MAP:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_MAP);
        ImportTable.windows.link->setMapMode(window, MAP_MODE_MAP);
        break;
    case EVENT_WINDOW_SYMBOLIC_MAP:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_MAP);
        ImportTable.windows.link->setMapMode(window, MAP_MODE_SYMBOLIC_MAP);
        break;
    case EVENT_WINDOW_TRACK:
        ImportTable.windows.link->setViewType(window, VIEW_TYPE_NORMAL);
        ImportTable.windows.link->setViewMode(window, VIEW_MODE_TRACK);
        break;
    case EVENT_WINDOW_MAXIMIZE:
        ImportTable.windows.link->toggleMaximized(window, TRUE);
        break;
    case EVENT_WINDOW_UNDOCK:
        if (window) {
            ImportTable.windows.link->restoreWindow(window, TRUE);
            window->window_flags ^= WINDOW_UNDOCKED;
            ImportTable.api.link->app_window_set(window);
        }
        break;
    case EVENT_WINDOW_CLOSE:
        if (window->window_type == WINDOW_TYPE_VIEW)
            ImportTable.windows.link->closeView(window, FALSE);
        else if (window->window_type == WINDOW_TYPE_PANEL)
            ImportTable.panels.link->hidePanel(window);
        else
            ImportTable.windows.link->hideWindow(window);
        break;

    case EVENT_CHAINS_RESET:
        InterlockedExchange((long*)&ImportTable.global.state->do_chain_1, 0);
        InterlockedExchange((long*)&ImportTable.global.state->do_chain_6, 0);
        InterlockedExchange((long*)&ImportTable.global.state->do_chain_18, 0);
        break;
    case EVENT_APPLICATION_RESTART:
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_APPLICATION_RESTART, data);
        break;
    case EVENT_SHOW_ALERT: {
        AlertMessage* alert = (AlertMessage*)data;
        if (alert) {
            ImportTable.utilities.link->message(alert->buttons, alert->icon, alert->text, 0, 0, 0, 0, 0);
            if (alert->fatal) {
                ImportTable.api.link->memory_free((void**)&alert);
                ImportTable.api.link->application_abort();
            } else {
                ImportTable.api.link->memory_free((void**)&alert);
            }
        }
        break;
    }
    case EVENT_SHOW_OPENING_SCREEN:
        ImportTable.aiPlayer.link->showOpeningScreen(data);
        break;
    case EVENT_LOAD_AIRCRAFT:
        if (data) {
            ImportTable.aircraft.link->loadAircraft((const void*)data);
            ImportTable.flight.link->saveTemporaryFlight();
        }
        break;

    default:
        if (command >= MENU_VIEW_WINDOW_FIRST && command < MENU_PANEL_WINDOW_FIRST) {
            AWIND* view = ImportTable.windows.link->findWindow(command, WINDOW_TYPE_VIEW);
            if (view)
                ImportTable.windows.link->activateView(view);
        } else if (command >= MENU_CHECKLIST_FIRST && command < MENU_CHECKLIST_END) {
            SelectChecklist(command - MENU_CHECKLIST_FIRST);
            ImportTable.global.state->checklist_type = command - MENU_CHECKLIST_FIRST;
        } else if (command >= MENU_PANEL_WINDOW_FIRST && command < MENU_CHECKLIST_FIRST) {
            AWIND* panel = ImportTable.windows.link->findWindow(command, WINDOW_TYPE_PANEL);
            if (panel) {
                if (panel->window_flags & WINDOW_VISIBLE)
                    ImportTable.panels.link->hidePanel(panel);
                else
                    ImportTable.panels.link->showPanel(panel);
            }
        } else {
            ImportTable.events.link->post(CHAIN_COMMAND, command, (unsigned)&message);
            if (!message.handled)
                return FALSE;
        }
        break;
    }
    return TRUE;
}

// Updates the menu entries before Windows opens a menu.
// Original: MAIN.DLL 0x2093aaf0
// FUNCTION: MAIN 0x2093aaf0
void HandleMenuNotification(unsigned notification, unsigned data)
{
    if (notification == NOTIFY_MENU_MODE_START)
        UpdateMenuState();
}

// CONTROLS.DLL sends these commands for its PANEL_SELECT_2 and SITUATION_RESET
// events.
// Original: MAIN.DLL 0x2093ab00
// FUNCTION: MAIN 0x2093ab00
void HandleControlCommand(unsigned command, unsigned data)
{
    switch (command) {
    case CONTROL_COMMAND_PANEL_SELECT_2:
        break;
    case CONTROL_COMMAND_SITUATION_RESET:
        ImportTable.flight.link->reloadFlight();
        break;
    }
}
