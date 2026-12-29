#include <windows.h>

// Original: UTIL.DLL 0x20aa1000
// FUNCTION: UTIL 0x20aa1000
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
