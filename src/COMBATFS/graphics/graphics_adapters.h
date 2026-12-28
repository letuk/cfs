#ifndef COMBATFS_GRAPHICS_ADAPTERS_H
#define COMBATFS_GRAPHICS_ADAPTERS_H

#include "directdraw_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int g_displayMonitorCount;
int GetDisplayMonitorCount();
void EnumerateDrawAdapters(LPDDENUMCALLBACKA callback, void* context);
void ComposeDrawAdapterName(char* destination, const char* description, const char* name);
BOOL IsNativeDrawAdapter(GUID* guid, const char* description, const char* name);
DWORD CreateSelectedDrawAdapter(const char* name, IDirectDraw** output);

// Reconstructed callback contexts; stack sizes and all accessed fields are
// verified in enumeration and creation call sites. Names are inferred.
typedef struct DrawAdapterVisit DrawAdapterVisit;
struct DrawAdapterVisit
{
    LPDDENUMCALLBACKA callback;
    void* context;
};

typedef struct DrawAdapterSelection DrawAdapterSelection;
struct DrawAdapterSelection
{
    HRESULT status;
    char name[128];
    IDirectDraw** output;
    DWORD flags;
};

BOOL CALLBACK VisitExtendedDrawAdapter(GUID* guid, LPSTR description, LPSTR name,
                                       void* context, HMONITOR monitor);
BOOL CALLBACK VisitLegacyDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context);
BOOL CALLBACK CreateMatchingDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context);

#ifdef __cplusplus
}
#endif

#endif
