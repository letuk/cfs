#include "application.h"
#include "ui/window_classes.h"
#include "application_startup.h"
#include "application_startup_internal.h"
#include "application_state.h"
#include "application_launch.h"
#include "application_timer.h"
#include "command_line.h"
#include "installation_media.h"
#include "events.h"
#include "graphics/display.h"
#include "ui/window_mode.h"
#include "graphics/graphics_initialization.h"
#include "graphics/graphics_release.h"
#include "sound/sound.h"
#include "modules/modules.h"
#include "ui/dialog_registry.h"
#include "application_profile.h"
#include "application_help.h"
#include "application_movie.h"
#include "application_platform.h"
#include <string.h>

// Its address is taken. VC5 emits the inline callback separately from the
// identical DumpScreen stub, as required by the two retail entry points.
// Original: COMBATFS.EXE 0x004021c0
// FUNCTION: COMBATFS 0x004021c0
inline int ApplicationStartupDialogCallback(void*)
{
    return 0;
}

// Estimates the processor clock in MHz from the time stamp counter cycles of a
// short delay loop, measured against the performance counter. Returns zero
// without a Pentium class processor with a time stamp counter.
// Retail builds the EBP frame and register use of __asm blocks around CPUID
// and RDTSC, which the original compiler cannot generate. Its inline assembler
// lacks both mnemonics, so they are emitted by opcode.
// Original: COMBATFS.EXE 0x004021d0
// FUNCTION: COMBATFS 0x004021d0
int EstimateProcessorSpeed()
{
    SYSTEM_INFO system;
    memset(&system, 0, sizeof(system));
    GetSystemInfo(&system);
    if (system.wProcessorArchitecture != PROCESSOR_ARCHITECTURE_INTEL)
        return 0;
    if (system.dwProcessorType < PROCESSOR_INTEL_PENTIUM)
        return 0;
    DWORD value;
    __asm {
        mov eax, 1
        _emit 0x0f // cpuid
        _emit 0xa2
        mov value, edx
    }
    if (!(value & 0x10)) // time stamp counter
        return 0;
    HANDLE process = GetCurrentProcess();
    DWORD priorityClass = GetPriorityClass(process);
    SetPriorityClass(process, REALTIME_PRIORITY_CLASS);
    LARGE_INTEGER frequency;
    LARGE_INTEGER start;
    LARGE_INTEGER end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    __asm {
        _emit 0x0f // rdtsc
        _emit 0x31
        mov ecx, 100000
    delay:
        dec ecx
        jnz delay
        mov ebx, eax
        _emit 0x0f // rdtsc
        _emit 0x31
        sub eax, ebx
        mov value, eax
    }
    QueryPerformanceCounter(&end);
    SetPriorityClass(process, priorityClass);
    int microseconds = MulDiv(end.LowPart - start.LowPart, 1000000, frequency.LowPart);
    return ((int)value + microseconds / 2) / microseconds;
}

// Reconstruction-only helpers for the two startup memory thresholds.
inline BOOL IsPhysicalMemoryLow(const MEMORYSTATUS& memory)
{
    return memory.dwTotalPhys < 0xf00000;
}

inline BOOL IsAvailableMemoryLow(const MEMORYSTATUS& memory)
{
    return memory.dwAvailPhys + memory.dwAvailPageFile < 0x2000000;
}

// Reconstruction-only helper. Both memory checks share one failure path.
inline BOOL ReportInsufficientMemory()
{
    LoadStringA(g_instance, 7, g_sharedText, MAX_PATH);
    MessageBoxA(NULL, g_sharedText, NULL, MB_ICONHAND);
    return FALSE;
}

// Reconstruction-only helper. Each retry starts with the installation
// drive, then scans A through Z if the disc has moved.
inline BOOL FindInstallationMedia()
{
    BOOL found = IsInstallationMedia(g_installedFromDirectory[0]);
    if (!found) {
        for (char drive = 'A'; drive <= 'Z' && !found; ++drive)
            found = IsInstallationMedia(drive);
    }
    return found;
}

// Reconstruction-only helper for the startup display check.
inline BOOL IsColorDepthTooLow(HDC screen)
{
    if (GetDeviceCaps(screen, BITSPIXEL) * GetDeviceCaps(screen, PLANES) < 8)
        return TRUE;
    return FALSE;
}

