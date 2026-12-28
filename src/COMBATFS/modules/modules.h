#ifndef COMBATFS_MODULES_H
#define COMBATFS_MODULES_H

#include <windows.h>
#include "memory/record_array.h"

#include <fs6/fs6link.h>

#ifdef __cplusplus
extern "C" {
#endif

// Retail registry entries are 20-byte C records accessed through RecordArray.
typedef struct ModuleRecord ModuleRecord;
struct ModuleRecord
{
    char* name;
    int moduleId;
    HMODULE handle;
    FS6LINK* linkage;
    int references;
};

extern RecordArray g_modules;
extern FS6LINK** g_moduleInitializationOrder;
extern int g_moduleInitializationCount;
extern ModuleImport g_builtinImports[3];

ModuleRecord* FindModuleByName(const char* name);
ModuleRecord* FindModuleById(int moduleId);
ModuleRecord* FindModuleByLinkage(FS6LINK* linkage);
FS6LINK* AcquireModuleByName(const char* name);
FS6LINK* AcquireModuleById(int moduleId);
void ReleaseModuleById(int moduleId);
void ReleaseModuleByLinkage(FS6LINK* linkage);
BOOL RegisterModuleFile(const char* name, BOOL keepLoaded);
void DiscardModuleRecord(ModuleRecord* module);
FS6LINK* AcquireModule(ModuleRecord* module);
void ReleaseModule(ModuleRecord* module);
void BindModuleImports(ModuleRecord* module);
void ReleaseModuleImports(ModuleRecord* module);
void UnloadAllModules();
void InitializePrioritizedModules();
void DeinitializePrioritizedModules();
void BuildModuleInitializationOrder();
void* CollectPrioritizedModule(void* entry, void* context);
void* BindLoadedModuleImports(void* entry, void* context);
void* UnloadModuleRecord(void* entry, void* context);
void* InitializeRemainingModule(void* entry, void* context);
void* DeinitializeUnprioritizedModule(void* entry, void* context);
void ScanModuleDirectory(const char* directory, const char* pattern, BOOL keepLoaded);
void LoadAutoInitModules();
void BindBuiltinImports();
void InitializeModuleRuntime();
void DiscoverApplicationModules();
// Retail 0x00408ce0; body reconstructed, internal FS6API table still missing.
void RegisterBuiltinApiModule();

#ifdef __cplusplus
}
#endif

#endif
