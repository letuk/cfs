#ifndef FS6_INPUT_H
#define FS6_INPUT_H

#include <windows.h>
#include <stddef.h>
#include "keyboard_key.h"
#include "joystick_data.h"
#include "joystick_type.h"

#ifdef __cplusplus
extern "C" {
#endif

// KEYBOARDKEY modifier bits and pseudo-keys used by the keyboard providers.
// The values are verified by accelerator conversion and dispatch; the names
// are inferred.
enum
{
    KEYBOARD_SHIFT = 0x01,
    KEYBOARD_CONTROL = 0x02,
    KEYBOARD_ALT = 0x04,
    KEYBOARD_MODIFIER_MASK = 0x07,
    KEYBOARD_VIRTUAL_KEY = 0x08,
    KEYBOARD_SCAN_CODE = 0x10,
    KEYBOARD_RELEASED = 0x20,
    // The keypad Enter key is reported as VK_F24.
    KEYBOARD_NUMPAD_ENTER = VK_F24
};

// FS6API KEYBOARDQ (FrontUI.pdb).
typedef enum KEYBOARDQ
{
    QUERY_EVENT = 0,
    QUERY_KEY = 1,
    QUERY_INDEX = 2
} KEYBOARDQ;

#ifdef __cplusplus
}
#endif

#endif