// Original: COMBATFS.EXE 0x00401c80
// FUNCTION: COMBATFS 0x00401c80
BOOL InitializeApplicationRuntime()
{
    // Retail uses the same stack slot for the color check and ShowLogo value.
    int startupOption = FALSE;
    if (!GetCommandLineOptionState("DEBUG")) {
        HWND existing = FindWindowA(g_mainWindowClass, NULL);
        if (existing) {
            SendApplicationLaunchRequest(existing);
            return FALSE;
        }
    }
    g_instance = AfxGetInstanceHandle();
    MEMORYSTATUS memory;
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    if (IsPhysicalMemoryLow(memory))
        return ReportInsufficientMemory();
    if (IsAvailableMemoryLow(memory))
        return ReportInsufficientMemory();
    HKEY key;
    DWORD length;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Microsoft Games\\Combat Flight Simulator\\1.00",
        0, KEY_ALL_ACCESS, &key) == ERROR_SUCCESS) {
        length = 256;
        RegQueryValueExA(key, "InstalledTo", NULL, NULL,
            (BYTE*)g_installedToDirectory, &length);
        length = 256;
        RegQueryValueExA(key, "InstalledFrom", NULL, NULL,
            (BYTE*)g_installedFromDirectory, &length);
        RegCloseKey(key);
    }

    char caption[MAX_PATH];
    LoadStringA(g_instance, 1500, g_sharedText, MAX_PATH);
    LoadStringA(g_instance, 1502, caption, MAX_PATH);
    MSGBOXPARAMSA message;
    message.cbSize = sizeof(message);
    message.hwndOwner = NULL;
    message.lpszText = g_sharedText;
    message.lpszCaption = caption;
    message.dwStyle = MB_SETFOREGROUND | MB_USERICON | MB_RETRYCANCEL;
    message.hInstance = g_instance;
    message.lpszIcon = MAKEINTRESOURCEA(101);
    message.dwLanguageId = 0;
    BOOL mediaFound;
    do {
        mediaFound = FindInstallationMedia();
        if (!mediaFound && MessageBoxIndirectA(&message) == IDCANCEL)
            return FALSE;
    } while (!mediaFound);

    if (!InitializeApplicationPlatform(g_instance))
        return FALSE;
    HDC screen = GetDC(NULL);
    if (IsColorDepthTooLow(screen))
        startupOption = TRUE;
    ReleaseDC(NULL, screen);
    if (startupOption) {
        LoadStringA(g_languageModule, 0xf406, g_sharedText, MAX_PATH);
        message.cbSize = sizeof(message);
        message.hwndOwner = NULL;
        message.hInstance = NULL;
        message.lpszText = g_sharedText;
        message.lpszCaption = NULL;
        message.dwStyle = MB_SETFOREGROUND | MB_HELP | MB_ICONHAND;
        message.lpszIcon = NULL;
        message.dwContextHelpId = 0xbc2;
        message.lpfnMsgBoxCallback = ApplicationStartupHelp;
        message.dwLanguageId = 0;
        MessageBoxIndirectA(&message);
        return FALSE;
    }

    if (GetPrivateProfileIntA("PREFS", "FULL_640", 1, g_profilePath)) {
        InitializeGraphics();
        EnterFullscreenMode();
    }
    startupOption = 1;
    ReadCommandLineInteger("ShowLogo", &startupOption);
    BOOL profileLogo = GetPrivateProfileIntA("MAIN", "ShowLogo", 1, g_profilePath);
    BOOL launchedFromZone = FALSE;
    switch (GetCommandLineOptionState("ZoneLaunch")) {
    case 0:
        launchedFromZone = FALSE;
        break;
    case 1:
        launchedFromZone = TRUE;
        break;
    case 2:
        launchedFromZone = TRUE;
        break;
    }
    if (profileLogo && startupOption && !launchedFromZone)
        PlayOpeningMovie();
    g_forceCompatibilityDisplay = FALSE;
    SendMessageA(g_mainWindow, WM_QUERYNEWPALETTE, 0, 0);
    g_forceCompatibilityDisplay = TRUE;
    InitializeSound();
    if (!g_fullscreenMode)
        InitializeGraphics();
    DiscoverApplicationModules();

    ApplicationStartupDialogState dialog;
    dialog.unknown0 = 0;
    dialog.unknown8 = 0;
    dialog.callback = ApplicationStartupDialogCallback;
    dialog.starting = TRUE;
    ShowModelessDialog(1, &dialog);
    if (GetPrivateProfileIntA("MAIN", "NoWarnNot256", -1, g_profilePath) == -1)
        WritePrivateProfileStringA("MAIN", "NoWarnNot256", "1", g_profilePath);
    InitializeModuleRuntime();
    // At 0x0040204a a newly initialized configuration skips the PREFS
    // lookup and goes straight to the processor check at 0x0040205a.
    if (g_configurationLanguageInitialized || !HasApplicationProfileSection("PREFS")) {
        SYSTEM_INFO system;
        GetSystemInfo(&system);
        int detail;
        if (system.dwProcessorType == PROCESSOR_INTEL_486) {
            detail = 1;
        } else {
            int speed = EstimateProcessorSpeed();
            if (speed == 0)
                detail = 5;
            else if (speed <= 166)
                detail = 1;
            else if (speed <= 233)
                detail = 3;
            else
                detail = 5;
        }
        if (g_direct3D)
            ++detail;
        g_applicationDetailHandler(detail);
    }
    dialog.starting = FALSE;
    g_applicationStartupHandler();
    UpdateModelessDialogs();
    UpdateModelessDialogs();
    g_forceCompatibilityDisplay = FALSE;
    UpdateWindow(g_mainWindow);

    TIMECAPS capabilities;
    if (timeGetDevCaps(&capabilities, sizeof(capabilities)) != TIMERR_NOERROR) {
        g_app.m_pMainWnd->Detach();
        g_app.m_pMainWnd->DestroyWindow();
        g_mainWindow = NULL;
        return FALSE;
    }
    g_applicationTimerPeriod = min(max(capabilities.wPeriodMin, 50), capabilities.wPeriodMax);
    if (g_applicationTimerPeriod != 50) {
        g_app.m_pMainWnd->Detach();
        g_app.m_pMainWnd->DestroyWindow();
        g_mainWindow = NULL;
        return FALSE;
    }
    timeBeginPeriod(50);
    g_applicationTimerId = timeSetEvent(g_applicationTimerPeriod, 20,
        ApplicationTimerCallback, 0, TIME_PERIODIC);
    PostMessageA(g_mainWindow, WM_USER + 107, 0, 0);
    return TRUE;
}
