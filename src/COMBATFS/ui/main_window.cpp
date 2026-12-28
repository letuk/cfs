#include "ui/window_classes.h"
#include "main_window.h"
#include "application/application_platform_internal.h"
#include "application/application_services.h"
#include "application/application_state.h"
#include "graphics/display.h"
#include "application/events.h"
#include "graphics/graphics_adapters.h"
#include "window_mode.h"
#include "app_window_internal.h"
#include "application/application_busy.h"
#include "application/application_callbacks.h"
#include "application/application_help.h"
#include "application/application_launch.h"
#include "application/application_loop.h"
#include "application/application_platform.h"
#include "application/application_profile.h"
#include "application/application_startup.h"
#include "application/application_timer.h"
#include "graphics/graphics_clipping.h"
#include "graphics/graphics_initialization.h"
#include "graphics/graphics_release.h"
#include "graphics/graphics_surfaces.h"
#include "input/keyboard_state.h"
#include "menus.h"
#include "input/mouse_yoke.h"
#include "graphics/palette_state.h"
#include "resources/resources.h"
#include "sound/sound.h"
#include "resources/strings.h"
#include <imm.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <string.h>

// The application counts as visible while any part of the main window is
// not obscured.
// Original: COMBATFS.EXE 0x004029b0
// FUNCTION: COMBATFS 0x004029b0
void UpdateApplicationVisibility()
{
    RECT clip;
    HDC dc = GetDCEx(g_mainWindow, NULL, DCX_CACHE | DCX_CLIPSIBLINGS);
    int region = GetClipBox(dc, &clip);
    ReleaseDC(g_mainWindow, dc);
    g_applicationVisible = region != NULLREGION;
}

// WinHelp tab command of later SDK headers; the VC5 headers lack it.
#ifndef HELP_TAB
#define HELP_TAB 0x000f
#endif

// Activation changes that do not raise EVENT_APPLICATION_ACTIVATED; the two
// initial activations of the main window are not reported.
// GLOBAL: COMBATFS 0x0041bb0c
int g_ignoredActivationEvents = 2;
// GLOBAL: COMBATFS 0x0041c9a4
BOOL g_graphicsTransitionPending = FALSE;
// GLOBAL: COMBATFS 0x0041c9a8
BOOL g_windowLayoutPending = FALSE;

// Set while the application is paused for the menu bar or a deactivation.
// GLOBAL: COMBATFS 0x0041c9ac
BOOL g_menuPauseActive = FALSE;
// Set while the full screen display mode is suspended for another application.
// GLOBAL: COMBATFS 0x0041c9b0
BOOL g_fullscreenDisplaySuspended = FALSE;

// Private messages of the main window.
enum
{
    WM_MAIN_WINDOW_FOREGROUND = WM_USER + 107,
    WM_MAIN_WINDOW_RELEASE_ACTIVE = WM_USER + 110,
    WM_MAIN_WINDOW_RESTART_GRAPHICS = WM_USER + 111,
    WM_MAIN_WINDOW_RETURN_TO_DESKTOP = WM_USER + 112,
    WM_MAIN_WINDOW_SYSTEM_COLORS = WM_USER + 114,
    WM_MAIN_WINDOW_GRAPHICS_WINDOW = WM_USER + 115
};

// Application events raised by the main window; names are inferred.
enum
{
    EVENT_MENU_LOOP_BEGIN = 0x20000,
    EVENT_MENU_LOOP_END = 0x20001,
    EVENT_APPLICATION_ACTIVATED = 0x20011,
    EVENT_LAUNCH_COMMAND = 0x2001b,
    EVENT_MAIN_SIZE_MOVE_BEGIN = 0x2001d,
    EVENT_MAIN_SIZE_MOVE_END = 0x2001e,
    EVENT_EXIT_REQUEST = 0x100c4,
    EVENT_MENU_PAUSE_BEGIN = 0x100f8,
    EVENT_MENU_PAUSE_END = 0x100f9
};

