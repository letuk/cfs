#ifndef COMBATFS_KEYBOARD_STATE_H
#define COMBATFS_KEYBOARD_STATE_H
#include "memory/record_array.h"
#include <fs6/app_window.h>
#include <fs6/keyboard_key.h>

#include <fs6/input.h>

#ifdef __cplusplus
extern "C" {
#endif

// 16-byte g_keyboardContexts records; field roles verified by the providers.
typedef struct KeyboardContext KeyboardContext;
struct KeyboardContext
{
    BOOL enabled;
    ULONG id;
    KEYBOARDKEY* keys;
    ULONG count;
};
typedef char VerifyKeyboardContext[sizeof(KeyboardContext) == 16 ? 1 : -1];

// Stack record passed to the reverse context traversal.
typedef struct KeyboardInput KeyboardInput;
struct KeyboardInput
{
    ULONG key;
    ULONG scanCode;
    ULONG modifiers;
    ULONG extended;
};

typedef struct NumpadCombination NumpadCombination;
struct NumpadCombination
{
    ULONG first;
    ULONG second;
    ULONG event;
};


extern HHOOK g_keyboardHook;
extern char* g_controlKeyPrefix;
extern char* g_shiftKeyPrefix;
extern char* g_altKeyPrefix;
extern char* g_numLockKeyName;
extern char* g_numEnterKeyName;
extern char* g_numDivideKeyName;
extern char* g_pauseKeyName;
extern char* g_contextMenuKeyName;
extern char* g_rightWindowsKeyName;
extern char* g_leftWindowsKeyName;
extern char* g_keyboardOptionText;
extern RecordArray g_keyboardContexts;
extern NumpadCombination g_numpadCombinations[16];
extern ULONG g_nextKeyboardId;
extern BOOL g_keyboardOptionLoaded;
extern BOOL g_keypadKeepsModifiers;
void ReleaseKeyboardState();

// FS6API keyboard providers.
ULONG CreateKeyboard(ULONG* keyboard);
ULONG DestroyKeyboard(ULONG* keyboard);
ULONG EnumerateKeyboard(ULONG* keyboard, ULONG index);
ULONG LoadKeyboard(ULONG* keyboard, ULONG resourceId);
ULONG EnableKeyboard(ULONG keyboard);
ULONG DisableKeyboard(ULONG keyboard);
ULONG EmptyKeyboard(ULONG keyboard);
ULONG RegisterKeyboardKeys(ULONG keyboard, KEYBOARDKEY* keys, ULONG count);
ULONG UnregisterKeyboardKeys(ULONG keyboard, KEYBOARDKEY* keys, ULONG count);
ULONG QueryKeyboardKeys(ULONG keyboard, KEYBOARDKEY* key, ULONG index, KEYBOARDQ query,
                        KEYBOARDKEY* result, ULONG* count);
void KeyboardCodeToString(ULONG code, char* text, ULONG capacity);
void KeyboardStringToCode(char* text, ULONG* code);
void TranslateNumpadKeys(ULONG* key, ULONG* scanCode, ULONG* modifiers, ULONG* extended);
ULONG DumpScreen(AWIND* window);

// Window-message keyboard dispatch.
BOOL ProcessKeyboardMessage(UINT message, WPARAM key, LPARAM flags);
void* DispatchKeyboardInput(void* record, void* context);
void* LoadModuleAccelerators(void* record, void* context);
KeyboardContext* CreateKeyboardContext();
void ConvertAccelerator(ACCEL* accelerator, KEYBOARDKEY* key);
BOOL HandleNumpadCombination(ULONG* key, ULONG* scanCode, ULONG* modifiers, ULONG* extended);
LRESULT CALLBACK ApplicationKeyboardHook(int code, WPARAM key, LPARAM flags);

#ifdef __cplusplus
}
#endif

#endif
