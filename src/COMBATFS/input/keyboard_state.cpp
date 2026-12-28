#include "keyboard_state.h"
#include "memory/memory.h"
#include "graphics/display.h"
#include "application/events.h"
#include "application/application_state.h"
#include "resources/resources.h"
#include "resources/strings.h"
#include <string.h>

// GLOBAL: COMBATFS 0x0041e38c
char* g_keyboardOptionText = NULL;
// GLOBAL: COMBATFS 0x0041c3e0
RecordArray g_keyboardContexts = {0, 0, 32, 16, 0, FALSE, NULL};

// Original: COMBATFS.EXE 0x004017e0
// FUNCTION: COMBATFS 0x004017e0
LRESULT CALLBACK ApplicationKeyboardHook(int code, WPARAM key, LPARAM flags)
{
    if (code == HC_ACTION) {
        UINT state = (DWORD)flags >> 16;
        BOOL alt = state & KF_ALTDOWN;
        BOOL released = state & KF_UP;
        BOOL repeated = state & KF_REPEAT;
        if (key == VK_RETURN && alt && !released && !repeated)
            PostMessageA(g_mainWindow, WM_COMMAND, 0x1501, 0);
        if (g_directDraw && g_fullscreenMode && GetFocus() != g_mainWindow) {
            if (key == VK_TAB && alt && released)
                PostMessageA(g_mainWindow, WM_SYSKEYUP, VK_TAB, flags);
            if (key == VK_ESCAPE && alt && released)
                PostMessageA(g_mainWindow, WM_SYSKEYUP, VK_ESCAPE, flags);
            if (key == VK_ESCAPE && !alt && released && (GetKeyState(VK_CONTROL) & 0x8000))
                PostMessageA(g_mainWindow, WM_SYSKEYUP, VK_ESCAPE, flags);
        }
    }
    return CallNextHookEx(g_keyboardHook, code, key, flags);
}

// Original: COMBATFS.EXE 0x0040e2e0
// FUNCTION: COMBATFS 0x0040e2e0
void ReleaseKeyboardState()
{
    ReleaseRecordArray(&g_keyboardContexts);
    FreeMemory((void**)&g_keyboardOptionText);
}

// Pairs of numeric-keypad keys that raise a view event when the second key is
// pressed while the first is held, in either order.
// GLOBAL: COMBATFS 0x0041c400
NumpadCombination g_numpadCombinations[16] = {
    {VK_NUMPAD8, VK_NUMPAD5, 0x10259},
    {VK_NUMPAD8, VK_NUMPAD4, 0x10091},
    {VK_NUMPAD8, VK_NUMPAD6, 0x1008b},
    {VK_NUMPAD6, VK_NUMPAD5, 0x1025b},
    {VK_NUMPAD6, VK_NUMPAD8, 0x1008b},
    {VK_NUMPAD6, VK_NUMPAD2, 0x1008d},
    {VK_NUMPAD2, VK_NUMPAD5, 0x1025d},
    {VK_NUMPAD2, VK_NUMPAD6, 0x1008d},
    {VK_NUMPAD2, VK_NUMPAD4, 0x1008f},
    {VK_NUMPAD4, VK_NUMPAD5, 0x1025f},
    {VK_NUMPAD4, VK_NUMPAD8, 0x10091},
    {VK_NUMPAD4, VK_NUMPAD2, 0x1008f},
    {VK_NUMPAD1, VK_NUMPAD5, 0x1025e},
    {VK_NUMPAD3, VK_NUMPAD5, 0x1025c},
    {VK_NUMPAD7, VK_NUMPAD5, 0x10260},
    {VK_NUMPAD9, VK_NUMPAD5, 0x1025a},
};

// GLOBAL: COMBATFS 0x0041c4c0
ULONG g_nextKeyboardId = 1;

// GLOBAL: COMBATFS 0x0041e390
BOOL g_keyboardOptionLoaded = FALSE;

// GLOBAL: COMBATFS 0x0041e394
BOOL g_keypadKeepsModifiers = FALSE;

// Original: COMBATFS.EXE 0x0040d7c0
// FUNCTION: COMBATFS 0x0040d7c0
ULONG CreateKeyboard(ULONG* keyboard)
{
    *keyboard = CreateKeyboardContext()->id;
    return 0;
}

