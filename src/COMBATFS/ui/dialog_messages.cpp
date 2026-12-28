#include "dialog_registry.h"
#include "application/application_loop.h"
#include "application/application_services.h"
#include "application/application_state.h"
#include "graphics/display.h"
#include "application/events.h"
#include "graphics/palette_state.h"
#include "window_mode.h"

// GLOBAL: COMBATFS 0x0041c9e8
int g_dialogDepth = 0;

// Runs a registered dialog. Modeless dialogs are added to g_activeDialogs and
// return after the pending messages; modal ones run a nested message loop
// until the dialog stores a nonzero GWL_USERDATA result or is destroyed.
// Original: COMBATFS.EXE 0x0040ac20
// FUNCTION: COMBATFS 0x0040ac20
ULONG ShowDialog(int dialogId, void* parameter)
{
    HWND* windows = NULL;
    BOOL suspended = FALSE;
    MSG message;

    RegisteredDialog* definition = (RegisteredDialog*)FindRecord(&g_dialogDefinitions, 0,
        &dialogId, sizeof(dialogId), FALSE);
    if (!definition) return (ULONG)-1;
    if (IsWindowEnabled(g_mainWindow)) {
        suspended = TRUE;
        if (!g_applicationMode) {
            g_applicationMode = 3;
            RefreshApplicationDisplay();
            g_applicationMode = 0;
        }
        if (!(definition->flags & DIALOG_KEEP_PALETTE))
            SetPaletteDimmed(TRUE);
    }

    FS6LINK* module = AcquireModuleById(definition->moduleId);
    HWND window = (HWND)module->DialogTable[definition->index].DialogInit(g_mainWindow, parameter);
    if (definition->flags & DIALOG_PAGES) {
        windows = (HWND*)window;
        window = windows[0];
    }
    if (!windows && !window) {
        if (suspended && !(definition->flags & DIALOG_KEEP_PALETTE))
            SetPaletteDimmed(FALSE);
        return (ULONG)-1;
    }
    if (definition->flags & DIALOG_PAGES) {
        BOOL visible = FALSE;
        for (int page = 0; windows[page]; ++page)
            visible |= IsWindowVisible(windows[page]);
        if (!visible) {
            ShowWindow(window, SW_SHOW);
            UpdateWindow(window);
        }
    }

    if (definition->flags & DIALOG_MODELESS) {
        ActiveDialog* active = (ActiveDialog*)AppendRecord(&g_activeDialogs);
        active->definition = definition;
        active->window = window;
        SendMessageA(window, WM_USER + 105, definition->flags, 0);
        while (PeekMessageA(&message, window, 0, 0, PM_REMOVE)) {
            if (!ProcessModelessDialogMessage(&message)) {
                TranslateMessage(&message);
                DispatchMessageA(&message);
            }
        }
        return 0;
    }

    g_dialogStack[g_dialogDepth].definition = definition;
    if (definition->flags & DIALOG_PAGES)
        g_dialogStack[g_dialogDepth].window = (HWND)windows;
    else
        g_dialogStack[g_dialogDepth].window = window;
    if (g_dialogDepth > 0) {
        if (g_dialogStack[g_dialogDepth - 1].definition->flags & DIALOG_PAGES) {
            // Retail defect preserved: the owner's page list replaces this
            // dialog's own list, which the page loop below then services.
            windows = (HWND*)g_dialogStack[g_dialogDepth - 1].window;
            for (int page = 0; windows[page]; ++page) {
                if (IsWindowVisible(windows[page])) {
                    SendMessageA(window, WM_USER + 105, definition->flags, (LPARAM)windows[page]);
                    break;
                }
            }
        } else {
            SendMessageA(window, WM_USER + 105, definition->flags,
                (LPARAM)g_dialogStack[g_dialogDepth - 1].window);
        }
    } else {
        SendMessageA(window, WM_USER + 105, definition->flags, (LPARAM)g_mainWindow);
    }
    ++g_dialogDepth;
    g_applicationElapsedTime = 0;
    if (suspended && !g_applicationMode) {
        g_applicationMode = 3;
        DispatchApplicationEvent(0x20004, 0);
    }

    HACCEL accelerators = LoadAcceleratorsA(g_languageModule, MAKEINTRESOURCE(105));
    if (definition->flags & DIALOG_PAGES) {
        while (IsWindow(windows[0]) && !GetWindowLongA(windows[0], GWL_USERDATA)) {
            while (IsWindow(windows[0]) && !GetWindowLongA(windows[0], GWL_USERDATA) &&
                   PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
                if (!ProcessModelessDialogMessage(&message) &&
                    !ProcessDialogWindowList(&message, windows, accelerators)) {
                    TranslateMessage(&message);
                    DispatchMessageA(&message);
                }
            }
            if (IsWindow(windows[0]) && !GetWindowLongA(windows[0], GWL_USERDATA)) {
                for (int page = 0; windows[page]; ++page)
                    SendMessageA(windows[page], WM_USER + 100, 0, 0);
                DispatchApplicationEvent(0x20006, 0);
            }
        }
        for (int page = 0; windows[page]; ++page) {
            if (IsWindow(windows[page]))
                DestroyWindow(windows[page]);
        }
    } else {
        while (IsWindow(window) && !GetWindowLongA(window, GWL_USERDATA)) {
            while (IsWindow(window) && !GetWindowLongA(window, GWL_USERDATA) &&
                   PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
                if (!TranslateAcceleratorA(window, accelerators, &message) &&
                    !ProcessModelessDialogMessage(&message) &&
                    !IsDialogMessageA(window, &message)) {
                    TranslateMessage(&message);
                    DispatchMessageA(&message);
                }
            }
            if (IsWindow(window) && !GetWindowLongA(window, GWL_USERDATA)) {
                SendMessageA(window, WM_USER + 100, 0, 0);
                DispatchApplicationEvent(0x20006, 0);
            }
        }
        if (IsWindow(window))
            DestroyWindow(window);
    }

    --g_dialogDepth;
    ReleaseModuleById(definition->moduleId);
    if (suspended) {
        if (g_applicationMode == 3) {
            DispatchApplicationEvent(0x20005, 0);
            g_applicationMode = 0;
            g_applicationResetFrameTime = TRUE;
            RestoreApplicationDisplay();
        }
        if (!(definition->flags & DIALOG_KEEP_PALETTE))
            SetPaletteDimmed(FALSE);
    }
    return 0;
}

