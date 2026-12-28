#include "application.h"
#include <mmsystem.h>
#include "application_timer.h"
#include "application_loop.h"
#include "application_services.h"
#include "application_busy.h"
#include "ui/dialog_registry.h"
#include "events.h"
#include "sound/sound.h"
#include "input/mouse_yoke.h"
#include "graphics/display.h"
#include "ui/window_mode.h"
#include "graphics/graphics_clipping.h"
#include "graphics/graphics_overlay.h"

// Reconstruction-only storage after the pooled empty string and before
// g_mainWindow. No variable has been identified at 0x0041c8c8.
BYTE reserved41c8c8[4] = {0};

// Original: COMBATFS.EXE 0x0040e2d0 (shared with AddDialogPage)
BOOL TranslateApplicationAccelerator(HWND, MSG*)
{
    // The verified retail entry returns zero without inspecting its arguments.
    return FALSE;
}

// Original: COMBATFS.EXE 0x00402330
// FUNCTION: COMBATFS 0x00402330
int RunApplicationLoop()
{
    // The loop uses the message member CWinApp inherits from CWinThread.
    for (;;) {
        while (PeekMessageA(&g_app.m_msgCur, NULL, 0, 0, PM_REMOVE)) {
            if (g_app.m_msgCur.message == WM_QUIT) {
                StopMouseYoke();
                ClipCursor(NULL);
                return 0;
            }
            if (!ProcessModelessDialogMessage(&g_app.m_msgCur) &&
                !TranslateApplicationAccelerator(g_mainWindow, &g_app.m_msgCur)) {
                TranslateMessage(&g_app.m_msgCur);
                DispatchMessageA(&g_app.m_msgCur);
            }
        }
        PollSoundCompletions();
        ULONG now = timeGetTime();
        g_applicationElapsedTime = now - g_applicationPreviousFrameTime;
        if (g_applicationResetFrameTime) {
            g_applicationResetFrameTime = FALSE;
            g_applicationElapsedTime = 0;
        }
        if (g_applicationElapsedTime && !IsApplicationVisible() && g_applicationElapsedTime < 32) {
            Sleep(20);
        } else if (g_applicationFrameHandler) {
            if (g_fullscreenMode == 2) EnterFullscreenMode();
            if (g_flipChainActive) PrepareGraphicsFrame();
            g_applicationFrameHandler();
            if (g_flipChainActive) PresentGraphicsFrame();
            g_applicationPreviousFrameTime = now;
        }
        if (!g_cursorIdleDelay && g_cursorAutoHideEnabled) {
            g_cursorIdleDelay = -1;
            SetCursor(NULL);
        }
    }
}
