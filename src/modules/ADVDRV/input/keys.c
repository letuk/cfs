#include "input/keys.h"
#include "adventure/adventure.h"
#include "adventure/program.h"
#include "module/imports.h"

// Commands of the application. The keys of the adventure have their own range.
#define COMMAND_FIRST_KEY 0x1e000
#define COMMAND_LAST_KEY 0x1efff
#define COMMAND_10001 0x10001
#define COMMAND_FIRST_AXIS_KEY 0x1026c // Three commands of keys that move an axis while they are held.

// GLOBAL: ADVDRV 0x2061ba24
unsigned long g_keyboard = 0;

// Original: ADVDRV.DLL 0x206156a0
// FUNCTION: ADVDRV 0x206156a0
void InitializeKeys(void)
{
    ImportTable.api.link->memory_set(g_enabledKeys, 0, sizeof(g_enabledKeys));
}

// Original: ADVDRV.DLL 0x206156c0
// FUNCTION: ADVDRV 0x206156c0
void ReleaseKeys(void)
{
    unsigned key;

    for (key = 0; key <= MAX_KEY; ++key) {
        if (g_enabledKeys[key])
            DisableKey(key);
    }
    ImportTable.api.link->keyboard_destroy(&g_keyboard);
}

// Original: ADVDRV.DLL 0x206156f0
// FUNCTION: ADVDRV 0x206156f0
void EnableKey(unsigned key)
{
    KEYBOARDKEY registration;

    if (key <= MAX_KEY) {
        if (!g_keyboard) {
            if (!ImportTable.api.link->keyboard_create(&g_keyboard))
                ImportTable.api.link->keyboard_enable(g_keyboard);
        }
        if (!g_enabledKeys[key]) {
            registration.key_value = key & 0xff;
            registration.modifiers = (key >> 8) | KEYBOARD_VIRTUAL_KEY;
            registration.event_id = COMMAND_FIRST_KEY + key;
            ImportTable.api.link->keyboard_key_register(g_keyboard, &registration, 1);
        }
        g_enabledKeys[key] = TRUE;
    }
}

// Original: ADVDRV.DLL 0x20615790
// FUNCTION: ADVDRV 0x20615790
void DisableKey(unsigned key)
{
    KEYBOARDKEY registration;

    if (key <= MAX_KEY) {
        if (g_enabledKeys[key]) {
            registration.key_value = key & 0xff;
            registration.modifiers = (key >> 8) | KEYBOARD_VIRTUAL_KEY;
            registration.event_id = COMMAND_FIRST_KEY + key;
            ImportTable.api.link->keyboard_key_unregister(g_keyboard, &registration, 1);
        }
        g_enabledKeys[key] = FALSE;
    }
}

// Handler of CHAIN_COMMAND, whose data is the address of a flag.
// Original: ADVDRV.DLL 0x20615800
// FUNCTION: ADVDRV 0x20615800
void HandleCommand(unsigned command, int* handled)
{
    unsigned key;
    int i;

    if (command >= COMMAND_FIRST_KEY && command <= COMMAND_LAST_KEY) {
        *handled = TRUE;
        key = command - COMMAND_FIRST_KEY;
        if (!g_inHandler) {
            if (g_pendingHandler != NO_TARGET)
                return;
            for (i = 0; i < KEY_HANDLER_COUNT; ++i) {
                if (g_keyHandlers[i].key == key) {
                    g_pendingHandler = g_keyHandlers[i].target;
                    break;
                }
            }
        }
        if (g_pendingHandler == NO_TARGET)
            g_pressedKey = key;
    } else if (command == COMMAND_10001) {
        StopAdventure();
        *handled = FALSE;
    } else if (command == COMMAND_FIRST_AXIS_KEY + 1 || command == COMMAND_FIRST_AXIS_KEY + 2 ||
        command == COMMAND_FIRST_AXIS_KEY) {
        g_axisKeyPressed = TRUE;
    } else {
        *handled = FALSE;
    }
}
