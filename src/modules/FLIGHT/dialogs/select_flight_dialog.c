#include "dialogs/dialogs.h"

typedef struct ChallengeDialog {
    int result;
    int (*initialize)(void* dialog);
    unsigned count;
    int selected; // +0x0c
    FoundFlight* flights; // +0x10
} ChallengeDialog;
typedef char CheckChallengeDialog[sizeof(ChallengeDialog) == 0x14 ? 1 : -1];

typedef struct SelectFlightDialog {
    int result;
    int (*initialize)(void* dialog);
    int (*remove)(struct SelectFlightDialog* dialog);
    int (*edit)(struct SelectFlightDialog* dialog, FoundFlight* flight);
    int makeStartupFlight; // +0x10
    unsigned selected; // +0x14
    unsigned count; // +0x18
    FoundFlight* flights; // +0x1c
    int startupFlight; // +0x20
} SelectFlightDialog;
typedef char CheckSelectFlightDialog[sizeof(SelectFlightDialog) == 0x24 ? 1 : -1];

int DeleteSelectedFlight(SelectFlightDialog* dialog); // 0x20752100
int EditSelectedFlight(SelectFlightDialog* dialog, FoundFlight* flight); // 0x207522b0
int RenameFlightTitle(char* path, char* title); // 0x20752570
int UpdateFlightDescription(char* path, char* description); // 0x207525a0

// Original: FLIGHT.DLL 0x20751df0
// FUNCTION: FLIGHT 0x20751df0
int ShowChallengeDialog(void)
{
    ChallengeDialog dialog;
    FlightReference flight;

    ImportTable.utilities.link->findFlights(IDS_CHALLENGES_FOLDER, 0, TYPE_FLIGHT, &dialog.count,
        &dialog.flights, ReadFlightTitle, ReadFlightDescription, 0, 1);
    dialog.selected = 0;
    dialog.result = 0;
    dialog.initialize = AcceptDialog;
    ImportTable.api.link->dialog_show(DIALOG_CHALLENGES, &dialog);
    if (dialog.result) {
        ImportTable.api.link->string_copy(flight.path, dialog.flights[dialog.selected].path);
        flight.type = TYPE_FLIGHT;
        if (ImportTable.api.link->file_exist(flight.path, TYPE_FLIGHT))
            ImportTable.utilities.link->message(1, 1, (char*)IDS_FLIGHT_NOT_FOUND, 0, 0, 0, 0, 0);
        else
            LoadFlight(&flight);
    }
    ImportTable.api.link->memory_free(&dialog.flights);
    return dialog.result;
}

// Original: FLIGHT.DLL 0x20751ef0
// FUNCTION: FLIGHT 0x20751ef0
int ShowSelectFlightDialog(void)
{
    FlightReference flight;
    int result = SelectFlight(flight.path, g_currentFlight.path);

    if (result == 1) {
        flight.type = TYPE_FLIGHT;
        if (ImportTable.api.link->file_exist(flight.path, TYPE_FLIGHT)) {
            ImportTable.utilities.link->message(1, 1, (char*)IDS_FLIGHT_NOT_FOUND, 0, 0, 0, 0, 0);
            return result;
        }
        LoadFlight(&flight);
    }
    return result;
}

// Lets the user select a flight of the pilots and situations folders. The path of
// the current flight selects the initial entry.
// Original: FLIGHT.DLL 0x20751f70
// FUNCTION: FLIGHT 0x20751f70
int SelectFlight(char* path, char* current)
{
    SelectFlightDialog dialog;
    int i;

    dialog.result = 0;
    ImportTable.utilities.link->findFlights(IDS_SITUATIONS_FOLDER, IDS_PILOTS_FOLDER, TYPE_FLIGHT, &dialog.count,
        &dialog.flights, ReadFlightTitle, ReadFlightDescription, 0, 1);
    if (dialog.count) {
        dialog.selected = 0;
        if (current && current[0]) {
            for (i = 0; i < (int)dialog.count; ++i) {
                if (!ImportTable.api.link->string_compare_ignore_case(current, dialog.flights[i].path)) {
                    dialog.selected = i;
                    dialog.startupFlight = i;
                    break;
                }
            }
        }
        dialog.initialize = AcceptDialog;
        dialog.remove = DeleteSelectedFlight;
        dialog.edit = EditSelectedFlight;
        dialog.makeStartupFlight = 0;
        ImportTable.api.link->dialog_show(DIALOG_SELECT_FLIGHT, &dialog);
        if (dialog.result) {
            ImportTable.api.link->string_copy(path, dialog.flights[dialog.selected].path);
            if (dialog.makeStartupFlight)
                ImportTable.api.link->string_copy(ImportTable.global.state->startup_mode, dialog.flights[dialog.selected].path);
        }
        ImportTable.api.link->memory_free(&dialog.flights);
    } else {
        ImportTable.utilities.link->message(8, 4, (char*)IDS_NO_FLIGHTS, 0, 0, 0, 0, 0);
    }
    return dialog.result;
}