// Original: COMBATFS.EXE 0x0040d7e0
// FUNCTION: COMBATFS 0x0040d7e0
ULONG DestroyKeyboard(ULONG* keyboard)
{
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), keyboard, sizeof(*keyboard), FALSE);
    if (!context)
        return -1;
    context->id = 0;
    context->enabled = FALSE;
    if (context->keys)
        FreeMemory((void**)&context->keys);
    context->count = 0;
    *keyboard = 0;
    RemoveRecord(&g_keyboardContexts, context);
    return 0;
}

// Original: COMBATFS.EXE 0x0040d850
// FUNCTION: COMBATFS 0x0040d850
ULONG EnumerateKeyboard(ULONG* keyboard, ULONG index)
{
    KeyboardContext* context = (KeyboardContext*)GetRecord(&g_keyboardContexts, index);
    if (!context) {
        *keyboard = 0;
        return -1;
    }
    *keyboard = context->id;
    return 0;
}

// Original: COMBATFS.EXE 0x0040d880
// FUNCTION: COMBATFS 0x0040d880
ULONG LoadKeyboard(ULONG* keyboard, ULONG resourceId)
{
    BOOL loaded = FALSE;
    HACCEL table = (HACCEL)VisitResourceModules(&resourceId, LoadModuleAccelerators);
    if (table)
        loaded = TRUE;
    if (!loaded) {
        table = LoadAcceleratorsA(g_languageModule, MAKEINTRESOURCEA(resourceId));
        if (table)
            loaded = TRUE;
        if (!loaded) {
            *keyboard = loaded;
            return -1;
        }
    }
    int count = CopyAcceleratorTableA(table, NULL, 0);
    ACCEL* accelerators;
    if (AllocateMemory(1, count * sizeof(ACCEL), (void**)&accelerators, FALSE) != 0)
        return -1;
    CopyAcceleratorTableA(table, accelerators, count);
    DestroyAcceleratorTable(table);
    KeyboardContext* context = CreateKeyboardContext();
    *keyboard = context->id;
    context->count = count;
    AllocateMemory(1, count * sizeof(KEYBOARDKEY), (void**)&context->keys, TRUE);
    for (ULONG index = 0; index < context->count; ++index)
        ConvertAccelerator(&accelerators[index], &context->keys[index]);
    FreeMemory((void**)&accelerators);
    return 0;
}

// Original: COMBATFS.EXE 0x0040d990
// FUNCTION: COMBATFS 0x0040d990
ULONG EnableKeyboard(ULONG keyboard)
{
    if (!keyboard)
        return -1;
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    context->enabled = TRUE;
    return 0;
}

// Original: COMBATFS.EXE 0x0040d9d0
// FUNCTION: COMBATFS 0x0040d9d0
ULONG DisableKeyboard(ULONG keyboard)
{
    if (!keyboard)
        return -1;
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    context->enabled = FALSE;
    return 0;
}

// Original: COMBATFS.EXE 0x0040da10
// FUNCTION: COMBATFS 0x0040da10
ULONG EmptyKeyboard(ULONG keyboard)
{
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    FreeMemory((void**)&context->keys);
    context->count = 0;
    return 0;
}

// Original: COMBATFS.EXE 0x0040da50
// FUNCTION: COMBATFS 0x0040da50
ULONG RegisterKeyboardKeys(ULONG keyboard, KEYBOARDKEY* keys, ULONG count)
{
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    if (context->count)
        ReallocateMemory(1, (context->count + count) * sizeof(KEYBOARDKEY), (void**)&context->keys);
    else
        AllocateMemory(1, count * sizeof(KEYBOARDKEY), (void**)&context->keys, TRUE);
    if (!context->keys)
        return -1;
    MoveMemoryBlock(&context->keys[context->count], keys, count * sizeof(KEYBOARDKEY));
    context->count += count;
    return 0;
}

