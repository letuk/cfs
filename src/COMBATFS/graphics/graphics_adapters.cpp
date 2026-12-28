#include "graphics_adapters.h"
#include <stddef.h>

// GLOBAL: COMBATFS 0x004191b0
extern "C" const IID IID_IDirectDraw4;

// GLOBAL: COMBATFS 0x0041c624
int g_displayMonitorCount = -1;

typedef char VerifyDeviceIdentifier[
    sizeof(DDDEVICEIDENTIFIER) == 0x428 && offsetof(DDDEVICEIDENTIFIER, szDescription) == 512 &&
    offsetof(DDDEVICEIDENTIFIER, liDriverVersion) == 1024 &&
    offsetof(DDDEVICEIDENTIFIER, guidDeviceIdentifier) == 1048 ? 1 : -1];
typedef char VerifyAdapterSelection[
    sizeof(DrawAdapterSelection) == 0x8c && offsetof(DrawAdapterSelection, output) == 0x84 &&
    offsetof(DrawAdapterSelection, flags) == 0x88 ? 1 : -1];

// Original: COMBATFS.EXE 0x00414c40
// FUNCTION: COMBATFS 0x00414c40
int GetDisplayMonitorCount()
{
    if (g_displayMonitorCount)
        g_displayMonitorCount = GetSystemMetrics(80); // SM_CMONITORS, absent from the VC5 header.
    return g_displayMonitorCount;
}

// Original: COMBATFS.EXE 0x00414c60
// FUNCTION: COMBATFS 0x00414c60
BOOL CALLBACK VisitExtendedDrawAdapter(GUID* guid, LPSTR description, LPSTR name,
                                       void* context, HMONITOR monitor)
{
    DDDEVICEIDENTIFIER identifier;
    if (!guid && GetDisplayMonitorCount() <= 1) {
        IDirectDraw* draw;
        if (DirectDrawCreate(NULL, &draw, NULL) == S_OK) {
            IDirectDraw4* draw4;
            if (draw->QueryInterface(IID_IDirectDraw4, (void**)&draw4) == S_OK) {
                ZeroMemory(&identifier, sizeof(identifier));
                draw4->GetDeviceIdentifier(&identifier, 0);
                draw4->Release();
                if (*identifier.szDescription)
                    description = identifier.szDescription;
            }
            draw->Release();
        }
    }
    DrawAdapterVisit* visit = (DrawAdapterVisit*)context;
    return visit->callback(guid, description, name, visit->context);
}

// Original: COMBATFS.EXE 0x00414d20
// FUNCTION: COMBATFS 0x00414d20
BOOL CALLBACK VisitLegacyDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context)
{
    return VisitExtendedDrawAdapter(guid, description, name, context, NULL);
}

// Original: COMBATFS.EXE 0x00414d40
// FUNCTION: COMBATFS 0x00414d40
void EnumerateDrawAdapters(LPDDENUMCALLBACKA callback, void* context)
{
    typedef HRESULT (WINAPI* EnumerateExProc)(LPDDENUMCALLBACKEXA, void*, DWORD);
    EnumerateExProc enumerate = (EnumerateExProc)GetProcAddress(
        GetModuleHandleA("DDRAW"), "DirectDrawEnumerateExA");
    DrawAdapterVisit visit;
    if (enumerate) {
        visit.callback = callback;
        visit.context = context;
        enumerate(VisitExtendedDrawAdapter, &visit, 7);
        return;
    }
    visit.callback = callback;
    visit.context = context;
    DirectDrawEnumerateA(VisitLegacyDrawAdapter, &visit);
}

// Original: COMBATFS.EXE 0x00414db0
// FUNCTION: COMBATFS 0x00414db0
void ComposeDrawAdapterName(char* destination, const char* description, const char* name)
{
    if (name[0] == '\\' && name[1] == '\\' && name[2] == '.') {
        wsprintfA(destination, "%s (%s)", description, name);
        return;
    }
    lstrcpyA(destination, description);
}

// Original: COMBATFS.EXE 0x00414e00
// FUNCTION: COMBATFS 0x00414e00
BOOL IsNativeDrawAdapter(GUID* guid, const char* description, const char* name)
{
    if (guid) {
        if (lstrcmpiA(name, "display") != 0 &&
            !(name[0] == '\\' && name[1] == '\\' && name[2] == '.'))
            return FALSE;
    }
    return TRUE;
}

// Original: COMBATFS.EXE 0x00414e40
// FUNCTION: COMBATFS 0x00414e40
BOOL CALLBACK CreateMatchingDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context)
{
    char displayName[128];
    DrawAdapterSelection* selection = (DrawAdapterSelection*)context;
    ComposeDrawAdapterName(displayName, description, name);
    if (lstrcmpiA(selection->name, name) == 0 ||
        lstrcmpiA(selection->name, displayName) == 0) {
        selection->status = DirectDrawCreate(guid, selection->output, NULL);
        if (selection->status == S_OK) {
            if (!guid) {
                selection->flags |= 3;
                return FALSE;
            }
            if (IsNativeDrawAdapter(guid, description, name)) {
                selection->flags |= 1;
                return FALSE;
            }
            selection->flags |= 4;
            return FALSE;
        }
    }
    return TRUE;
}

// Original: COMBATFS.EXE 0x00414f20
// FUNCTION: COMBATFS 0x00414f20
DWORD CreateSelectedDrawAdapter(const char* name, IDirectDraw** output)
{
    DWORD flags = 0;
    if (!output)
        return 0;
    *output = NULL;
    if (name && *name) {
        DrawAdapterSelection selection;
        selection.output = output;
        selection.flags = 0;
        selection.status = E_FAIL;
        lstrcpyA(selection.name, name);
        EnumerateDrawAdapters(CreateMatchingDrawAdapter, &selection);
        flags = selection.flags;
    } else if (DirectDrawCreate(NULL, output, NULL) == S_OK) {
        flags = 3;
    }
    return flags;
}
