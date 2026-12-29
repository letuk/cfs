#include <windows.h>

// Original: BOOSTER.DLL 0x206c1000
// FUNCTION: BOOSTER 0x206c1000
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