// Original: COMBATFS.EXE 0x0040daf0
// FUNCTION: COMBATFS 0x0040daf0
ULONG UnregisterKeyboardKeys(ULONG keyboard, KEYBOARDKEY* keys, ULONG count)
{
    ULONG removed = 0;
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    for (ULONG request = 0; request < count; ++request) {
        for (ULONG index = 0; index < context->count - removed; ++index) {
            KEYBOARDKEY* key = &context->keys[index];
            if (key->key_value == keys[request].key_value &&
                key->modifiers == keys[request].modifiers &&
                key->event_id == keys[request].event_id) {
                // Close the gap and clear the stale last entry of the allocation.
                MoveMemoryBlock(key, &context->keys[index + 1],
                    context->count * sizeof(KEYBOARDKEY) - (index + 1) * sizeof(KEYBOARDKEY));
                FillMemoryBlock(&context->keys[context->count - 1], 0, sizeof(KEYBOARDKEY));
                ++removed;
                --index;
            }
        }
    }
    context->count -= removed;
    if (removed) {
        if (context->count)
            ReallocateMemory(1, context->count * sizeof(KEYBOARDKEY), (void**)&context->keys);
        else
            FreeMemory((void**)&context->keys);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040dc30
// FUNCTION: COMBATFS 0x0040dc30
ULONG QueryKeyboardKeys(ULONG keyboard, KEYBOARDKEY* key, ULONG index, KEYBOARDQ query,
                        KEYBOARDKEY* result, ULONG* count)
{
    KeyboardContext* context = (KeyboardContext*)FindRecord(&g_keyboardContexts,
        offsetof(KeyboardContext, id), &keyboard, sizeof(keyboard), FALSE);
    if (!context)
        return -1;
    // Event and key queries are accepted but not implemented in retail.
    switch (query) {
    case QUERY_EVENT:
        break;
    case QUERY_INDEX:
        if (index > context->count) {
            *count = 0;
        } else {
            *count = context->count - index;
            if (result)
                MoveMemoryBlock(result, &context->keys[index], *count * sizeof(KEYBOARDKEY));
        }
        break;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040dcb0
// FUNCTION: COMBATFS 0x0040dcb0
void KeyboardCodeToString(ULONG code, char* text, ULONG capacity)
{
    ULONG modifiers = code >> 8;
    UINT key = code & 0xff;
    *text = '\0';
    if (modifiers & KEYBOARD_CONTROL)
        AppendString(text, g_controlKeyPrefix);
    if (modifiers & KEYBOARD_SHIFT)
        AppendString(text, g_shiftKeyPrefix);
    if (modifiers & KEYBOARD_ALT)
        AppendString(text, g_altKeyPrefix);
    int length = StringLength(text);
    switch (key) {
    case 0:
        break;
    case VK_CANCEL:
    case VK_PAUSE:
        CopyStringBounded(text + length, g_pauseKeyName, capacity - length - 1);
        return;
    case VK_LWIN:
        CopyStringBounded(text + length, g_leftWindowsKeyName, capacity - length - 1);
        return;
    case VK_RWIN:
        CopyStringBounded(text + length, g_rightWindowsKeyName, capacity - length - 1);
        return;
    case VK_APPS:
        CopyStringBounded(text + length, g_contextMenuKeyName, capacity - length - 1);
        return;
    case VK_DIVIDE:
        CopyStringBounded(text + length, g_numDivideKeyName, capacity - length - 1);
        return;
    case KEYBOARD_NUMPAD_ENTER:
        CopyStringBounded(text + length, g_numEnterKeyName, capacity - length - 1);
        return;
    case VK_NUMLOCK:
        CopyStringBounded(text + length, g_numLockKeyName, capacity - length - 1);
        return;
    default:
        {
            // Bit 25 of the lParam ignores the left/right distinction.
            LONG scanCode = MapVirtualKeyA(key, 0);
            GetKeyNameTextA((scanCode | 0x200) << 16, text + length, capacity - length - 1);
        }
        break;
    }
}

// Original: COMBATFS.EXE 0x0040dee0
// FUNCTION: COMBATFS 0x0040dee0
void KeyboardStringToCode(char* string, ULONG* code)
{
    ULONG modifiers = 0;
    UINT key;
    char name[128];
    char* text = string;
    if (!CompareMemoryBlocks(string, g_controlKeyPrefix, StringLength(g_controlKeyPrefix))) {
        modifiers = KEYBOARD_CONTROL;
        text = string + StringLength(g_controlKeyPrefix);
    }
    if (!CompareMemoryBlocks(text, g_shiftKeyPrefix, StringLength(g_shiftKeyPrefix))) {
        modifiers |= KEYBOARD_SHIFT;
        text += StringLength(g_shiftKeyPrefix);
    }
    if (!CompareMemoryBlocks(text, g_altKeyPrefix, StringLength(g_altKeyPrefix))) {
        modifiers |= KEYBOARD_ALT;
        text += StringLength(g_altKeyPrefix);
    }
    if (!CompareMemoryBlocks(text, g_pauseKeyName, StringLength(g_pauseKeyName)))
        key = VK_PAUSE;
    else if (!CompareMemoryBlocks(text, g_leftWindowsKeyName, StringLength(g_leftWindowsKeyName)))
        key = VK_LWIN;
    else if (!CompareMemoryBlocks(text, g_rightWindowsKeyName, StringLength(g_rightWindowsKeyName)))
        key = VK_RWIN;
    else if (!CompareMemoryBlocks(text, g_contextMenuKeyName, StringLength(g_contextMenuKeyName)))
        key = VK_APPS;
    else if (!CompareMemoryBlocks(text, g_numDivideKeyName, StringLength(g_numDivideKeyName)))
        key = VK_DIVIDE;
    else if (!CompareMemoryBlocks(text, g_numEnterKeyName, StringLength(g_numEnterKeyName)))
        key = KEYBOARD_NUMPAD_ENTER;
    else if (!CompareMemoryBlocks(text, g_numLockKeyName, StringLength(g_numLockKeyName)))
        key = VK_NUMLOCK;
    else {
        // An unrecognized name leaves key at 0x100, which carries into the
        // modifier byte of the result, as in retail.
        for (key = 0; key < 256; ++key) {
            UINT scanCode = MapVirtualKeyA(key, 0) | 0x200;
            GetKeyNameTextA(scanCode << 16, name, sizeof(name) - 1);
            if (!strcmpi(text, name))
                break;
        }
    }
    *code = modifiers * 0x100 + key;
}

// Original: COMBATFS.EXE 0x0040e110
// FUNCTION: COMBATFS 0x0040e110
void TranslateNumpadKeys(ULONG* key, ULONG* scanCode, ULONG* modifiers, ULONG* extended)
{
    ULONG original = *modifiers;
    if (!g_keyboardOptionLoaded) {
        LoadResourceStringAllocated(0xc001, &g_keyboardOptionText);
        if (g_keyboardOptionText)
            g_keypadKeepsModifiers = *g_keyboardOptionText == '1';
        g_keyboardOptionLoaded = TRUE;
    }
    // Keypad digits with NumLock on are mapped to their navigation keys.
    switch (*key) {
    case VK_NUMPAD0:
        *key = VK_INSERT;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD1:
        *key = VK_END;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD2:
        *key = VK_DOWN;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD3:
        *key = VK_NEXT;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD4:
        *key = VK_LEFT;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD5:
        *key = VK_CLEAR;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD6:
        *key = VK_RIGHT;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD7:
        *key = VK_HOME;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD8:
        *key = VK_UP;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_NUMPAD9:
        *key = VK_PRIOR;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_DECIMAL:
        *key = VK_DELETE;
        *modifiers |= KEYBOARD_SHIFT;
        break;
    case VK_RETURN:
        if (*extended)
            *key = KEYBOARD_NUMPAD_ENTER;
        break;
    }
    if (g_keypadKeepsModifiers)
        *modifiers = original;
}

// Original: COMBATFS.EXE 0x0040e300
// FUNCTION: COMBATFS 0x0040e300
BOOL ProcessKeyboardMessage(UINT message, WPARAM key, LPARAM flags)
{
    ULONG virtualKey = key;
    ULONG scanCode = (flags >> 16) & 0xff;
    // Other messages leave the modifier state uninitialized, as in retail.
    ULONG modifiers;
    if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)
        modifiers = 0;
    if (message == WM_KEYUP || message == WM_SYSKEYUP)
        modifiers = KEYBOARD_RELEASED;
    if (GetKeyState(VK_CONTROL) & 0x8000)
        modifiers |= KEYBOARD_CONTROL;
    if (GetKeyState(VK_SHIFT) & 0x8000)
        modifiers |= KEYBOARD_SHIFT;
    if (GetKeyState(VK_MENU) & 0x8000)
        modifiers |= KEYBOARD_ALT;
    ULONG extended = ((LONG)flags >> 24) & 1;
    if (HandleNumpadCombination(&virtualKey, &scanCode, &modifiers, &extended))
        return TRUE;
    TranslateNumpadKeys(&virtualKey, &scanCode, &modifiers, &extended);
    KeyboardInput input;
    input.key = virtualKey;
    input.scanCode = scanCode;
    input.modifiers = modifiers;
    input.extended = extended;
    return VisitRecordsReverse(&g_keyboardContexts, &input, DispatchKeyboardInput) != NULL;
}

// Original: COMBATFS.EXE 0x0040e420
// FUNCTION: COMBATFS 0x0040e420
void* DispatchKeyboardInput(void* record, void* context)
{
    KeyboardContext* keyboard = (KeyboardContext*)record;
    KeyboardInput* input = (KeyboardInput*)context;
    ULONG event;
    if (keyboard->enabled) {
        for (ULONG index = 0; index < keyboard->count; ++index) {
            KEYBOARDKEY* key = &keyboard->keys[index];
            if (((key->modifiers & KEYBOARD_SCAN_CODE) && key->key_value == input->scanCode) ||
                key->key_value == input->key) {
                if (input->modifiers & KEYBOARD_RELEASED) {
                    if ((key->modifiers & KEYBOARD_MODIFIER_MASK) ==
                        (input->modifiers & ~KEYBOARD_RELEASED)) {
                        if (key->modifiers & KEYBOARD_RELEASED) {
                            event = 0x10263;
                        } else {
                            // Releasing one of three held-axis keys stops its motion.
                            switch (key->event_id) {
                            case 0x1026c:
                                event = 0x102e0;
                                break;
                            case 0x1026d:
                                event = 0x102de;
                                break;
                            case 0x1026e:
                                event = 0x102df;
                                break;
                            default:
                                event = 0;
                                break;
                            }
                        }
                        if (!event)
                            continue;
                        DispatchApplicationEvent(event, 0);
                        return keyboard;
                    }
                } else if ((key->modifiers & KEYBOARD_MODIFIER_MASK) == input->modifiers) {
                    DispatchApplicationEvent(keyboard->keys[index].event_id, 0);
                    return keyboard;
                }
            }
        }
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x0040e530
// FUNCTION: COMBATFS 0x0040e530
void* LoadModuleAccelerators(void* record, void* context)
{
    return LoadAcceleratorsA(*(HMODULE*)record, MAKEINTRESOURCEA(*(ULONG*)context));
}

// Original: COMBATFS.EXE 0x0040e550
// FUNCTION: COMBATFS 0x0040e550
KeyboardContext* CreateKeyboardContext()
{
    KeyboardContext* context = (KeyboardContext*)AppendRecord(&g_keyboardContexts);
    context->enabled = FALSE;
    context->id = g_nextKeyboardId;
    context->keys = NULL;
    context->count = 0;
    if (++g_nextKeyboardId == 0)
        g_nextKeyboardId = 1;
    return context;
}

// Original: COMBATFS.EXE 0x0040e590
// FUNCTION: COMBATFS 0x0040e590
void ConvertAccelerator(ACCEL* accelerator, KEYBOARDKEY* key)
{
    key->key_value = accelerator->key;
    key->event_id = accelerator->cmd + 0x10000;
    key->modifiers = 0;
    if (accelerator->fVirt & FSHIFT)
        key->modifiers = KEYBOARD_SHIFT;
    if (accelerator->fVirt & FCONTROL)
        key->modifiers |= KEYBOARD_CONTROL;
    if (accelerator->fVirt & FALT)
        key->modifiers |= KEYBOARD_ALT;
    if (accelerator->fVirt & FVIRTKEY)
        key->modifiers |= KEYBOARD_VIRTUAL_KEY;
    if (!(accelerator->fVirt & FNOINVERT))
        key->modifiers |= KEYBOARD_RELEASED;
}

// Original: COMBATFS.EXE 0x0040e5f0
// FUNCTION: COMBATFS 0x0040e5f0
BOOL HandleNumpadCombination(ULONG* key, ULONG* scanCode, ULONG* modifiers, ULONG* extended)
{
    BOOL matched = FALSE;
    ULONG partner;
    for (ULONG index = 0; index < 16; ++index) {
        NumpadCombination* combination = &g_numpadCombinations[index];
        if (combination->first == *key) {
            partner = combination->second;
            matched = TRUE;
        } else if (combination->second == *key) {
            partner = combination->first;
            matched = TRUE;
        }
        if (matched == TRUE) {
            if (GetAsyncKeyState(partner) & 0x8000) {
                if (*modifiers & KEYBOARD_RELEASED) {
                    // Releasing a combination reports the held partner's release.
                    *key = partner;
                    *modifiers &= ~KEYBOARD_RELEASED;
                    matched = FALSE;
                } else {
                    DispatchApplicationEvent(g_numpadCombinations[index].event, 0);
                }
                return matched;
            }
            matched = FALSE;
        }
    }
    return matched;
}

// Original: COMBATFS.EXE 0x0040e6a0
// FUNCTION: COMBATFS 0x0040e6a0
ULONG DumpScreen(AWIND* window)
{
    // The FS6API dump_screen provider is an empty stub in this executable.
    return 0;
}
