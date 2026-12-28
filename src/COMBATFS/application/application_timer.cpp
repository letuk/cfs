#include "application_timer.h"
#include "application_busy.h"
#include "events.h"
#include "ui/window_mode.h"
#include "sound/sound_internal.h"

// Reconstruction-only storage between the CWnd and the language flag.
// The role of the zero-filled range [0x0041c8b0, 0x0041c8b4) is unknown.
BYTE reserved41c8b0[4] = {0};

// GLOBAL: COMBATFS 0x0041b020
ULONG g_inputRepeatCountdown = 1;

// Original: COMBATFS.EXE 0x00401150
// FUNCTION: COMBATFS 0x00401150
void RegisterTimer(void*, ULONG)
{
    // The retail FS6API timer_register entry is an empty two-argument function.
}

// Original: COMBATFS.EXE 0x004019e0
// FUNCTION: COMBATFS 0x004019e0
void CALLBACK ApplicationTimerCallback(UINT, UINT, DWORD, DWORD, DWORD)
{
    ++g_applicationTimerTicks;
    if (g_applicationTimerHandler && !g_idleSuspended && !g_applicationMode) {
        if (g_applicationTimerTicks % 10) g_applicationTimerHandler();
        if (g_repeatedInputMessage.window) {
            if (g_inputRepeatDelay) {
                --g_inputRepeatDelay;
                g_inputRepeatCountdown = g_inputRepeatInterval;
            } else if (!g_inputRepeatCountdown--) {
                PostMessageA(g_repeatedInputMessage.window, g_repeatedInputMessage.message,
                    g_repeatedInputMessage.wParam, g_repeatedInputMessage.lParam);
                g_inputRepeatCountdown = g_inputRepeatInterval;
            }
        }
    }
    if (!g_applicationBusy && g_cursorIdleDelay && g_cursorIdleDelay != -1)
        --g_cursorIdleDelay;
    UpdateSoundStreams();
}
