#include "ui/window_classes.h"
#include "application.h"
#include "application_shutdown.h"
#include "application_state.h"
#include "events.h"
#include "input/keyboard_state.h"
#include "ui/app_window_internal.h"
#include "ui/dialog_registry.h"
#include "resources/resources.h"
#include "graphics/graphics_release.h"
#include "sound/sound.h"
#include "graphics/palette_state.h"
#include "memory/memory.h"

// The application owns the thread hook between platform startup and shutdown.
// GLOBAL: COMBATFS 0x0041c86c
HHOOK g_keyboardHook;

// Original: COMBATFS.EXE 0x004018f0
// FUNCTION: COMBATFS 0x004018f0
void ReleaseApplicationWindowResources()
{
    UnhookWindowsHookEx(g_keyboardHook);
    FreeMemory((void**)&g_controlKeyPrefix);
    FreeMemory((void**)&g_shiftKeyPrefix);
    FreeMemory((void**)&g_altKeyPrefix);
    FreeMemory((void**)&g_numLockKeyName);
    FreeMemory((void**)&g_numEnterKeyName);
    FreeMemory((void**)&g_numDivideKeyName);
    FreeMemory((void**)&g_pauseKeyName);
    FreeMemory((void**)&g_contextMenuKeyName);
    FreeMemory((void**)&g_rightWindowsKeyName);
    FreeMemory((void**)&g_leftWindowsKeyName);
    UnregisterClassA(g_mainWindowClass, g_instance);
    UnregisterClassA(g_childWindowClass, g_instance);
    UnregisterClassA(g_dialog3DWindowClass, g_instance);
    if (g_languageModule) {
        FreeLibrary(g_languageModule);
        g_languageModule = NULL;
    }
}

// Original: COMBATFS.EXE 0x004022d0
// FUNCTION: COMBATFS 0x004022d0
int ShutdownApplicationRuntime()
{
    if (g_mainWindow) {
        g_app.m_pMainWnd->Detach();
        g_app.m_pMainWnd->DestroyWindow();
        g_mainWindow = NULL;
        UnloadAllModules();
        ReleaseDialogRegistry();
        ReleaseKeyboardState();
        ReleaseResourceRegistry();
        ReleasePendingRecordRemovals();
        ReleaseWindowLayoutRecords();
        ReleaseGraphicsInterfaces();
        ReleaseSound();
        SetPaletteDimmed(FALSE);
    }
    ReleaseApplicationWindowResources();
    return 0;
}
