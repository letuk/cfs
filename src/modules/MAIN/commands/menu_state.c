#include "module/functions.h"
#include "commands/menu_commands.h"
#include "commands/menu_state.h"
#include <fs6/game_mode.h>
#include <fs6/view_block.h>

enum {
    WINDOW_MAXIMIZED = 0x20000000,
    WINDOW_UNDOCKED_FLAG = 0x40000000,
    PANEL_HUD = 0x40,
    MULTIPLAYER_ACTIVE = 2
};

// Original: MAIN.DLL 0x2093ab20
// FUNCTION: MAIN 0x2093ab20
void UpdateMenuState(void)
{
    int mode;
    AWIND* active;
    CombatDisplayOptions* options;
    AWIND** windows;
    int count;
    int i;

    ImportTable.api.link->menu_attribute_set(MENU_FLIGHTS_END_FLIGHT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_FLIGHTS_EXIT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_CHANGE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_CHECKLISTS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_SLEW, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD_TIME_AND_WEATHER, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD_GO_TO, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD_SKIP_TO_NEXT_ACTION, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_PAUSE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_SIMULATION_RATE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_SOUND, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_RADIO, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_SETTINGS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FULL_SCREEN, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_NEW_VIEW, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_VIEW_MODE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_UNDOCK, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_CLOSE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_TACTICAL_DISPLAY, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_ENEMY_INDICATOR, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_AIRCRAFT_LABELS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_STATUS_MESSAGES, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_INSTRUMENT_PANEL, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_HUD, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_MAXIMIZED, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WORLD_SCENERY_LIBRARY, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_GAME_CONTROLS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_OPTIMIZE_PERFORMANCE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_CONTENTS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_GLOSSARY, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_WEB, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_MICROSOFT_HOME_PAGE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_HELP_ABOUT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_MINIMUM, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_HALF, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_NORMAL, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_2X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_4X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_8X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_16X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_32X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_64X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_MAXIMUM, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_FREE_STUFF, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_PRODUCT_NEWS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_QUESTIONS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_ONLINE_SUPPORT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_SIMULATOR_HOME_PAGE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_SEND_FEEDBACK, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_BEST_OF_THE_WEB, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_SEARCH, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_TUTORIAL, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_WEB_MICROSOFT_HOME_PAGE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_COCKPIT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_VIRTUAL_COCKPIT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_SPOT_PLANE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_1543, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_1544, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_NEW_VIEW_MAP, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_COCKPIT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_VIRTUAL_COCKPIT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_SPOT_PLANE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_TOWER, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_1554, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_MAP, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_CHECKLIST_NONE, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_PANEL_ALL_ON, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_MULTIPLAYER_CONNECT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_MULTIPLAYER_SETTINGS, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_GO_TO_AIRPORT, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_GO_TO_EXACT_LOCATION, MENU_ENABLED);

    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FULL_SCREEN,
        ImportTable.global.state->fullscreen_flag != 0);
    mode = ImportTable.aiPlayer.link->getGameMode();
    if (mode == GAMEMODE_QUICKCOMBAT || mode == GAMEMODE_FREEFLIGHT)
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_SLEW,
            ImportTable.global.state->slew_active != 0);

    if (mode == GAMEMODE_SINGLEMISSION || mode == GAMEMODE_TRAININGMISSION) {
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_CHANGE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_SLEW, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_TIME_AND_WEATHER, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_GO_TO, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_SCENERY_LIBRARY, MENU_DISABLED);
    }
    if (mode == GAMEMODE_CAMPAIGN) {
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_CHANGE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_SLEW, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_TIME_AND_WEATHER, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_GO_TO, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_SCENERY_LIBRARY, MENU_DISABLED);
    }
    if (ImportTable.multiplayer.link->getStatus() & MULTIPLAYER_ACTIVE) {
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_CHANGE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_AIRCRAFT_SLEW, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_TIME_AND_WEATHER, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_GO_TO, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_SKIP_TO_NEXT_ACTION, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_SIMULATION_RATE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_SCENERY_LIBRARY, MENU_DISABLED);
    }

    if (ImportTable.global.state->pactive_viewblock) {
        unsigned viewCount;
        VIEWBLOCK* view;

        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_COCKPIT, MENU_ENABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_VIRTUAL_COCKPIT, MENU_ENABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_SPOT_PLANE, MENU_ENABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_TOWER, MENU_ENABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_MAP, MENU_ENABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_ENABLED);
        ImportTable.windows.link->listWindows(NULL, &viewCount, WINDOW_TYPE_VIEW);
        if (viewCount < 2)
            ImportTable.api.link->menu_attribute_set(MENU_VIEWS_CLOSE, MENU_DISABLED);

        view = ImportTable.global.state->pactive_viewblock;
        if (view->view_type == VIEW_TYPE_NORMAL) {
            switch (view->view_mode) {
            case VIEW_MODE_COCKPIT:
                if ((ImportTable.panels.link->getFlags() & PANEL_HUD) ||
                    (ImportTable.global.state->pactive_awind->window_flags & WINDOW_MAXIMIZED))
                    ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_DISABLED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_COCKPIT, MENU_CHECKED);
                break;
            case VIEW_MODE_VIRTUAL_COCKPIT:
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_VIRTUAL_COCKPIT, MENU_CHECKED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_DISABLED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_DISABLED);
                break;
            case VIEW_MODE_TOWER:
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_TOWER, MENU_CHECKED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_DISABLED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_DISABLED);
                break;
            case VIEW_MODE_SPOT:
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_SPOT_PLANE, MENU_CHECKED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_DISABLED);
                ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_DISABLED);
                break;
            }
        } else if (view->view_type == VIEW_TYPE_MAP) {
            switch (view->map_mode) {
            case MAP_MODE_MAP:
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_MAP, MENU_CHECKED);
                break;
            case MAP_MODE_SYMBOLIC_MAP:
                ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_SYMBOLIC_MAP, MENU_CHECKED);
                break;
            }
            ImportTable.api.link->menu_attribute_set(MENU_VIEWS_INSTRUMENT_PANEL, MENU_DISABLED);
            ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_DISABLED);
        }
    } else {
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_COCKPIT, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_VIRTUAL_COCKPIT, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_SPOT_PLANE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_TOWER, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEW_MODE_MAP, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_FORWARD_VIEW, MENU_DISABLED);
    }

    active = ImportTable.global.state->pactive_awind;
    if (active && !(active->window_flags & WINDOW_UNDOCKED_FLAG))
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_MAXIMIZE,
            (active->window_flags & WINDOW_MAXIMIZED) != 0);
    else
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_MAXIMIZE, MENU_DISABLED);

    active = ImportTable.global.state->pactive_awind;
    if (active) {
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_UNDOCK,
            (active->window_flags & WINDOW_UNDOCKED_FLAG) != 0);
    } else {
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_UNDOCK, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_CLOSE, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_VIEW_MODE, MENU_DISABLED);
    }

    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_SOUND,
        ImportTable.global.state->sound_master_request != 0);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_PAUSE,
        ImportTable.global.state->pause_flag != 0);
    ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_PAUSE,
        ImportTable.global.state->never_pause ? MENU_DISABLED : MENU_ENABLED);

    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_INSTRUMENT_PANEL,
        ImportTable.panels.link->isAnyVisible() && !(ImportTable.panels.link->getFlags() & PANEL_HUD));
    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_HUD,
        ImportTable.panels.link->isAnyVisible() && (ImportTable.panels.link->getFlags() & PANEL_HUD));
    ImportTable.api.link->menu_attribute_set(MENU_FORWARD_MAXIMIZED,
        !ImportTable.panels.link->isAnyVisible() && !(ImportTable.panels.link->getFlags() & PANEL_HUD));

    options = ImportTable.aiPlayer.link->getDisplayOptions();
    if (options) {
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_TACTICAL_DISPLAY, options->radar != 0);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_ENEMY_INDICATOR, options->enemyIndicator != 0);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_STATUS_MESSAGES, options->damageText != 0);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_AIRCRAFT_LABELS, options->aircraftLabels != 0);
        ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_RADIO, options->radio != 0);
    }
    if (mode == GAMEMODE_FREEFLIGHT) {
        ImportTable.api.link->menu_attribute_set(MENU_WORLD_SKIP_TO_NEXT_ACTION, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_OPTIONS_RADIO, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_TACTICAL_DISPLAY, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_ENEMY_INDICATOR, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_AIRCRAFT_LABELS, MENU_DISABLED);
        ImportTable.api.link->menu_attribute_set(MENU_VIEWS_STATUS_MESSAGES, MENU_DISABLED);
    }

    UpdateChecklistMenu();
    if (IsChecklistVisible())
        ImportTable.api.link->menu_attribute_set(MENU_CHECKLIST_FIRST +
            ImportTable.global.state->checklist_type, MENU_CHECKED);
    else
        ImportTable.api.link->menu_attribute_set(MENU_CHECKLIST_NONE, MENU_CHECKED);

    ImportTable.api.link->menu_attribute_set(MENU_RATE_MINIMUM, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_HALF, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_NORMAL, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_2X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_4X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_8X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_16X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_32X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_64X, MENU_ENABLED);
    ImportTable.api.link->menu_attribute_set(MENU_RATE_MAXIMUM, MENU_ENABLED);
    switch (ImportTable.global.state->sim_speed) {
    case 0x40:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_MINIMUM, MENU_CHECKED);
        break;
    case 0x80:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_HALF, MENU_CHECKED);
        break;
    case 0x100:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_NORMAL, MENU_CHECKED);
        break;
    case 0x200:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_2X, MENU_CHECKED);
        break;
    case 0x400:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_4X, MENU_CHECKED);
        break;
    case 0x800:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_8X, MENU_CHECKED);
        break;
    case 0x1000:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_16X, MENU_CHECKED);
        break;
    case 0x2000:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_32X, MENU_CHECKED);
        break;
    case 0x4000:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_64X, MENU_CHECKED);
        break;
    case 0x8000:
        ImportTable.api.link->menu_attribute_set(MENU_RATE_MAXIMUM, MENU_CHECKED);
        break;
    }

    ImportTable.windows.link->listWindows(&windows, &count, WINDOW_TYPE_PANEL);
    for (i = 0; i < count; ++i)
        ImportTable.api.link->menu_attribute_set(windows[i]->window_id, windows[i]->window_flags >> 31);
    ImportTable.api.link->memory_free((void**)&windows);

    ImportTable.api.link->menu_attribute_set(MENU_PANEL_ALL_ON, ImportTable.panels.link->isAnyVisible() != 0);
    ImportTable.windows.link->listWindows(&windows, &count, WINDOW_TYPE_VIEW);
    for (i = 0; i < count; ++i)
        ImportTable.api.link->menu_attribute_set(windows[i]->window_id, MENU_ENABLED);
    ImportTable.api.link->memory_free((void**)&windows);

    active = ImportTable.global.state->pactive_awind;
    if (active)
        ImportTable.api.link->menu_attribute_set(active->window_id, MENU_CHECKED);
}
