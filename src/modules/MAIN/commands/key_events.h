#ifndef MAIN_KEY_EVENTS_H
#define MAIN_KEY_EVENTS_H

// Control events the menu commands send through FS6API::application_event.
// The names are original: CONTROLS.DLL stores them next to the numbers in its
// key assignment table.
typedef enum KeyEvent {
    KEY_SOUND_TOGGLE = 0x10010,
    KEY_SLEW_TOGGLE = 0x10015,
    KEY_PAUSE_TOGGLE = 0x10019,
    KEY_PANEL_TOGGLE = 0x100d4,
    KEY_PAUSE_ON = 0x10102,
    KEY_CLOSE_VIEW = 0x10120,
    KEY_NEW_VIEW = 0x10121, // data is a VIEW_MODE
    KEY_NEW_MAP = 0x10122,
    KEY_SKIP_ACTION = 0x10262,
    KEY_TOGGLE_RADAR = 0x1027a,
    KEY_INVOKE_HELP = 0x10293,
    KEY_TOGGLE_AIRCRAFT_LABELS = 0x10297,
    KEY_TOGGLE_DAMAGE_TEXT = 0x10298,
    KEY_TOGGLE_ENEMY_INDICATOR = 0x10299,
    KEY_TOGGLE_RADIO = 0x1029c
} KeyEvent;

#endif