// Main menu commands handled by the window itself.
enum
{
    ID_DEFAULT_WINDOW_SIZE = 0x1103,
    ID_EXIT = 0x110a,
    ID_GRAPHICS_WINDOW = 0x1507,
    ID_HELP_TOPICS = 0x1602,
    ID_HELP_INDEX = 0x1670,
    ID_WEB_FREE_STUFF = 0x1661,
    ID_WEB_PRODUCT_NEWS = 0x1662,
    ID_WEB_FAQ = 0x1663,
    ID_WEB_ONLINE_SUPPORT = 0x1664,
    ID_WEB_FS6_PAGE = 0x1665,
    ID_WEB_FEEDBACK = 0x1666,
    ID_WEB_DIRECTORY = 0x1667,
    ID_WEB_SEARCH = 0x1668,
    ID_WEB_TUTORIAL = 0x1669,
    ID_WEB_MS_PAGE = 0x166a
};

BOOL HandleApplicationCommand(HWND window, UINT command, UINT notification, HWND control);
BOOL CALLBACK SendDockToWindow(HWND window, LPARAM);
BOOL CALLBACK SendExitSizeMoveToWindow(HWND window, LPARAM);
BOOL CALLBACK SendMoveToWindow(HWND window, LPARAM);
BOOL CALLBACK ActivateFloatingWindow(HWND window, LPARAM active);
BOOL CALLBACK KeepToolWindowVisible(HWND window, LPARAM);

