#ifndef COMBATFS_RESOURCES_H
#define COMBATFS_RESOURCES_H

#include <windows.h>
#include "memory/record_array.h"
#include "modules/modules.h"

#ifdef __cplusplus
extern "C" {
#endif

// Implements the resource_string_get/resource_string_get_alloc and unregister
// services identified by the shipped FrontUI.pdb FS6API field types.
extern RecordArray g_resourceModules;

ULONG RegisterResourceFile(const char* name, HMODULE* result);
ULONG RegisterModuleResources(FS6LINK* linkage, HMODULE* result);
ULONG UnregisterResourceModule(HMODULE module);
ULONG LoadResourceString(UINT id, char* destination, ULONG capacity);
ULONG LoadResourceStringAllocated(UINT id, char** destination);
void* VisitResourceModules(void* context, RecordCallback callback);
void ReleaseResourceRegistry();

#ifdef __cplusplus
}
#endif

#endif