// Serves both dialog_show_modeless and dialog_show_wizard; the registered
// definition flags select the behavior.
// Original: COMBATFS.EXE 0x0040b110
// FUNCTION: COMBATFS 0x0040b110
ULONG ShowModelessDialog(int dialogId, void* parameter)
{
    return ShowDialog(dialogId, parameter);
}

// GLOBAL: COMBATFS 0x0041c020
RecordArray g_activeDialogs = {0, 0, 32, sizeof(ActiveDialog), 0, FALSE, NULL};

typedef char VerifyActiveDialog[sizeof(ActiveDialog) == 8 ? 1 : -1];

// Original: COMBATFS.EXE 0x0040b130
// FUNCTION: COMBATFS 0x0040b130
void UpdateModelessDialogs()
{
    VisitRecords(&g_activeDialogs, NULL, UpdateActiveDialog);
}

// Original: COMBATFS.EXE 0x0040b1a0
// FUNCTION: COMBATFS 0x0040b1a0
BOOL ProcessModelessDialogMessage(MSG* message)
{
    return VisitRecords(&g_activeDialogs, message, ProcessActiveDialogMessage) != NULL;
}

// Original: COMBATFS.EXE 0x0040b1c0
// FUNCTION: COMBATFS 0x0040b1c0
void ReleaseDialogRegistry()
{
    ReleaseRecordArray(&g_activeDialogs);
    ReleaseRecordArray(&g_dialogDefinitions);
}

// Original: COMBATFS.EXE 0x0040b1e0
// FUNCTION: COMBATFS 0x0040b1e0
void* ProcessActiveDialogMessage(void* record, void* context)
{
    ActiveDialog* dialog = (ActiveDialog*)record;
    if (!IsWindow(dialog->window)) {
        ReleaseModuleById(dialog->definition->moduleId);
        if (!(dialog->definition->flags & 8))
            SetPaletteDimmed(FALSE);
        RemoveRecord(&g_activeDialogs, dialog);
    } else {
        SendMessageA(dialog->window, 0x464, 0, 0);
        if (IsDialogMessageA(dialog->window, (MSG*)context))
            return dialog;
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x0040b250
// FUNCTION: COMBATFS 0x0040b250
BOOL ProcessDialogWindowList(MSG* message, HWND* windows, HACCEL accelerators)
{
    for (int index = 0; windows[index]; ++index) {
        if (TranslateAcceleratorA(windows[index], accelerators, message) ||
            IsDialogMessageA(windows[index], message))
            return TRUE;
    }
    return FALSE;
}

// Original: COMBATFS.EXE 0x0040b2c0
// FUNCTION: COMBATFS 0x0040b2c0
void* UpdateActiveDialog(void* record, void* context)
{
    ActiveDialog* dialog = (ActiveDialog*)record;
    if (!IsWindow(dialog->window)) {
        ReleaseModuleById(dialog->definition->moduleId);
        if (!(dialog->definition->flags & 8))
            SetPaletteDimmed(FALSE);
        RemoveRecord(&g_activeDialogs, dialog);
        return NULL;
    }
    SendMessageA(dialog->window, 0x464, 0, 0);
    return NULL;
}