// Window procedure of the main application window.
// Original: COMBATFS.EXE 0x00402ab0
// FUNCTION: COMBATFS 0x00402ab0
LRESULT CALLBACK ApplicationWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    POINT cursor;
    RECT client;
    RECT windowRect;
    switch (message) {
    case WM_CREATE:
        {
            g_systemPalette = (HPALETTE)GetStockObject(DEFAULT_PALETTE);
            GetPaletteEntries(g_systemPalette, 0, 10, &g_graphicsPalette.colors[0]);
            GetPaletteEntries(g_systemPalette, 10, 10, &g_graphicsPalette.colors[246]);
            for (int index = 10; index < 246; ++index)
                g_graphicsPalette.colors[index].peFlags = PC_RESERVED;
            HDC dc = GetDC(window);
            g_systemPalette = CreateHalftonePalette(dc);
            ReleaseDC(window, dc);
            LoadResourceString(2, g_sharedText, 256);
            SetWindowTextA(window, g_sharedText);
            ImmAssociateContext(window, NULL);
            SendMessageA(window, WM_IME_NOTIFY, IMN_CLOSESTATUSWINDOW, 0);
        }
        break;
    case WM_ACTIVATE:
        if (wParam && g_graphicsTransitionPending) {
            g_graphicsTransitionPending = FALSE;
            PostMessageA(window, WM_MAIN_WINDOW_RESTART_GRAPHICS, 0, 0);
        }
        if (LOWORD(wParam) == WA_INACTIVE) {
            DispatchApplicationEvent(EVENT_MENU_PAUSE_BEGIN, 0);
            g_menuPauseActive = TRUE;
            UpdateApplicationVisibility();
            break;
        }
        if (g_menuPauseActive) {
            g_menuPauseActive = FALSE;
            DispatchApplicationEvent(EVENT_MENU_PAUSE_END, 0);
            UpdateApplicationVisibility();
            break;
        }
        UpdateApplicationVisibility();
        break;
    case WM_SIZE:
        if (!g_displayChangeDepth) {
            SaveMainWindowPlacement(window);
            if (!IsIconic(window)) {
                BOOL menuShown;
                if (g_fullscreenMode)
                    menuShown = !g_fullscreenMenuHidden;
                else
                    menuShown = !g_menuDisabled;
                BOOL hasMenu = GetMenu(window) != NULL;
                GetClientRect(window, &client);
                // Measure the client area the window has once the menu bar
                // matches its hidden state.
                if (hasMenu != menuShown) {
                    if (hasMenu)
                        client.top -= GetSystemMetrics(SM_CYMENU);
                    else
                        client.bottom -= GetSystemMetrics(SM_CYMENU);
                }
                if (g_fullscreenMode) {
                    client.right = client.left + g_displayWidth;
                    client.bottom = client.top + g_displayHeight;
                    if (!g_fullscreenMenuHidden)
                        client.bottom -= GetSystemMetrics(SM_CYMENU);
                }
                if (!EqualRect(&client, &g_appWindowClientRect)) {
                    g_appWindowClientRect = client;
                    g_unitToPixelX = (client.right - client.left) * 0x10000 / 0x2000;
                    g_unitToPixelY = (client.bottom - client.top) * 0x10000 / 0x1800;
                    EnumChildWindows(window, (WNDENUMPROC)SendDockToWindow, 0);
                    if (!g_forceCompatibilityDisplay)
                        GetWindowRect(window, &g_defaultWindowRect);
                    g_mouseYokeCenter.x = (g_defaultWindowRect.right - g_defaultWindowRect.left) / 2 +
                        g_defaultWindowRect.left;
                    g_mouseYokeCenter.y = (g_defaultWindowRect.bottom - g_defaultWindowRect.top) / 2 +
                        g_defaultWindowRect.top;
                }
            }
        }
        break;
    case WM_MOVE:
        if (!g_displayChangeDepth) {
            SaveMainWindowPlacement(window);
            GetWindowRect(window, &windowRect);
            if (windowRect.left < windowRect.right && windowRect.top < windowRect.bottom &&
                !g_forceCompatibilityDisplay) {
                g_defaultWindowRect = windowRect;
                g_mouseYokeCenter.x = (windowRect.right - windowRect.left) / 2 + windowRect.left;
                g_mouseYokeCenter.y = (windowRect.bottom - windowRect.top) / 2 + windowRect.top;
            }
            EnumChildWindows(window, (WNDENUMPROC)SendMoveToWindow, 0);
        }
        break;
    case WM_CLOSE:
        timeKillEvent(g_applicationTimerId);
        timeEndPeriod(g_applicationTimerPeriod);
        g_applicationTimerHandler = NULL;
        g_applicationEventHandler = NULL;
        g_applicationFrameHandler = NULL;
        g_applicationCloseHandler();
        break;
    case WM_DESTROY:
        ShowApplicationHelp(window, g_applicationHelpPath, HELP_QUIT, 0);
        wsprintfA(g_sharedText, "%d", g_menuDisabled);
        WritePrivateProfileStringA("MAIN", "HideMenuNormal", g_sharedText, g_profilePath);
        wsprintfA(g_sharedText, "%d", g_fullscreenMenuHidden);
        WritePrivateProfileStringA("MAIN", "HideMenuFullscreen", g_sharedText, g_profilePath);
        if (g_fullscreenMode)
            RestoreWindowedMode();
        if (g_systemPalette) {
            DeleteObject(g_systemPalette);
            g_systemPalette = NULL;
        }
        SetFullscreenSystemColors(FALSE);
        PostQuitMessage(0);
        return 0;
    case WM_ACTIVATEAPP:
        if (!g_displayChangeDepth) {
            if (wParam) {
                g_graphicsWindowState = 1;
                if (g_fullscreenDisplaySuspended) {
                    ApplyFullscreenDisplaySettings();
                    g_fullscreenDisplaySuspended = FALSE;
                }
                InitializeGraphics();
            } else {
                g_graphicsWindowState = 0;
                if (g_fullscreenMode) {
                    g_fullscreenDisplaySuspended = TRUE;
                    RestoreDesktopDisplaySettings();
                    if (g_fullscreenMode && g_windowLayoutPending) {
                        SetMenu(g_mainWindow, g_fullscreenMenuHidden ? NULL : g_mainMenu);
                        g_windowLayoutPending = FALSE;
                    }
                }
            }
            if (!g_applicationMode)
                SetPaletteDimmed(!wParam);
            else
                SetHardwarePresentationActive(FALSE);
            SetSoundFocus(wParam);
            if (g_ignoredActivationEvents)
                --g_ignoredActivationEvents;
            else
                DispatchApplicationEvent(EVENT_APPLICATION_ACTIVATED, wParam);
            EnumThreadWindows(GetCurrentThreadId(), (WNDENUMPROC)ActivateFloatingWindow, wParam);
            UpdateApplicationVisibility();
            PostMessageA(window, WM_MAIN_WINDOW_SYSTEM_COLORS, 0, 0);
            return 0;
        }
        break;
    case WM_SETCURSOR:
        g_cursorIdleDelay = 100;
        if (SelectHardwareCursor(window, wParam, lParam))
            return TRUE;
        if (g_applicationBusy) {
            SetCursor(LoadCursorA(NULL, IDC_WAIT));
            return TRUE;
        }
        if (g_forceCompatibilityDisplay && g_fullscreenMode) {
            SetCursor(NULL);
            return TRUE;
        }
        break;
    case WM_MOUSEACTIVATE:
        if (!g_graphicsWindowState) {
            int hitTest = LOWORD(lParam);
            if (hitTest > HTNOWHERE && hitTest <= HTCAPTION)
                return MA_ACTIVATEANDEAT;
        }
        break;
    case WM_POWER:
        if (wParam == PWR_SUSPENDREQUEST && g_graphicsWindowState)
            return PWR_FAIL;
        break;
    case WM_COPYDATA:
        {
            COPYDATASTRUCT* copy = (COPYDATASTRUCT*)lParam;
            if (copy->dwData == 0x10000000)
                ReceiveApplicationLaunchRequest((HWND)wParam, copy);
            if (copy->dwData == 0x1666b && IsWindowEnabled(window))
                DispatchApplicationEvent(EVENT_LAUNCH_COMMAND, (LPARAM)copy->lpData);
        }
        break;
    case WM_DISPLAYCHANGE:
        ++g_displayGeneration;
        EnumThreadWindows(GetCurrentThreadId(), (WNDENUMPROC)KeepToolWindowVisible, lParam);
        break;
    case WM_PAINT:
    case WM_NCPAINT:
        UpdateApplicationVisibility();
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        // The Alt key pauses the application and shows a hidden menu bar.
        if (wParam == VK_MENU) {
            DispatchApplicationEvent(EVENT_MENU_PAUSE_BEGIN, 0);
            g_menuPauseActive = TRUE;
            if (!GetMenu(window)) {
                g_windowLayoutPending = TRUE;
                SetMenu(window, g_mainMenu);
            }
        }
        if (ProcessKeyboardMessage(message, wParam, lParam))
            return 0;
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (ProcessKeyboardMessage(message, wParam, lParam))
            return 0;
        break;
    case WM_COMMAND:
        if (HandleApplicationCommand(window, LOWORD(wParam), HIWORD(wParam), (HWND)lParam) ||
            DispatchApplicationEvent(wParam, lParam))
            return 0;
        break;
    case WM_INITMENU:
        if (g_flipChainActive)
            EnableMenuItem((HMENU)wParam, ID_GRAPHICS_WINDOW, MF_GRAYED);
        break;
    case WM_SYSCOMMAND:
        switch (wParam & 0xfff0) {
        case SC_SIZE:
        case SC_MOVE:
            {
                DispatchApplicationEvent(EVENT_MAIN_SIZE_MOVE_BEGIN, 0);
                LRESULT result = DefWindowProcA(window, WM_SYSCOMMAND, wParam, lParam);
                DispatchApplicationEvent(EVENT_MAIN_SIZE_MOVE_END, 0);
                return result;
            }
        case SC_CLOSE:
            if (!g_applicationBusy)
                DispatchApplicationEvent(EVENT_EXIT_REQUEST, 0);
            return 0;
        case SC_SCREENSAVE:
        case SC_MONITORPOWER:
            if (g_graphicsWindowState)
                return 0;
            break;
        }
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        // Mouse yoke: report the offset from the window center and keep the
        // cursor centered.
        if (g_mouseYokeActive) {
            GetCursorPos(&cursor);
            LONG x = g_mouseYokeCenter.x - cursor.x;
            LONG y = g_mouseYokeCenter.y - cursor.y;
            g_mouseYokeHandler(x, y, wParam);
            if (x || y)
                SetCursorPos(g_mouseYokeCenter.x, g_mouseYokeCenter.y);
        }
        break;
    case WM_ENTERMENULOOP:
        if (!g_applicationMode) {
            SetHardwarePresentationActive(FALSE);
            g_applicationMode = 1;
            SuspendMenuBarRedraw();
            DispatchApplicationEvent(EVENT_MENU_LOOP_BEGIN, 0);
            ResumeMenuBarRedraw();
        }
        break;
    case WM_EXITMENULOOP:
        if (g_applicationMode == 1) {
            SuspendMenuBarRedraw();
            DispatchApplicationEvent(EVENT_MENU_LOOP_END, 0);
            ResumeMenuBarRedraw();
            g_applicationMode = 0;
            g_applicationResetFrameTime = TRUE;
            if (g_windowLayoutPending) {
                g_windowLayoutPending = FALSE;
                SetMenu(window, NULL);
            }
            if (g_menuPauseActive) {
                g_menuPauseActive = FALSE;
                DispatchApplicationEvent(EVENT_MENU_PAUSE_END, 0);
            }
            SetHardwarePresentationActive(TRUE);
        }
        break;
    case WM_ENTERSIZEMOVE:
        DispatchApplicationEvent(EVENT_MAIN_SIZE_MOVE_BEGIN, 0);
        SetHardwarePresentationActive(FALSE);
        g_mainWindowSizeMoveActive = TRUE;
        break;
    case WM_EXITSIZEMOVE:
        SetHardwarePresentationActive(TRUE);
        g_mainWindowSizeMoveActive = FALSE;
        EnumChildWindows(window, (WNDENUMPROC)SendExitSizeMoveToWindow, 0);
        DispatchApplicationEvent(EVENT_MAIN_SIZE_MOVE_END, 0);
        break;
    case WM_QUERYNEWPALETTE:
        // While inactive, the palette is realized once activation completes.
        if (!g_graphicsWindowState && wParam != 1 && lParam != 1) {
            PostMessageA(window, WM_QUERYNEWPALETTE, 1, 1);
        } else if (g_systemPalette && !g_forceCompatibilityDisplay) {
            HDC dc = GetDC(window);
            HPALETTE previous = SelectPalette(dc, g_systemPalette, FALSE);
            RealizePalette(dc);
            SelectPalette(dc, previous, FALSE);
            ReleaseDC(window, dc);
        }
        break;
    case WM_PALETTECHANGED:
        if (g_paletteMode.dimmed)
            RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
        break;
    case WM_MAIN_WINDOW_FOREGROUND:
        if (GetForegroundWindow() == GetLastActivePopup(g_mainWindow))
            SetSoundFocus(TRUE);
        break;
    case WM_MAIN_WINDOW_SYSTEM_COLORS:
        SetFullscreenSystemColors(g_graphicsWindowState != 0);
        break;
    case WM_MAIN_WINDOW_RELEASE_ACTIVE:
        if (wParam && GetActiveWindow() == (HWND)lParam)
            SetActiveWindow(g_mainWindow);
        break;
    case WM_MAIN_WINDOW_GRAPHICS_WINDOW:
        if (!LOWORD(wParam) || GetActiveWindow() != (HWND)lParam)
            DetachGraphicsClipper();
        else
            AttachGraphicsClipper((HWND)lParam);
        break;
    case WM_MAIN_WINDOW_RESTART_GRAPHICS:
        if (g_graphicsWindowState && !g_applicationMode) {
            if (g_fullscreenMode) {
                RestoreWindowedMode();
                EnterFullscreenMode();
            } else {
                ReleaseGraphicsInterfaces();
                InitializeGraphics();
            }
            g_graphicsTransitionPending = FALSE;
        } else {
            g_graphicsTransitionPending = TRUE;
        }
        break;
    case WM_MAIN_WINDOW_RETURN_TO_DESKTOP:
        ReturnToDesktopDisplay(wParam);
        if (wParam)
            SetFullscreenSystemColors(FALSE);
        break;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

// Handles main menu commands of the window itself: exit, help topics and web
// links. Returns FALSE for commands left to the application event handler.
// Original: COMBATFS.EXE 0x00403700
// FUNCTION: COMBATFS 0x00403700
BOOL HandleApplicationCommand(HWND window, UINT command, UINT notification, HWND control)
{
    // Retail also clears an unused buffer that shares the frame slot.
    char unusedPath[MAX_PATH + 1] = "";
    char conceptHelp[MAX_PATH + 1] = "";
    CopyString(conceptHelp, g_applicationHelpPath);
    AppendString(conceptHelp, ">Concept");
    if (notification > 1)
        return FALSE;
    switch (command) {
    case ID_EXIT:
        DispatchApplicationEvent(EVENT_EXIT_REQUEST, 0);
        break;
    case ID_DEFAULT_WINDOW_SIZE:
        if (GetKeyState(VK_SHIFT) & 0x8000)
            SetDefaultApplicationSize();
        return FALSE;
    case 0x1601:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbba);
        break;
    case 0x1609:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbbc);
        break;
    case ID_HELP_TOPICS:
        ShowApplicationHelp(g_mainWindow, g_applicationHelpPath, HELP_TAB, 0);
        break;
    case 0x1604:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 3000);
        break;
    case ID_WEB_FREE_STUFF:
        LoadResourceString(0xf600, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "FreeStuff", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_PRODUCT_NEWS:
        LoadResourceString(0xf601, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "ProductNews", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_FAQ:
        LoadResourceString(0xf602, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "FAQ", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_ONLINE_SUPPORT:
        LoadResourceString(0xf603, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "OnlineSupport", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_FS6_PAGE:
        LoadResourceString(0xf604, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "FS6Page", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_FEEDBACK:
        LoadResourceString(0xf605, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "Feedback", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_DIRECTORY:
        LoadResourceString(0xf606, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "WebDirectory", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_SEARCH:
        {
            // Prefer the search page configured for Internet Explorer.
            HKEY key;
            g_sharedText[0] = '\0';
            if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Internet Explorer\\Main",
                    0, KEY_READ, &key) == ERROR_SUCCESS) {
                DWORD size = MAX_PATH;
                if (RegQueryValueExA(key, "Search Page", NULL, NULL, (BYTE*)g_sharedText, &size) !=
                    ERROR_SUCCESS)
                    g_sharedText[0] = '\0';
            }
            if (!g_sharedText[0]) {
                LoadResourceString(0xf607, g_sharedText, MAX_PATH);
                ReadApplicationProfileString("Internet", "SearchWeb", g_sharedText, MAX_PATH);
            }
            ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
            break;
        }
    case ID_WEB_TUTORIAL:
        LoadResourceString(0xf608, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "WebTutorial", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_WEB_MS_PAGE:
        LoadResourceString(0xf609, g_sharedText, MAX_PATH);
        ReadApplicationProfileString("Internet", "MSPage", g_sharedText, MAX_PATH);
        ShellExecuteA(g_mainWindow, NULL, g_sharedText, NULL, NULL, SW_SHOWNORMAL);
        break;
    case ID_HELP_INDEX:
        ShowApplicationHelp(g_mainWindow, g_applicationHelpPath, HELP_TAB, 0);
        break;
    // Context help topics of the concept window.
    case 0x1671:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbc4);
        break;
    case 0x1672:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbc6);
        break;
    case 0x1673:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbc8);
        break;
    case 0x1674:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbca);
        break;
    case 0x1675:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbcc);
        break;
    case 0x1676:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbce);
        break;
    case 0x1677:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbd0);
        break;
    case 0x1678:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbd2);
        break;
    case 0x1679:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbd4);
        break;
    case 0x167a:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbd6);
        break;
    case 0x167b:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbd8);
        break;
    case 0x167c:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbda);
        break;
    case 0x167d:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbdc);
        break;
    case 0x167e:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbde);
        break;
    case 0x1680:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbe0);
        break;
    case 0x1681:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbe2);
        break;
    case 0x1682:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbe4);
        break;
    case 0x1683:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbe6);
        break;
    case 0x1684:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbe8);
        break;
    case 0x1685:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbea);
        break;
    case 0x1686:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbec);
        break;
    case 0x1687:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbee);
        break;
    case 0x1688:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbf0);
        break;
    case 0x1689:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbf2);
        break;
    case 0x168a:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbf4);
        break;
    case 0x168b:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbf6);
        break;
    case 0x168c:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xbf8);
        break;
    case 0x168d:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xc08);
        break;
    case 0x168e:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xc0a);
        break;
    case 0x1690:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xc0c);
        break;
    case 0x1691:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xc0e);
        break;
    case 0x1692:
        ShowApplicationHelp(g_mainWindow, conceptHelp, HELP_CONTEXT, 0xc10);
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