// Original: FLIGHT.DLL 0x20752100
// FUNCTION: FLIGHT 0x20752100
int DeleteSelectedFlight(SelectFlightDialog* dialog)
{
    if (!dialog->flights[dialog->selected].editable)
        return -1;
    if (!ImportTable.api.link->string_compare(dialog->flights[dialog->selected].path, g_currentFlight.path)) {
        ImportTable.utilities.link->message(1, 2, (char*)IDS_FLIGHT_IN_USE, 0, 0, 0, 0, 0);
    } else if (ImportTable.api.link->file_exist(dialog->flights[dialog->selected].path, TYPE_FLIGHT)) {
        ImportTable.utilities.link->message(2, 1, (char*)IDS_FLIGHT_NOT_FOUND, 0, 0, 0, 0, 0);
    } else if (IsStartupFlight(dialog->flights[dialog->selected].path)) {
        ImportTable.utilities.link->message(2, 1, (char*)IDS_INITIAL_FLIGHT, 0, 0, 0, 0, 1);
    } else if (ImportTable.utilities.link->message(0xc0, 3, (char*)IDS_CONFIRM_DELETE, dialog->flights[dialog->selected].title, 0, 0, 0, 1) == 0x40) {
        ImportTable.api.link->file_delete(dialog->flights[dialog->selected].path, TYPE_FLIGHT);
        ImportTable.api.link->memory_free(&dialog->flights);
        ImportTable.utilities.link->findFlights(IDS_SITUATIONS_FOLDER, IDS_PILOTS_FOLDER, TYPE_FLIGHT, &dialog->count,
            &dialog->flights, ReadFlightTitle, ReadFlightDescription, 0, 1);
        if (dialog->selected >= dialog->count)
            dialog->selected = dialog->count - 1;
    }
    return 0;
}

// Renames the selected flight if the edited copy has a title. Otherwise replaces its
// description.
// Original: FLIGHT.DLL 0x207522b0
// FUNCTION: FLIGHT 0x207522b0
int EditSelectedFlight(SelectFlightDialog* dialog, FoundFlight* flight)
{
    unsigned long length;
    unsigned long attributes;
    char path[MAX_PATH];
    char folder[256];
    char drive[256];
    char name[256];

    if (dialog->selected < dialog->count) {
        if (!dialog->flights[dialog->selected].editable)
            return DIALOG_ERROR_READ_ONLY;
        ImportTable.api.link->file_attributes_get(&attributes, flight->path, TYPE_FLIGHT);
        if (attributes & FILE_ATTRIBUTE_HIDDEN)
            return DIALOG_ERROR_READ_ONLY;

        if (flight->title[0]) {
            if (ImportTable.api.link->file_name_valid(flight->title))
                return DIALOG_ERROR_FILENAME;
            if (ImportTable.api.link->file_path_split(flight->path, drive, folder, name, 0))
                return DIALOG_ERROR_FILENAME;
            if (ImportTable.api.link->file_path_make(path, drive, folder, flight->title))
                return DIALOG_ERROR_FILENAME;
            if (ImportTable.api.link->file_name_length(path, TYPE_FLIGHT, &length))
                return -1;
            if (length >= MAX_PATH)
                return DIALOG_ERROR_PATH_LENGTH;
            if (!ImportTable.api.link->file_exist(path, TYPE_FLIGHT))
                return DIALOG_ERROR_FILE_EXISTS;
            if (ImportTable.api.link->file_move(path, TYPE_FLIGHT, dialog->flights[dialog->selected].path, TYPE_FLIGHT))
                return -1;
            if (RenameFlightTitle(path, flight->title))
                return -1;
            ImportTable.api.link->string_copy(dialog->flights[dialog->selected].path, path);
            ImportTable.api.link->string_copy(dialog->flights[dialog->selected].title, flight->title);
            return 0;
        }
        if (flight->description[0]) {
            if (UpdateFlightDescription(flight->path, flight->description))
                return -1;
            ImportTable.api.link->string_copy(dialog->flights[dialog->selected].description, flight->description);
        }
        return 0;
    }
    return DIALOG_ERROR_NO_SELECTION;
}

// Unfinished in retail: the title is copied to a local buffer and never written.
// Original: FLIGHT.DLL 0x20752570
// FUNCTION: FLIGHT 0x20752570
int RenameFlightTitle(char* path, char* title)
{
    char text[MAX_PATH];

    ImportTable.api.link->string_copy(text, title);
    return 0;
}

// Unfinished in retail: the new description is never written to the file.
// Original: FLIGHT.DLL 0x207525a0
// FUNCTION: FLIGHT 0x207525a0
int UpdateFlightDescription(char* path, char* description)
{
    return 0;
}
