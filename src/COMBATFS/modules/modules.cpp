#include "modules.h"
#include "builtin_api.h"
#include "ui/dialog_registry.h"
#include "memory/memory.h"
#include "resources/strings.h"
#include <string.h>
#include "application/application_state.h"
#include "files/paths.h"

// Original: COMBATFS.EXE 0x0041c9d8 (static data)
// GLOBAL: COMBATFS 0x0041c9d8
int g_moduleInitializationCount;

// Original: COMBATFS.EXE 0x00408a90
// FUNCTION: COMBATFS 0x00408a90
void InitializeModuleRuntime()
{
    BindBuiltinImports();
    LoadAutoInitModules();
    VisitRecords(&g_modules, NULL, BindLoadedModuleImports);
    InitializePrioritizedModules();
    VisitRecords(&g_modules, NULL, InitializeRemainingModule);
}

// Original: COMBATFS.EXE 0x00408ad0
// FUNCTION: COMBATFS 0x00408ad0
void UnloadAllModules()
{
    VisitRecords(&g_modules, NULL, DeinitializeUnprioritizedModule);
    DeinitializePrioritizedModules();
    VisitRecords(&g_modules, NULL, UnloadModuleRecord);
    ReleaseRecordArray(&g_modules);
}

// Original: COMBATFS.EXE 0x00408b10
// FUNCTION: COMBATFS 0x00408b10
ModuleRecord* FindModuleByName(const char* name)
{
    return (ModuleRecord*)FindRecord(&g_modules, 0, &name, StringLength(name) + 1, TRUE);
}

// Original: COMBATFS.EXE 0x00408b40
// FUNCTION: COMBATFS 0x00408b40
ModuleRecord* FindModuleById(int moduleId)
{
    return (ModuleRecord*)FindRecord(&g_modules, 4, &moduleId, sizeof(moduleId), FALSE);
}

// Original: COMBATFS.EXE 0x00408b60
// FUNCTION: COMBATFS 0x00408b60
ModuleRecord* FindModuleByLinkage(FS6LINK* linkage)
{
    return (ModuleRecord*)FindRecord(&g_modules, 12, &linkage, sizeof(linkage), FALSE);
}

// Original: COMBATFS.EXE 0x00408b80
// FUNCTION: COMBATFS 0x00408b80
FS6LINK* AcquireModuleByName(const char* name)
{
    return AcquireModule(FindModuleByName(name));
}

// Original: COMBATFS.EXE 0x00408ba0
// FUNCTION: COMBATFS 0x00408ba0
FS6LINK* AcquireModuleById(int moduleId)
{
    return AcquireModule(FindModuleById(moduleId));
}

// Original: COMBATFS.EXE 0x00408bc0
// FUNCTION: COMBATFS 0x00408bc0
void ReleaseModuleById(int moduleId)
{
    ReleaseModule(FindModuleById(moduleId));
}

// Original: COMBATFS.EXE 0x00408be0
// FUNCTION: COMBATFS 0x00408be0
void ReleaseModuleByLinkage(FS6LINK* linkage)
{
    ReleaseModule(FindModuleByLinkage(linkage));
}

