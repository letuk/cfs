#include <windows.h>

// Original: BGL_EDIT.DLL 0x206a1000
// FUNCTION: BGL_EDIT 0x206a1000
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(instance);
        break;
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