// Child window enumeration callbacks forwarding main window changes.
// Original: COMBATFS.EXE 0x00404390
// FUNCTION: COMBATFS 0x00404390
BOOL CALLBACK SendDockToWindow(HWND window, LPARAM)
{
    SendMessageA(window, WM_USER + 103, 0, 0);
    return TRUE;
}

// Original: COMBATFS.EXE 0x004043b0
// FUNCTION: COMBATFS 0x004043b0
BOOL CALLBACK SendExitSizeMoveToWindow(HWND window, LPARAM)
{
    SendMessageA(window, WM_EXITSIZEMOVE, 0, 0);
    return TRUE;
}

// Original: COMBATFS.EXE 0x004043d0
// FUNCTION: COMBATFS 0x004043d0
BOOL CALLBACK SendMoveToWindow(HWND window, LPARAM)
{
    SendMessageA(window, WM_MOVE, 0, 0);
    return TRUE;
}

// Thread window callback: shows the activation state of the application in
// the caption of floating app window frames.
// Original: COMBATFS.EXE 0x004043f0
// FUNCTION: COMBATFS 0x004043f0
BOOL CALLBACK ActivateFloatingWindow(HWND window, LPARAM active)
{
    char className[256];
    GetClassNameA(window, className, 255);
    if (!strcmpi(className, g_floatingWindowClass)) {
        SendMessageA(window, WM_NCACTIVATE, active, 0);
        RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
    }
    return TRUE;
}

// Thread window callback after a display change: moves visible tool windows
// that are no longer on the screen.
// Original: COMBATFS.EXE 0x00404460
// FUNCTION: COMBATFS 0x00404460
BOOL CALLBACK KeepToolWindowVisible(HWND window, LPARAM)
{
    if ((GetWindowLongA(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) && IsWindowVisible(window)) {
        HDC screen = GetDC(NULL);
        RECT rectangle;
        GetWindowRect(window, &rectangle);
        if (!RectVisible(screen, &rectangle))
            SetWindowPos(window, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        ReleaseDC(NULL, screen);
    }
    return TRUE;
}
