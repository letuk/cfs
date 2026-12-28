#include "modules.h"
#include "resources/resources.h"
#include "files/paths.h"
#include "application/application_state.h"

// Original: COMBATFS.EXE 0x0041bc10 (static data)
// GLOBAL: COMBATFS 0x0041bc10
RecordArray g_modules = {0, 0, 32, sizeof(ModuleRecord), 0, FALSE, NULL};

// Registers the application's own service table, then the add-on modules from
// the module directory, SIMSUI.DLL and the secondary module directory.
// Original: COMBATFS.EXE 0x00408a00
// FUNCTION: COMBATFS 0x00408a00
void DiscoverApplicationModules()
{
    char directory[MAX_PATH];
    RegisterBuiltinApiModule();
    LoadResourceString(0x9050, directory, MAX_PATH - 1);
    ScanModuleDirectory(directory, "*.DLL", TRUE);
    BuildFilePath(directory, NULL, g_executableDirectory, "SIMSUI.DLL");
    RegisterModuleFile(directory, FALSE);
    AcquireModuleByName(directory);
    LoadResourceString(0x9052, directory, MAX_PATH - 1);
    ScanModuleDirectory(directory, "*.DLL", FALSE);
}
