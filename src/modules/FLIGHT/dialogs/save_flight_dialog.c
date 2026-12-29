#include "dialogs/dialogs.h"

// Text buffer with the status that the dialog module reports for the control.
typedef struct SaveFlightDialog {
    int result;
    int (*check)(struct SaveFlightDialog* dialog);
    int titleStatus; // +0x08
    char* title;
    int titleSize;
    char* titleMinimum;
    char* titleMaximum;
    int descriptionStatus; // +0x1c
    char* description;
    int descriptionSize;
    char* descriptionMinimum;
    char* descriptionMaximum;
    int makeStartupFlight; // +0x30
} SaveFlightDialog;
typedef char CheckSaveFlightDialog[sizeof(SaveFlightDialog) == 0x34 ? 1 : -1];

#define MINIMUM_DISK_SPACE 5000

// GLOBAL: FLIGHT 0x2075d8a0
char g_flightTitle[MAX_PATH];

int CheckFlightTitle(SaveFlightDialog* dialog); // 0x20751d00

// Asks for the title and the description of the current flight and saves it.
// Original: FLIGHT.DLL 0x20751ac0
// FUNCTION: FLIGHT 0x20751ac0
int ShowSaveFlightDialog(void)
{
    UINT64 space;
    SaveFlightDialog dialog;
    char path[MAX_PATH];
    char drive[256];
    char folder[MAX_PATH];
    char flightPath[MAX_PATH];
    int error;

    dialog.result = 0;
    dialog.check = CheckFlightTitle;
    dialog.titleStatus = 0;
    dialog.title = g_flightTitle;
    dialog.titleSize = sizeof(g_flightTitle);
    dialog.titleMaximum = 0;
    dialog.titleMinimum = 0;
    dialog.descriptionStatus = 0;
    dialog.description = g_flightDescription;
    dialog.descriptionSize = sizeof(g_flightDescription);
    dialog.descriptionMaximum = 0;
    dialog.descriptionMinimum = 0;
    dialog.makeStartupFlight = 0;

    if (ImportTable.api.link->file_app_dir(path))
        return -1;
    if (ImportTable.api.link->file_path_split(path, drive, 0, 0, 0))
        return -1;
    if (ImportTable.api.link->file_disk_space_free(drive, &space))
        return -1;
    if (space.hi == 0 && space.lo < MINIMUM_DISK_SPACE) {
        ImportTable.utilities.link->message(2, 1, (char*)IDS_DISK_FULL, (char*)IDS_FREE_DISK_SPACE, 0, 0, 0, 0);
        return -1;
    }

    // The title becomes the file name. Leave room for the folder and ".FLT".
    ImportTable.api.link->resource_string_get(IDS_PILOTS_FOLDER, folder, sizeof(folder));
    dialog.titleSize += -4 - ImportTable.api.link->string_length(path) - ImportTable.api.link->string_length(folder)
        - ImportTable.api.link->string_length("\\");
    ImportTable.api.link->dialog_show(DIALOG_SAVE_FLIGHT, &dialog);

    if (dialog.result) {
        error = SaveFlight(g_flightTitle, g_flightDescription);
        if (error) {
            if (error == DIALOG_ERROR_PATH_LENGTH)
                ImportTable.utilities.link->message(2, 1, (char*)IDS_DISK_FULL, (char*)IDS_FREE_DISK_SPACE, 0, 0, 0, 0);
            return -1;
        }
        if (dialog.makeStartupFlight) {
            ImportTable.api.link->resource_string_get(IDS_PILOTS_FOLDER, path, sizeof(path));
            ImportTable.api.link->file_path_make(flightPath, 0, path, g_flightTitle);
            ImportTable.api.link->string_copy(ImportTable.global.state->startup_mode, flightPath);
        }
    }
    g_flightDescription[0] = '\0';
    return dialog.result;
}

// Validates the title as a file name in the pilots folder.
// Original: FLIGHT.DLL 0x20751d00
// FUNCTION: FLIGHT 0x20751d00
int CheckFlightTitle(SaveFlightDialog* dialog)
{
    unsigned long length;
    char path[MAX_PATH];
    char folder[MAX_PATH];
    int error = 0;

    dialog->titleStatus = 0;
    if (dialog->title[0] == '\0') {
        error = DIALOG_ERROR_EMPTY;
        dialog->titleStatus = DIALOG_ERROR_EMPTY;
    }
    if (ImportTable.api.link->file_name_valid(dialog->title)) {
        dialog->titleStatus = DIALOG_ERROR_FILENAME;
        error = DIALOG_ERROR_FILENAME;
    }
    ImportTable.api.link->resource_string_get(IDS_PILOTS_FOLDER, folder, sizeof(folder));
    if (ImportTable.api.link->file_path_make(path, 0, folder, dialog->title)) {
        dialog->titleStatus = DIALOG_ERROR_FILENAME;
        error = DIALOG_ERROR_FILENAME;
    }
    if (ImportTable.api.link->file_name_length(path, TYPE_FLIGHT, &length)) {
        dialog->titleStatus = DIALOG_ERROR_FILENAME;
        error = DIALOG_ERROR_FILENAME;
    }
    if (length >= MAX_PATH) {
        // Retail reports the wrong error in the control.
        dialog->titleStatus = DIALOG_ERROR_FILENAME;
        error = DIALOG_ERROR_PATH_LENGTH;
    }
    if (!ImportTable.api.link->file_exist(path, TYPE_FLIGHT)) {
        error = DIALOG_ERROR_FILE_EXISTS;
        dialog->titleStatus = DIALOG_ERROR_FILE_EXISTS;
    }
    return error;
}
