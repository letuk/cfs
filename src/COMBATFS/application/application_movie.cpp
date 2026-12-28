#include "application_movie.h"
#include "application_state.h"
#include "installation_media.h"
#include "events.h"
#include "graphics/display.h"
#include "files/files.h"
#include "files/paths.h"
#include "graphics/graphics_capabilities.h"
#include <vfw.h>

// VFW's SDK declaration is cdecl, unlike the project's default /Gz. The retail
// indirect call removes all four arguments in the caller, matching VFWAPIV.
typedef HWND (VFWAPIV *MciWindowCreate)(HWND, HINSTANCE, DWORD, LPCSTR);

// Original: COMBATFS.EXE 0x00402480
// FUNCTION: COMBATFS 0x00402480
BOOL PlayOpeningMovie()
{
    WritePrivateProfileStringA("MAIN", "ShowLogo", "0", g_profilePath);
    char file[MAX_PATH];
    BuildFilePath(file, g_executableDirectory, NULL, "opening.avi");
    if (FileExists(file, TYPE_NONE) != 0) {
        file[0] = '\0';
        BuildFilePath(file, GetInstalledFromDirectory(), NULL, "opening.avi");
        if (FileExists(file, TYPE_NONE) != 0)
            return FALSE;
    }

    RECT rectangle;
    int width, height, bits;
    HMODULE library = LoadLibraryA("MSVFW32.DLL");
    MciWindowCreate create;
    if (library)
        create = (MciWindowCreate)GetProcAddress(library, "MCIWndCreateA");
    // Retail checks the DLL handle, not the returned entry pointer.
    if (library) {
        DWORD style = (g_fullscreenMode ? WS_CHILD : WS_POPUP) |
            WS_BORDER | MCIWNDF_NOPLAYBAR | MCIWNDF_NOMENU;
        HWND movie = create(g_mainWindow, g_instance, style, file);
        if (movie) {
            GetGraphicsDisplayMode(&width, &height, &bits);
            GetAsyncKeyState(VK_ESCAPE);
            GetAsyncKeyState(VK_LBUTTON);
            SetWindowLongA(movie, GWL_EXSTYLE, GetWindowLongA(movie, GWL_EXSTYLE) | WS_EX_TOOLWINDOW);
            GetWindowRect(movie, &rectangle);
            MoveWindow(movie, (width - rectangle.right + rectangle.left) / 2,
                (height - rectangle.bottom + rectangle.top) / 2,
                rectangle.right - rectangle.left, rectangle.bottom - rectangle.top, TRUE);
            ShowWindow(movie, SW_SHOW);

            MSG message;
            if (SendMessageA(movie, MCI_PLAY, 0, 0) == 0) {
                while (SendMessageA(movie, MCIWNDM_GETMODEA, 0, 0) != MCI_MODE_STOP) {
                    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
                        TranslateMessage(&message);
                        DispatchMessageA(&message);
                    }
                    if (GetAsyncKeyState(VK_ESCAPE) || GetAsyncKeyState(VK_LBUTTON))
                        break;
                    Sleep(250);
                }
                SendMessageA(movie, MCI_STOP, 0, 0);
            }
            while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
                TranslateMessage(&message);
                DispatchMessageA(&message);
            }
            // These queries are present in retail, but their results do not
            // affect the following close. Their original purpose is unknown.
            DWORD foregroundProcess;
            GetWindowThreadProcessId(GetForegroundWindow(), &foregroundProcess);
            GetCurrentProcessId();
            SendMessageA(movie, WM_CLOSE, 0, 0);
            WritePrivateProfileStringA("MAIN", "ShowLogo", "1", g_profilePath);
        }
    }
    if (library)
        FreeLibrary(library);
    return FALSE;
}
