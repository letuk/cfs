#include "ui/window_classes.h"
#include "application.h"
#include "application_platform.h"
#include "application_platform_internal.h"
#include "application_state.h"
#include "application_language.h"
#include "application_startup.h"
#include "application_timer.h"
#include "application_loop.h"
#include "command_line.h"
#include "graphics/display.h"
#include "events.h"
#include "files/file_types.h"
#include "input/keyboard_state.h"
#include "files/paths.h"
#include "resources/resources.h"
#include "resources/strings.h"
#include "ui/window_mode.h"
#include "ui/main_window.h"
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>

// GLOBAL: COMBATFS 0x0041c8b4
BOOL g_configurationLanguageInitialized = FALSE;

// GLOBAL: COMBATFS 0x0041c8b8
BOOL g_idleSuspended = FALSE;
// GLOBAL: COMBATFS 0x0041c8bc
LONG g_applicationTimerTicks = 0;
// GLOBAL: COMBATFS 0x0041c8c0
ULONG g_applicationPreviousFrameTime = 0;

// Registers the window classes of the main window, app windows, floating
// frames and 3D dialog controls.
// Original: COMBATFS.EXE 0x00401160
// FUNCTION: COMBATFS 0x00401160
BOOL InitializeApplicationPlatform(HINSTANCE instance)
{
    // Retail accepts an instance argument but uses the shared instance instead.
    WNDCLASSA windowClass;
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = ApplicationWindowProcedure;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = LoadIconA(g_instance, MAKEINTRESOURCEA(101));
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = g_mainWindowClass;
    if (!RegisterClassA(&windowClass)) {
        ReportApplicationError(0xf002);
        return FALSE;
    }

    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC | CS_GLOBALCLASS;
    windowClass.lpfnWndProc = ChildWindowProcedure;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = NULL;
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = g_childWindowClass;
    if (!RegisterClassA(&windowClass)) {
        ReportApplicationError(0xf005);
        return FALSE;
    }

    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_GLOBALCLASS;
    windowClass.lpfnWndProc = FloatingWindowProcedure;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = NULL;
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = g_floatingWindowClass;
    if (!RegisterClassA(&windowClass)) {
        ReportApplicationError(0xf005);
        return FALSE;
    }

    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_GLOBALCLASS;
    windowClass.lpfnWndProc = Dialog3DWindowProcedure;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = NULL;
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = g_dialog3DWindowClass;
    if (!RegisterClassA(&windowClass)) {
        ReportApplicationError(0xf005);
        return FALSE;
    }

    char drive[MAX_PATH], directory[MAX_PATH], name[MAX_PATH];
    GetModuleFileNameA(g_instance, g_executableDirectory, MAX_PATH);
    SplitFilePath(g_executableDirectory, drive, directory, name, NULL);
    BuildFilePath(g_executableDirectory, drive, directory, NULL);
    AppendString(g_executableDirectory, "\\");
    LoadStringA(g_instance, 5, g_defaultLanguageFile, MAX_PATH);
    SetCurrentDirectoryA(g_executableDirectory);
    _makepath(g_profilePath, drive, directory, name, ".CFG");
    _makepath(g_applicationHelpPath, drive, directory, "help\\cfs", ".hlp");
    if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) &&
        (GetAsyncKeyState(VK_CONTROL) & 0x8000))
        DeleteFileA(g_profilePath);

    char option[MAX_PATH], fileName[MAX_PATH];
    if (ReadCommandLineString("CFG", option, sizeof(option)) == 0) {
        if (!option[0]) {
            DeleteFileA(g_profilePath);
        } else {
            char optionDrive[_MAX_DRIVE], optionDirectory[_MAX_DIR];
            char optionExtension[_MAX_EXT];
            _splitpath(option, optionDrive, optionDirectory, fileName, optionExtension);
            if (!optionDrive[0] && (!optionDirectory[0] || optionDirectory[0] == '\\'))
                lstrcpyA(optionDrive, drive);
            if (!optionDirectory[0])
                lstrcpyA(optionDirectory, directory);
            if (!optionExtension[0])
                lstrcpyA(optionExtension, ".CFG");
            _makepath(g_profilePath, optionDrive, optionDirectory, fileName, optionExtension);
        }
    }
    if (GetFileAttributesA(g_profilePath) == (DWORD)-1) {
        _makepath(fileName, drive, directory, name, ".INI");
        CopyFileA(fileName, g_profilePath, TRUE);
        InitializeConfigurationLanguage();
    }

    SetRectEmpty(&g_defaultWindowRect);
    GetPrivateProfileStringA("MAIN", "Location", "", g_sharedText, 256, g_profilePath);
    sscanf(g_sharedText, "%d,%d,%d,%d", &g_defaultWindowRect.left,
        &g_defaultWindowRect.top, &g_defaultWindowRect.right, &g_defaultWindowRect.bottom);
    RECT workArea;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0);
    OffsetRect(&g_defaultWindowRect, workArea.left, workArea.top);
    if (g_defaultWindowRect.right - g_defaultWindowRect.left == 640 &&
        g_defaultWindowRect.bottom - g_defaultWindowRect.top == 480)
        SetRectEmpty(&g_defaultWindowRect);
    // Retail computes a fresh rectangle unconditionally, even after parsing.
    ComputeDefaultWindowRect();
    if (!LoadApplicationLanguage())
        return FALSE;
    g_forceCompatibilityDisplay = TRUE;
    g_menuDisabled = GetPrivateProfileIntA("MAIN", "HideMenuNormal", 0, g_profilePath);
    g_fullscreenMenuHidden = GetPrivateProfileIntA("MAIN", "HideMenuFullscreen", 1, g_profilePath);
    g_cursorAutoHideEnabled = GetPrivateProfileIntA("MAIN", "CursorAutoHide", 1, g_profilePath);
    g_mainWindow = CreateWindowExA(0, g_mainWindowClass, "",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        20000, 20000, g_defaultWindowRect.right - g_defaultWindowRect.left,
        g_defaultWindowRect.bottom - g_defaultWindowRect.top,
        NULL, NULL, g_instance, NULL);
    if (!g_mainWindow) {
        ReportApplicationError(0xf001);
        return FALSE;
    }
    ShowWindow(g_mainWindow, SW_SHOW);
    UpdateWindow(g_mainWindow);
    g_app.m_pMainWnd = &g_applicationWindow;
    g_app.m_pMainWnd->Attach(g_mainWindow);
    InitCommonControls();
    LoadResourceStringAllocated(0x9520, &g_controlKeyPrefix);
    LoadResourceStringAllocated(0x9521, &g_shiftKeyPrefix);
    LoadResourceStringAllocated(0x9522, &g_altKeyPrefix);
    LoadResourceStringAllocated(0x9523, &g_numLockKeyName);
    LoadResourceStringAllocated(0x9524, &g_numEnterKeyName);
    LoadResourceStringAllocated(0x9525, &g_numDivideKeyName);
    LoadResourceStringAllocated(0x9526, &g_pauseKeyName);
    LoadResourceStringAllocated(0x9527, &g_contextMenuKeyName);
    LoadResourceStringAllocated(0x9528, &g_rightWindowsKeyName);
    LoadResourceStringAllocated(0x9529, &g_leftWindowsKeyName);
    // The non-STRICT VC5 SDK declares HOOKPROC as generic FARPROC. The target
    // itself has the verified three-argument keyboard-hook signature.
    g_keyboardHook = SetWindowsHookExA(WH_KEYBOARD, (HOOKPROC)ApplicationKeyboardHook,
        NULL, GetCurrentThreadId());
    return TRUE;
}

// Original: COMBATFS.EXE 0x004019b0
// FUNCTION: COMBATFS 0x004019b0
void InitializeConfigurationLanguage()
{
    g_configurationLanguageInitialized = TRUE;
    WritePrivateProfileStringA("LANGUAGE", "DLL", g_defaultLanguageFile, g_profilePath);
}
