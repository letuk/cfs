#include "module_api.h"
#include "memory/memory.h"
#include "application/application_platform.h"

// Reconstruction-only storage in the gap before g_dialogDepth.
// The role of the zero-filled range [0x0041c9e4, 0x0041c9e8) is unknown.
BYTE reserved41c9e4[4] = {0};

// Reconstruction-only typed wrapper for the module-discard role of 0x00408cd0.
inline void DiscardModuleRecord(ModuleRecord* module)
{
    ApplicationNotification((DWORD)module);
}

// Original: COMBATFS.EXE 0x0040f3f0
// FUNCTION: COMBATFS 0x0040f3f0
ULONG LoadApiModule(FS6LINK** linkage, char* name, FILETYPE type)
{
    if (FileExists(name, type) != 0)
        return -1;
    char* path;
    if (AllocateTypedFilePath(&path, name, type) == -1)
        return -1;
    if (!FindModuleByName(path)) {
        if (!RegisterModuleFile(path, TRUE)) {
            FreeMemory((void**)&path);
            return -1;
        }
        // Registration loads the library; acquisition below takes the first
        // reference and runs the module initializer.
        FindModuleByName(path)->references = 0;
    }
    *linkage = AcquireModuleByName(path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040f490
// FUNCTION: COMBATFS 0x0040f490
ULONG UnloadApiModule(FS6LINK** linkage)
{
    ModuleRecord* module = FindModuleByLinkage(*linkage);
    ReleaseModuleByLinkage(*linkage);
    DiscardModuleRecord(module);
    *linkage = NULL;
    return 0;
}

// Original: COMBATFS.EXE 0x0040f4c0
// FUNCTION: COMBATFS 0x0040f4c0
ULONG IncrementApiModuleReferences(FS6LINK** linkage)
{
    ModuleRecord* module = FindModuleByLinkage(*linkage);
    if (module) {
        ++module->references;
        return 0;
    }
    return -1;
}