// Original: COMBATFS.EXE 0x00408c00
// FUNCTION: COMBATFS 0x00408c00
BOOL RegisterModuleFile(const char* name, BOOL keepLoaded)
{
    if (!FindModuleByName(name)) {
        HMODULE handle = LoadLibraryA(name);
        if (handle) {
            FS6LINK* linkage = (FS6LINK*)GetProcAddress(handle, "Linkage");
            if (!linkage) {
                FreeLibrary(handle);
                return FALSE;
            }
            ModuleRecord* module = (ModuleRecord*)AppendRecord(&g_modules);
            module->name = DuplicateString(name);
            module->handle = NULL;
            module->linkage = NULL;
            module->references = 0;
            module->moduleId = linkage->ModuleID;
            if (linkage->DialogTable)
                RegisterDialogDefinitions(linkage->ModuleID, linkage->DialogTable);
            if (keepLoaded) {
                module->handle = handle;
                module->linkage = linkage;
                ++module->references;
                return TRUE;
            }
            FreeLibrary(handle);
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

// Original: COMBATFS.EXE 0x00408ce0
// FUNCTION: COMBATFS 0x00408ce0
void RegisterBuiltinApiModule()
{
    ModuleRecord* module = (ModuleRecord*)AppendRecord(&g_modules);
    module->name = DuplicateString("FS6API - Internal");
    module->handle = NULL;
    module->moduleId = g_builtinApi.ModuleID;
    // FS6API is the verified C module-interface extension of FS6LINK. The
    // header checks every common field and the end of the six-word prefix.
    module->linkage = (FS6LINK*)&g_builtinApi;
    module->references = 1;
}

// Original: COMBATFS.EXE 0x00408d20
// FUNCTION: COMBATFS 0x00408d20
void ScanModuleDirectory(const char* directory, const char* pattern, BOOL keepLoaded)
{
    WIN32_FIND_DATAA file;
    BuildFilePath(g_sharedText, NULL, directory, pattern);
    HANDLE search = FindFirstFileA(g_sharedText, &file);
    if (search != INVALID_HANDLE_VALUE) {
        BOOL finished = FALSE;
        do {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                BuildFilePath(g_sharedText, NULL, directory, file.cFileName);
                RegisterModuleFile(g_sharedText, keepLoaded);
            }
            finished = !FindNextFileA(search, &file);
        } while (!finished);
        FindClose(search);
    }
}

// Original: COMBATFS.EXE 0x00409220
// FUNCTION: COMBATFS 0x00409220
void BindBuiltinImports()
{
    // Retail checks the table pointer before walking it.
    ModuleImport* import = g_builtinImports;
    if (import) {
        for (int index = 0; import[index].moduleId; ++index)
            import[index].linkage = AcquireModuleById(import[index].moduleId);
    }
}

// Original: COMBATFS.EXE 0x004090f0
// FUNCTION: COMBATFS 0x004090f0
FS6LINK* AcquireModule(ModuleRecord* module)
{
    if (!module)
        return NULL;
    if (module->references == 0) {
        module->references = 1;
        if (!module->handle)
            module->handle = LoadLibraryA(module->name);
        module->linkage = (FS6LINK*)GetProcAddress(module->handle, "Linkage");
        BindModuleImports(module);
        if (module->linkage->ModuleInit) {
            module->linkage->ModuleInit();
            module->linkage->ModuleInit = NULL;
            return module->linkage;
        }
    }
    else
        ++module->references;
    return module->linkage;
}

// Original: COMBATFS.EXE 0x00409160
// FUNCTION: COMBATFS 0x00409160
void ReleaseModule(ModuleRecord* module)
{
    if (module && --module->references == 0) {
        if (module->linkage->ModuleDeinit)
            module->linkage->ModuleDeinit();
        ReleaseModuleImports(module);
        FreeLibrary(module->handle);
        module->handle = NULL;
        module->linkage = NULL;
    }
}

// Original: COMBATFS.EXE 0x004091a0
// FUNCTION: COMBATFS 0x004091a0
void BindModuleImports(ModuleRecord* module)
{
    ModuleImport* imports = (ModuleImport*)GetProcAddress(module->handle, "ImportTable");
    if (!imports)
        return;
    for (unsigned index = 0; imports[index].moduleId; ++index) {
        imports[index].linkage = AcquireModuleById(imports[index].moduleId);
    }
}

// Original: COMBATFS.EXE 0x004091e0
// FUNCTION: COMBATFS 0x004091e0
void ReleaseModuleImports(ModuleRecord* module)
{
    ModuleImport* imports = (ModuleImport*)GetProcAddress(module->handle, "ImportTable");
    if (!imports)
        return;
    for (unsigned index = 0; imports[index].moduleId; ++index)
        ReleaseModuleById(imports[index].moduleId);
}

// Original: COMBATFS.EXE 0x00408dc0
// FUNCTION: COMBATFS 0x00408dc0
void InitializePrioritizedModules()
{
    BuildModuleInitializationOrder();
    for (int index = 0; index < g_moduleInitializationCount; ++index) {
        ModuleRecord* module = FindModuleByLinkage(g_moduleInitializationOrder[index]);
        if (module->linkage && module->linkage->ModuleInit) {
            module->linkage->ModuleInit();
            module->linkage->ModuleInit = NULL;
        }
    }
}

// Original: COMBATFS.EXE 0x00408e10
// FUNCTION: COMBATFS 0x00408e10
void DeinitializePrioritizedModules()
{
    for (int index = g_moduleInitializationCount; index != 0; --index) {
        ModuleRecord* module = FindModuleByLinkage(g_moduleInitializationOrder[index - 1]);
        if (module->linkage && module->linkage->ModuleDeinit) {
            module->linkage->ModuleDeinit();
            module->linkage->ModuleDeinit = NULL;
        }
    }
    FreeMemory((void**)&g_moduleInitializationOrder);
}

// Original: COMBATFS.EXE 0x00408e60
// FUNCTION: COMBATFS 0x00408e60
void BuildModuleInitializationOrder()
{
    AllocateMemory(1, g_modules.count * sizeof(FS6LINK*),
                   (void**)&g_moduleInitializationOrder, TRUE);
    g_moduleInitializationCount = 0;
    VisitRecords(&g_modules, g_moduleInitializationOrder, CollectPrioritizedModule);
}

// Original: COMBATFS.EXE 0x00408ea0
// FUNCTION: COMBATFS 0x00408ea0
void* CollectPrioritizedModule(void* entry, void* context)
{
    ModuleRecord* module = (ModuleRecord*)entry;
    if (module->linkage && module->linkage->ModulePriority) {
        FS6LINK** order = (FS6LINK**)context;
        ++g_moduleInitializationCount;
        int index = 0;
        while (order[index]) {
            if (module->linkage->ModulePriority > order[index]->ModulePriority) {
                memmove(order + index + 1, order + index,
                        (g_moduleInitializationCount - index - 1) * sizeof(FS6LINK*));
                order[index] = module->linkage;
                return NULL;
            }
            ++index;
        }
        order[index] = module->linkage;
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x00408f40
// FUNCTION: COMBATFS 0x00408f40
void* BindLoadedModuleImports(void* entry, void* context)
{
    ModuleRecord* module = (ModuleRecord*)entry;
    if (module->handle) {
        ModuleImport* imports = (ModuleImport*)GetProcAddress(module->handle, "ImportTable");
        if (imports) {
            for (unsigned index = 0; imports[index].moduleId; ++index) {
                ModuleRecord* dependency = FindModuleById(imports[index].moduleId);
                if (dependency)
                    imports[index].linkage = dependency->linkage;
            }
        }
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x00408f90
// FUNCTION: COMBATFS 0x00408f90
void* UnloadModuleRecord(void* entry, void* context)
{
    ModuleRecord* module = (ModuleRecord*)entry;
    if (module->handle) {
        if (module->linkage->ModuleDeinit)
            module->linkage->ModuleDeinit();
        FreeLibrary(module->handle);
    }
    FreeMemory((void**)&module->name);
    return NULL;
}

// Original: COMBATFS.EXE 0x00408fc0
// FUNCTION: COMBATFS 0x00408fc0
void* InitializeRemainingModule(void* entry, void* context)
{
    ModuleRecord* module = (ModuleRecord*)entry;
    if (module->handle && module->linkage->ModuleInit) {
        module->linkage->ModuleInit();
        module->linkage->ModuleInit = NULL;
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x00408ff0
// FUNCTION: COMBATFS 0x00408ff0
void* DeinitializeUnprioritizedModule(void* entry, void* context)
{
    ModuleRecord* module = (ModuleRecord*)entry;
    if (module->handle && module->linkage->ModulePriority == 0 && module->linkage->ModuleDeinit) {
        module->linkage->ModuleDeinit();
        module->linkage->ModuleDeinit = NULL;
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x00409020
// FUNCTION: COMBATFS 0x00409020
void LoadAutoInitModules()
{
    char* section;
    DWORD capacity = 0;
    BOOL complete = FALSE;
    DWORD length;
    do {
        capacity += 1024;
        AllocateMemory(1, capacity, (void**)&section, FALSE);
        length = GetPrivateProfileSectionA("AutoInitModules", section, capacity, g_profilePath);
        if (length == capacity - 2)
            FreeMemory((void**)&section);
        else
            complete = TRUE;
    } while (!complete);
    if (length) {
        char* entry = section;
        while (*entry) {
            strupr(entry);
            if (memcmp(entry, "MODULE", 6) == 0) {
                char character;
                while ((character = *entry++) != '\0') {
                    if (character == '=') {
                        RegisterModuleFile(entry, TRUE);
                        break;
                    }
                }
            }
            entry += strlen(entry) + 1;
        }
    }
    FreeMemory((void**)&section);
}
