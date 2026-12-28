#ifndef COMBATFS_DIALOG_REGISTRY_H
#define COMBATFS_DIALOG_REGISTRY_H

#include "modules/modules.h"

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed 16-byte dialog registry record. Module ID, source-table index
// and flags allow the dialog dispatcher to recover the original callback.
typedef struct RegisteredDialog RegisteredDialog;
struct RegisteredDialog
{
    int id;
    int moduleId;
    int index;
    int flags;
};

extern RecordArray g_dialogDefinitions;
void RegisterDialogDefinitions(int moduleId, DLGTBL* definitions);

// Verified two-pointer C record; definition ownership remains in the registry.
typedef struct ActiveDialog ActiveDialog;
struct ActiveDialog
{
    RegisteredDialog* definition;
    HWND window;
};

extern RecordArray g_activeDialogs;

// RegisteredDialog::flags bits (names inferred from their use).
enum
{
    DIALOG_PAGES = 0x2,     // DialogInit returns a NULL-terminated HWND list
    DIALOG_MODELESS = 0x4,  // registered in g_activeDialogs, no nested loop
    DIALOG_KEEP_PALETTE = 0x8
};

// Modal dialogs currently running nested message loops, innermost last.
// window holds the HWND list instead for DIALOG_PAGES definitions.
typedef struct DialogStackEntry DialogStackEntry;
struct DialogStackEntry
{
    RegisteredDialog* definition;
    HWND window;
};

extern int g_dialogDepth;
extern DialogStackEntry g_dialogStack[25];
ULONG ShowDialog(int dialogId, void* parameter);
ULONG ShowModelessDialog(int dialogId, void* parameter);
BOOL ProcessModelessDialogMessage(MSG* message);
void UpdateModelessDialogs();
void ReleaseDialogRegistry();
ULONG AddDialogPage(int dialog, int page);
void* ProcessActiveDialogMessage(void* record, void* context);
void* UpdateActiveDialog(void* record, void* context);
BOOL ProcessDialogWindowList(MSG* message, HWND* windows, HACCEL accelerators);

#ifdef __cplusplus
}
#endif

#endif
