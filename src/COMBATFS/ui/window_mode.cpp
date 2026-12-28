#include "window_mode.h"
#include "main_window.h"
#include "graphics/display.h"
#include "application/events.h"
#include "graphics/graphics_initialization.h"
#include "graphics/graphics_release.h"

// Shared profile key used when saving or resetting the window placement.
// GLOBAL: COMBATFS 0x0041b0c8
char g_maximizedKey[] = "Maximized";

// Original: COMBATFS.EXE 0x00403f30
// FUNCTION: COMBATFS 0x00403f30
void EnterFullscreenMode()
{
    // The event writes this flag through a pointer; its original name is unknown.
    BOOL windowModeHint = FALSE;
    DispatchApplicationEvent(0x2001c, (LPARAM)&windowModeHint);
    BOOL compatibility;
    if (!windowModeHint)
        compatibility = TRUE;
    else if (g_displayWidth >= 640 && g_displayHeight >= 480)
        compatibility = FALSE;
    else
        compatibility = g_applicationMode == 3;
    int mode = g_forceCompatibilityDisplay || compatibility ? 2 : 1;
    BOOL change;
    if (g_fullscreenMode == mode)
        change = FALSE;
    else if (g_fullscreenMode && g_displayWidth == 640 && g_displayHeight == 480)
        change = FALSE;
    else
        change = TRUE;
    g_fullscreenMode = mode;
    if (!change)
        return;

    HWND popup = GetLastActivePopup(g_mainWindow);
    // Retail stores the new mode a second time here.
    g_fullscreenMode = mode;
    ++g_displayChangeDepth;
    if (!g_savedWindowStyle) {
        g_windowWasMaximized = IsZoomed(g_mainWindow);
        if (g_windowWasMaximized)
            ShowWindow(g_mainWindow, SW_RESTORE);
        GetWindowRect(g_mainWindow, &g_savedWindowRect);
        SetWindowLongA(g_mainWindow, GWL_EXSTYLE, 0);
        g_savedWindowStyle = GetWindowLongA(g_mainWindow, GWL_STYLE);
        SetWindowLongA(g_mainWindow, GWL_STYLE,
            (g_savedWindowStyle & ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)) |
            WS_POPUP | WS_SYSMENU);
    }
    if (g_flipChainActive)
        g_fullscreenMenuHidden = TRUE;
    SetMenu(g_mainWindow, g_fullscreenMenuHidden ? NULL : g_mainMenu);
    g_windowLayoutPending = FALSE;
    SetWindowPos(g_mainWindow, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN), SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    ReleaseGraphicsInterfaces();
    InitializeGraphics();
    g_graphicsTransitionPending = FALSE;
    ApplyFullscreenDisplaySettings();
    if (!(g_displayCapabilities & 1) || (g_displayCapabilities & 2))
        SetWindowPos(g_mainWindow, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN),
            GetSystemMetrics(SM_CYSCREEN), SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    ++g_displayGeneration;
    --g_displayChangeDepth;
    PostMessageA(g_mainWindow, WM_QUERYNEWPALETTE, 0, 0);
    PostMessageA(g_mainWindow, WM_SIZE, 0, 0);
    PostMessageA(g_mainWindow, 0x472, 0, 0);
    if (GetWindowThreadProcessId(GetForegroundWindow(), NULL) ==
        GetWindowThreadProcessId(g_mainWindow, NULL)) {
        MSG message;
        while (PeekMessageA(&message, g_mainWindow, WM_ACTIVATEAPP, WM_ACTIVATEAPP, PM_REMOVE)) {}
    }
    if (popup && popup != g_mainWindow)
        SetActiveWindow(popup);
    SetHardwarePresentationActive(g_applicationMode == 0);
}

// Original: COMBATFS.EXE 0x00404200
// FUNCTION: COMBATFS 0x00404200
void RestoreWindowedMode()
{
    if (g_fullscreenMode) {
        GetLastActivePopup(g_mainWindow);
        ++g_displayChangeDepth;
        RestoreDesktopDisplaySettings();
        LONG style = GetWindowLongA(g_mainWindow, GWL_STYLE);
        if (style & WS_CLIPCHILDREN)
            g_savedWindowStyle |= WS_CLIPCHILDREN;
        else
            g_savedWindowStyle &= ~WS_CLIPCHILDREN;
        if (style & WS_DISABLED)
            g_savedWindowStyle |= WS_DISABLED;
        else
            g_savedWindowStyle &= ~WS_DISABLED;
        g_savedWindowStyle |= WS_VISIBLE;
        SetWindowLongA(g_mainWindow, GWL_STYLE, g_savedWindowStyle);
        SetMenu(g_mainWindow, g_menuDisabled ? NULL : g_mainMenu);
        g_windowLayoutPending = FALSE;
        g_savedWindowStyle = 0;
        g_fullscreenMode = 0;
        ReleaseGraphicsInterfaces();
        InitializeGraphics();
        g_graphicsTransitionPending = FALSE;
        BOOL windowModeHint = FALSE;
        DispatchApplicationEvent(0x2001c, (LPARAM)&windowModeHint);
        if (windowModeHint) {
            ComputeDefaultWindowRect();
            SetWindowPos(g_mainWindow, HWND_TOP, g_defaultWindowRect.left, g_defaultWindowRect.top,
                g_defaultWindowRect.right - g_defaultWindowRect.left,
                g_defaultWindowRect.bottom - g_defaultWindowRect.top,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        } else {
            SetWindowPos(g_mainWindow, HWND_TOP, 20000, 20000, 0, 0,
                SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        SetWindowPos(g_mainWindow, HWND_NOTOPMOST, 0, 0, 0, 0,
            SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
        ++g_displayGeneration;
        --g_displayChangeDepth;
        PostMessageA(g_mainWindow, WM_QUERYNEWPALETTE, 0, 0);
        PostMessageA(g_mainWindow, WM_SIZE, 0, 0);
        PostMessageA(g_mainWindow, 0x472, 0, 0);
    }
}

// Original: COMBATFS.EXE 0x00416fe0
// FUNCTION: COMBATFS 0x00416fe0
void SetHardwarePresentationActive(BOOL active)
{
    if (g_flipChainActive && g_graphicsWindowState && g_directDraw) {
        if (active) {
            if (g_graphicsWindowState != 1)
                g_graphicsWindowState = 1;
            g_overlayRedrawCount = 3;
        } else if (g_graphicsWindowState == 1) {
            ++g_displayGeneration;
            g_graphicsWindowState = 2;
            g_directDraw->FlipToGDISurface();
            RedrawWindow(g_mainWindow, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        }
    }
}

// Original: COMBATFS.EXE 0x00409aa0
// FUNCTION: COMBATFS 0x00409aa0
ULONG SetDefaultApplicationSize()
{
    RECT rectangle = {0, 0, 640, 480};
    if (!g_fullscreenMode) {
        AdjustWindowRectEx(&rectangle, GetWindowLongA(g_mainWindow, GWL_STYLE),
            GetMenu(g_mainWindow) != NULL, GetWindowLongA(g_mainWindow, GWL_EXSTYLE));
        SetWindowPos(g_mainWindow, HWND_TOP, 0, 0,
            rectangle.right - rectangle.left, rectangle.bottom - rectangle.top,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    PostMessageA(g_mainWindow, WM_SIZE, 0, 0);
    return 0;
}
