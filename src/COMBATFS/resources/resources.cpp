#include "resources.h"
#include "application/application_state.h"
#include "memory/memory.h"
#include "strings.h"
#include "files/paths.h"
#include <string.h>

// Initialized DWORD between the tooltip class string and resource registry.
// No direct references were found. Its purpose and original type are unknown.
// GLOBAL: COMBATFS 0x0041c508
DWORD g_unidentifiedResourceData = 1;

// Original: COMBATFS.EXE 0x0041c510 (static data)
// GLOBAL: COMBATFS 0x0041c510
RecordArray g_resourceModules = {0, 0, 32, sizeof(HMODULE), 0, FALSE, NULL};

// Reconstructed callback context; stack layout verified at 0x00410cd0.
struct ResourceStringRequest
{
    UINT id;
    char* destination;
    ULONG capacity;
};

// Original: COMBATFS.EXE 0x00410b60
// FUNCTION: COMBATFS 0x00410b60
ULONG RegisterResourceFile(const char* name, HMODULE* result)
{
    strcpy(g_sharedText, g_executableDirectory);
    LoadResourceString(0x9052, g_sharedText + StringLength(g_sharedText),
                       MAX_PATH - StringLength(g_sharedText));
    BuildFilePath(g_sharedText, NULL, g_sharedText, name);
    strcat(g_sharedText, ".fll");
    HMODULE* entry = (HMODULE*)AppendRecord(&g_resourceModules);
    *entry = LoadLibraryA(g_sharedText);
    if (!*entry) {
        RemoveRecord(&g_resourceModules, entry);
        *result = NULL;
        return -1;
    }
    *result = *entry;
    return 0;
}

// Original: COMBATFS.EXE 0x00410c40
// FUNCTION: COMBATFS 0x00410c40
ULONG RegisterModuleResources(FS6LINK* linkage, HMODULE* result)
{
    ModuleRecord* module = FindModuleByLinkage(linkage);
    if (!module) {
        *result = NULL;
        return -1;
    }
    if (module->references == 0) {
        *result = NULL;
        return -1;
    }
    HMODULE* entry = (HMODULE*)AppendRecord(&g_resourceModules);
    *result = *entry = module->handle;
    return 0;
}

// Original: COMBATFS.EXE 0x00410ca0
// FUNCTION: COMBATFS 0x00410ca0
ULONG UnregisterResourceModule(HMODULE module)
{
    void* entry = FindRecord(&g_resourceModules, 0, &module, sizeof(module), FALSE);
    if (!entry)
        return (ULONG)-1;
    RemoveRecord(&g_resourceModules, entry);
    return 0;
}

// Original: COMBATFS.EXE 0x00410db0
// FUNCTION: COMBATFS 0x00410db0
void* FindResourceString(void* entry, void* context)
{
    ResourceStringRequest* request = (ResourceStringRequest*)context;
    // The verified table callback transports an opaque machine-word result.
    // This particular callback uses that result for LoadStringA's byte count.
    return (void*)LoadStringA(*(HMODULE*)entry, request->id, request->destination,
                             request->capacity);
}

// Original: COMBATFS.EXE 0x00410cd0
// FUNCTION: COMBATFS 0x00410cd0
ULONG LoadResourceString(UINT id, char* destination, ULONG capacity)
{
    ResourceStringRequest request = {id, destination, capacity};
    ULONG length = (ULONG)VisitRecordsReverse(&g_resourceModules, &request, FindResourceString);
    if (length == 0)
        length = LoadStringA(g_languageModule, id, destination, capacity);
    return length;
}

// Original: COMBATFS.EXE 0x00410d20
// FUNCTION: COMBATFS 0x00410d20
ULONG LoadResourceStringAllocated(UINT id, char** destination)
{
    char text[1024];
    *destination = NULL;
    ULONG length = LoadResourceString(id, text, sizeof(text));
    if (length) {
        AllocateMemory(1, length + 1, (void**)destination, FALSE);
        CopyString(*destination, text);
    }
    return length;
}

// Original: COMBATFS.EXE 0x00410d80
// FUNCTION: COMBATFS 0x00410d80
void* VisitResourceModules(void* context, RecordCallback callback)
{
    return VisitRecordsReverse(&g_resourceModules, context, callback);
}

// Original: COMBATFS.EXE 0x00410da0
// FUNCTION: COMBATFS 0x00410da0
void ReleaseResourceRegistry()
{
    // Entries contain handles only. The retail registry does not FreeLibrary.
    ReleaseRecordArray(&g_resourceModules);
}
