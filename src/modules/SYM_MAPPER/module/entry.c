#include <windows.h>

// Original: SYM_MAPPER.DLL 0x20a91000
// FUNCTION: SYM_MAPPER 0x20a91000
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
