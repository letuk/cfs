// Entry point of all gauge modules.

// Original: BF109e.gau 0x20b01000
// Original: FW190a.gau 0x20cb1000
// Original: P47d.gau 0x20ec1000
// Original: P51d.gau 0x20fc1000
// FUNCTION: BF109E 0x20b01000
// FUNCTION: FW190A 0x20cb1000
// FUNCTION: P47D 0x20ec1000
// FUNCTION: P51D 0x20fc1000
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
