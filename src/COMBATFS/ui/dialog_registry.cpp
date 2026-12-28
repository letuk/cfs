#include "dialog_registry.h"

// Original: COMBATFS.EXE 0x0041c000 (static data)
// GLOBAL: COMBATFS 0x0041c000
RecordArray g_dialogDefinitions = {0, 0, 32, sizeof(RegisteredDialog), 0, FALSE, NULL};

// Original: COMBATFS.EXE 0x0040b150
// FUNCTION: COMBATFS 0x0040b150
void RegisterDialogDefinitions(int moduleId, DLGTBL* definitions)
{
    for (int index = 0; definitions[index].DialogID; ++index) {
        RegisteredDialog* entry = (RegisteredDialog*)AppendRecord(&g_dialogDefinitions);
        entry->moduleId = moduleId;
        entry->index = index;
        entry->id = definitions[index].DialogID;
        entry->flags = definitions[index].DialogFlags;
    }
}

// API stub for adding a page to a dialog; this build never adds pages. The
// retail linker folded the identical two-argument "return 0" body into
// TranslateApplicationAccelerator. The PDB maps the shared body to this stub.
// Original: COMBATFS.EXE 0x0040e2d0
// FUNCTION: COMBATFS 0x0040e2d0
ULONG AddDialogPage(int dialog, int page)
{
    return 0;
}
