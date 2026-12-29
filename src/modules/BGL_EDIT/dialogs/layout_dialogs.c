#include "dialogs/layout_dialogs.h"

#include <windowsx.h>
#include <commdlg.h>

#include "dialogs/resource.h"
#include "export/object_groups.h"
#include "export/scenery_source.h"
#include "module/constants.h"
#include "module/imports.h"
#include "scenery/object_templates.h"
#include "scenery/scenery_commands.h"
#include "tool/layout_tool.h"

// Dialogs of the layout tool and the list of the objects in the scenery file.

#define EVENT_FRAME 1
#define EXTENSION_BACKUP ((FILETYPE)0x1e)

// Index in g_placedObjects or NO_OBJECT
// GLOBAL: BGL_EDIT 0x206ab208
unsigned g_selectedPlacedObject = NO_OBJECT;

// The heading field has the focus and must not follow the aircraft.
// GLOBAL: BGL_EDIT 0x206ae630
int g_editingHeading = 0;
// GLOBAL: BGL_EDIT 0x206ae634
int g_headingChanged = 0;
// The runway and building dialogs change an object of the scenery file.
// GLOBAL: BGL_EDIT 0x206ae638
int g_editingPlacedObject = 0;

static BOOL CALLBACK AddDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK RunwayDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK BuildingDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK PlacedObjectsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK EditObjectDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK GroupDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
static BOOL CALLBACK OptionsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
int SelectSceneryFile(HWND owner);
int SelectNewSceneryFile(HWND owner);
int CreateSceneryFile(char* path);
void FillObjectList(void);
void UpdateHeadingField(unsigned value, unsigned data);
void TrackHeadingInput(int notification);
void EnableAddAfterMove(void);
void DisableAddUntilMove(void);
void CloseRunwayDialog(void);
int CheckNumber(char* text);
void CloseBuildingDialog(void);
void ClosePlacedObjectsDialog(void);
void FillPlacedObjectList(void);
void ShowPlacedObject(void);
void CloseEditObjectDialog(void);
void CloseGroupDialog(void);
void FillGroupList(void);
void ClearCategories(void);
void AddCheckedCategory(int category, int control);
void CloseOptionsDialog(void);
void SaveSceneryFileName(void);
void ShowSceneryFileName(HWND dialog);
PlacedObject* AddPlacedObject(const SceneryPosition* position, int kind, const GUID* id);
int DeletePlacedObject(PlacedObject* object, int confirm);

// Original: BGL_EDIT.DLL 0x206a2580
// FUNCTION: BGL_EDIT 0x206a2580
void* ShowAddDialog(void* parent, void* data)
{
    HWND density;

    g_addDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_ADD_OBJECT), parent, AddDialogProc, 0);
    g_headingDialog = g_addDialog;
    ImportTable.events.link->add(EVENT_FRAME, UpdateHeadingField);
    FillObjectList();

    density = GetDlgItem(g_addDialog, IDC_DENSITY);
    SendMessage(density, CB_INSERTSTRING, 0, (LPARAM)"Very Sparse");
    SendMessage(density, CB_INSERTSTRING, 1, (LPARAM)"Sparse");
    SendMessage(density, CB_INSERTSTRING, 2, (LPARAM)"Normal");
    SendMessage(density, CB_INSERTSTRING, 3, (LPARAM)"Dense");
    SendMessage(density, CB_INSERTSTRING, 4, (LPARAM)"Very Dense");
    SendMessage(density, CB_SETCURSEL, g_density, 0);

    g_selectedObject = FindObjectById(&g_objectId);
    if (g_selectedObject != NO_OBJECT) {
        SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_SELECTSTRING, (WPARAM)-1,
            (LPARAM)g_libraryObjects[g_selectedObject].name);
    }

    if (g_sceneryFile[0]) {
        ShowSceneryFileName(g_addDialog);
    }
    if (!g_sceneryFile[0]) {
        EnableWindow(GetDlgItem(g_addDialog, IDC_ADD), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_BUILDINGS), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_RUNWAYS), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_GROUP), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_SET_RADII), FALSE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_WRITE_SOURCE), FALSE);
        SetDlgItemText(g_addDialog, IDC_FILE_NAME, NULL);
    }

    g_objectKind = OBJECT_LIBRARY;
    if (g_selectedObject == NO_OBJECT) {
        g_objectKind = OBJECT_NONE;
        EnableWindow(GetDlgItem(g_addDialog, IDC_ADD), FALSE);
    }

    ShowWindow(g_addDialog, SW_SHOWNOACTIVATE);
    UpdateWindow(g_addDialog);
    return g_addDialog;
}

// Original: BGL_EDIT.DLL 0x206a27a0
// FUNCTION: BGL_EDIT 0x206a27a0
static BOOL CALLBACK AddDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    EnableAddAfterMove();

    switch (message) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_OPEN_FILE:
            SelectSceneryFile(dialog);
            break;

        case IDC_NEW_FILE:
            SelectNewSceneryFile(dialog);
            break;

        case IDC_ADD:
            if (HIWORD(wParam) == BN_CLICKED) {
                if (g_confirmAdd) {
                    char question[] = "Confirm that you want to add this object?";

                    if (ImportTable.utility.link->showMessage(BUTTON_YES | BUTTON_NO, ICON_WARNING,
                            question, NULL, NULL, NULL, NULL, 0) != BUTTON_YES) {
                        break;
                    }
                }
                AddObjectToScenery(0);
                EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), TRUE);
                DisableAddUntilMove();
            }
            break;

        case IDC_CLOSE:
            ImportTable.events.link->remove(EVENT_FRAME, UpdateHeadingField);
            StopEditing();
            DestroyWindow(dialog);
            break;

        case IDC_EDIT: {
            unsigned long attributes;

            ImportTable.api.link->file_attributes_get(&attributes, g_sceneryFile, 1);
            if (attributes & 2) {
                char text[] = "This file is Read Only and cannot be edited!";

                ImportTable.utility.link->showMessage(BUTTON_OK, ICON_WARNING, text, NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (ReadPlacedObjects(0) == 0) {
                g_selectedObject = NO_OBJECT;
                g_objectKind = OBJECT_NONE;
                ShowWindow(dialog, SW_HIDE);
                UpdateWindow(dialog);
                ImportTable.api.link->dialog_show_modeless(DIALOG_PLACED_OBJECTS, NULL);
            }
            break;
        }

        case IDC_OPTIONS:
            ShowWindow(dialog, SW_HIDE);
            UpdateWindow(dialog);
            ImportTable.api.link->dialog_show_modeless(DIALOG_OPTIONS, NULL);
            break;

        case IDC_RUNWAYS:
            ShowWindow(dialog, SW_HIDE);
            UpdateWindow(dialog);
            ImportTable.api.link->dialog_show_modeless(DIALOG_RUNWAY, NULL);
            break;

        case IDC_BUILDINGS:
            ShowWindow(dialog, SW_HIDE);
            UpdateWindow(dialog);
            ImportTable.api.link->dialog_show_modeless(DIALOG_BUILDING, NULL);
            break;

        case IDC_GROUP:
            ShowWindow(dialog, SW_HIDE);
            UpdateWindow(dialog);
            ImportTable.api.link->dialog_show_modeless(DIALOG_GROUP, NULL);
            break;

        case IDC_SET_RADII:
            ImportTable.api.link->file_copy(g_sceneryFile, EXTENSION_BACKUP, g_sceneryFile, 1);
            UpdateRadii();
            EnableWindow(GetDlgItem(g_addDialog, IDC_SET_RADII), FALSE);
            break;

        case IDC_WRITE_SOURCE: {
            unsigned long size;

            if (ReadSceneryFile(OPEN_READ, &size)) {
                WriteScenerySource(size);
            }
            ImportTable.api.link->memory_free(&g_scenery);
            EnableWindow(GetDlgItem(g_addDialog, IDC_WRITE_SOURCE), FALSE);
            break;
        }

        case IDC_TRIPLE_SIZE:
            if (g_tripleSize) {
                g_tripleSize = 0;
                SetDlgItemText(g_addDialog, IDC_TRIPLE_SIZE, "Object 3X");
            } else {
                g_tripleSize = 1;
                SetDlgItemText(g_addDialog, IDC_TRIPLE_SIZE, "Object 1X");
            }
            break;

        case IDC_OBJECTS:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                char name[0x30] = { 0 };
                int index;
                unsigned i;

                index = SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETCURSEL, 0, 0);
                SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETTEXT, index, (LPARAM)name);
                for (i = 0; i < g_libraryObjectCount; i++) {
                    if (ImportTable.api.link->string_compare(name, g_libraryObjects[i].name) == 0) {
                        g_objectKind = OBJECT_LIBRARY;
                        g_selectedObject = i;
                        COPY_ID(g_objectId, g_libraryObjects[i].id);
                        if (g_sceneryFile[0]) {
                            EnableWindow(GetDlgItem(g_addDialog, IDC_ADD), TRUE);
                        }
                    }
                }
            }
            break;

        case IDC_DENSITY:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_density = SendDlgItemMessage(dialog, IDC_DENSITY, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_HEADING:
            TrackHeadingInput(HIWORD(wParam));
            break;
        }
        break;

    case WM_CLOSE:
        ImportTable.events.link->remove(EVENT_FRAME, UpdateHeadingField);
        StopEditing();
        DestroyWindow(dialog);
        break;
    }
    return FALSE;
}

// Original: BGL_EDIT.DLL 0x206a2d00
// FUNCTION: BGL_EDIT 0x206a2d00
int SelectSceneryFile(HWND owner)
{
    // STRING: BGL_EDIT 0x206ab2e8
    char directory[] = "scenery\0";
    // STRING: BGL_EDIT 0x206ab2d0
    char filter[] = "Scenery Files\0*.bgl\0\0";
    char title[] = "Select the Scenery file to edit";
    char path[0x104];
    char drive[0x100];
    char folder[0x100];
    char name[0x100];
    OPENFILENAME file;
    int selected;

    memset(path, 0, sizeof(path));
    file.lStructSize = sizeof(file);
    file.hwndOwner = owner;
    file.hInstance = NULL;
    file.lpstrFilter = filter;
    file.lpstrCustomFilter = NULL;
    file.nMaxCustFilter = 0;
    file.nFilterIndex = 1;
    file.lpstrFile = path;
    file.nMaxFile = sizeof(path);
    file.lpstrFileTitle = NULL;
    file.nMaxFileTitle = 0;
    file.lpstrInitialDir = directory;
    file.lpstrTitle = title;
    file.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    file.nFileOffset = 0;
    file.nFileExtension = 0;
    file.lpstrDefExt = NULL;
    file.lCustData = 0;
    file.lpfnHook = NULL;
    file.lpTemplateName = NULL;

    selected = GetOpenFileName(&file);
    if (selected) {
        ImportTable.api.link->file_path_split(path, drive, folder, name, NULL);
        ImportTable.api.link->file_path_make(g_sceneryFile, drive, folder, name);
        ImportTable.api.link->file_copy(g_sceneryFile, EXTENSION_BACKUP, g_sceneryFile, 1);
        ShowSceneryFileName(g_addDialog);
        SaveSceneryFileName();
        EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), TRUE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_RUNWAYS), TRUE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_BUILDINGS), TRUE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_GROUP), TRUE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_SET_RADII), TRUE);
        EnableWindow(GetDlgItem(g_addDialog, IDC_WRITE_SOURCE), TRUE);
        if (g_selectedObject != NO_OBJECT) {
            EnableWindow(GetDlgItem(g_addDialog, IDC_ADD), TRUE);
        }
    }
    return selected;
}

// Original: BGL_EDIT.DLL 0x206a2f10
// FUNCTION: BGL_EDIT 0x206a2f10
int SelectNewSceneryFile(HWND owner)
{
    char directory[] = "scenery";
    // STRING: BGL_EDIT 0x206ab378
    char filter[] = "New Scenery File\0*.bgl\0\0";
    char title[] = "Name the Scenery file to edit";
    char existsText[] = "This file already exists!  Edit file not changed.";
    char failedText[] = "Cannot create new file!  Edit file not changed.";
    char path[0x104];
    char newFile[0x104];
    char drive[0x100];
    char folder[0x100];
    char name[0x100];
    OPENFILENAME file;
    int selected;

    memset(path, 0, sizeof(path));
    file.lStructSize = sizeof(file);
    file.hwndOwner = owner;
    file.hInstance = NULL;
    file.lpstrFilter = filter;
    file.lpstrCustomFilter = NULL;
    file.nMaxCustFilter = 0;
    file.nFilterIndex = 1;
    file.lpstrFile = path;
    file.nMaxFile = sizeof(path);
    file.lpstrFileTitle = NULL;
    file.nMaxFileTitle = 0;
    file.lpstrInitialDir = directory;
    file.lpstrTitle = title;
    file.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    file.nFileOffset = 0;
    file.nFileExtension = 0;
    file.lpstrDefExt = NULL;
    file.lCustData = 0;
    file.lpfnHook = NULL;
    file.lpTemplateName = NULL;

    selected = GetSaveFileName(&file);
    if (selected) {
        ImportTable.api.link->file_path_split(path, drive, folder, name, NULL);
        ImportTable.api.link->file_path_make(newFile, drive, folder, name);
        if (ImportTable.api.link->file_exist(newFile, 1) == 0) {
            ImportTable.utility.link->showMessage(BUTTON_OK, ICON_WARNING, existsText, NULL, NULL, NULL, NULL, 0);
            return -1;
        }
        if (CreateSceneryFile(newFile) == 0) {
            ImportTable.api.link->string_copy(g_sceneryFile, newFile);
            ShowSceneryFileName(g_addDialog);
            SaveSceneryFileName();
            EnableWindow(GetDlgItem(g_addDialog, IDC_RUNWAYS), TRUE);
            EnableWindow(GetDlgItem(g_addDialog, IDC_BUILDINGS), TRUE);
            EnableWindow(GetDlgItem(g_addDialog, IDC_GROUP), TRUE);
            if (g_selectedObject != NO_OBJECT) {
                EnableWindow(GetDlgItem(g_addDialog, IDC_ADD), TRUE);
            }
        } else {
            ImportTable.utility.link->showMessage(BUTTON_OK, ICON_WARNING, failedText, NULL, NULL, NULL, NULL, 0);
            return -1;
        }
    }
    return selected;
}

// Writes a scenery file that has only the header. Returns 0 or -1.
// Original: BGL_EDIT.DLL 0x206a31a0
// FUNCTION: BGL_EDIT 0x206a31a0
int CreateSceneryFile(char* path)
{
    AFILE* file;
    SceneryHeader* header;
    unsigned long written;
    unsigned long error;

    if (ImportTable.api.link->file_create(&file, path, 1) == 0) {
        ImportTable.api.link->memory_alloc(1, sizeof(SceneryHeader), &header, 1);
        header->version = 1;
        error = ImportTable.api.link->file_write(file, header, sizeof(SceneryHeader), &written);
        ImportTable.api.link->file_close(file);
        ImportTable.api.link->memory_free(&header);
        g_sceneryChanged = 1;
        if (error == 0 && written == sizeof(SceneryHeader)) {
            return 0;
        }
        ImportTable.api.link->file_delete(path, 1);
    }
    return -1;
}

// Original: BGL_EDIT.DLL 0x206a3270
// FUNCTION: BGL_EDIT 0x206a3270
void FillObjectList(void)
{
    unsigned i;

    if (g_addDialog) {
        SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_RESETCONTENT, 0, 0);
        for (i = 0; i < g_libraryObjectCount; i++) {
            if (IsCategorySelected(g_libraryObjects[i].category)) {
                SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_ADDSTRING, 0, (LPARAM)g_libraryObjects[i].name);
            }
        }
    }
}

// Shows the heading of the aircraft unless the user edits the field.
// Original: BGL_EDIT.DLL 0x206a32f0
// FUNCTION: BGL_EDIT 0x206a32f0
void UpdateHeadingField(unsigned value, unsigned data)
{
    if (!g_editingHeading) {
        // STRING: BGL_EDIT 0x206ae63c
        char text[10] = "\0";
        unsigned heading;

        heading = ImportTable.global.state->plane0time.pbh.heading >> 16;
        ImportTable.numeric.link->formatValue(&heading, FORMAT_DEGREES, text);
        text[3] = '\0';
        SetDlgItemText(g_headingDialog, IDC_HEADING, text);
    }
}

// Turns the aircraft to the entered heading when the field loses the focus.
// Original: BGL_EDIT.DLL 0x206a3360
// FUNCTION: BGL_EDIT 0x206a3360
void TrackHeadingInput(int notification)
{
    switch (notification) {
    case EN_UPDATE:
        if (g_editingHeading == 1) {
            g_headingChanged = 1;
        }
        break;

    case EN_KILLFOCUS:
        if (g_headingChanged == 1) {
            char text[10] = "\0";
            unsigned heading;

            GetDlgItemText(g_headingDialog, IDC_HEADING, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_DEGREES, &heading);
            ImportTable.global.state->plane0time.pbh.heading = heading << 16;
        }
        g_editingHeading = 0;
        g_headingChanged = 0;
        break;

    case EN_SETFOCUS:
        g_editingHeading = 1;
        break;
    }
}

// After an object was added, the aircraft has to move before the next one.
// Original: BGL_EDIT.DLL 0x206a3430
// FUNCTION: BGL_EDIT 0x206a3430
void EnableAddAfterMove(void)
{
    if (g_headingDialog && g_waitForMove) {
        if (g_lastLatitude.f != ImportTable.global.state->plane0time.lla.lat.f ||
            g_lastLatitude.i != ImportTable.global.state->plane0time.lla.lat.i ||
            g_lastLongitude.lo != ImportTable.global.state->plane0time.lla.lon.lo ||
            g_lastLongitude.hi != ImportTable.global.state->plane0time.lla.lon.hi) {
            g_waitForMove = 0;
            EnableWindow(GetDlgItem(g_headingDialog, IDC_ADD), TRUE);
        }
    }
}

// Original: BGL_EDIT.DLL 0x206a34b0
// FUNCTION: BGL_EDIT 0x206a34b0
void DisableAddUntilMove(void)
{
    g_waitForMove = 1;
    g_lastLatitude.f = ImportTable.global.state->plane0time.lla.lat.f;
    g_lastLatitude.i = ImportTable.global.state->plane0time.lla.lat.i;
    g_lastLongitude.lo = ImportTable.global.state->plane0time.lla.lon.lo;
    g_lastLongitude.hi = ImportTable.global.state->plane0time.lla.lon.hi;
    EnableWindow(GetDlgItem(g_headingDialog, IDC_ADD), FALSE);
}

// Original: BGL_EDIT.DLL 0x206a3510
// FUNCTION: BGL_EDIT 0x206a3510
void* ShowRunwayDialog(void* parent, void* data)
{
    char text[10] = "\0";
    HWND type;

    g_runwayDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_RUNWAY), parent, RunwayDialogProc, 0);
    g_headingDialog = g_runwayDialog;
    g_objectKind = OBJECT_RUNWAY;

    g_runwayAltitude.f = ImportTable.global.state->seed8_alt.f;
    g_runwayAltitude.i = ImportTable.global.state->seed8_alt.i;
    ImportTable.numeric.link->formatValue(&g_runwayLength, FORMAT_PLAIN, text);
    SetDlgItemText(g_runwayDialog, IDC_LENGTH, text);
    ImportTable.numeric.link->formatValue(&g_runwayWidth, FORMAT_PLAIN, text);
    SetDlgItemText(g_runwayDialog, IDC_WIDTH, text);
    ImportTable.numeric.link->formatValue(&g_runwayAltitude.i, FORMAT_PLAIN | FORMAT_ALTITUDE, text);
    SetDlgItemText(g_runwayDialog, IDC_ALTITUDE, text);

    type = GetDlgItem(g_runwayDialog, IDC_TYPE);
    SendMessage(type, CB_INSERTSTRING, 0, (LPARAM)"Dirt");
    SendMessage(type, CB_INSERTSTRING, 1, (LPARAM)"Cement");
    SendMessage(type, CB_INSERTSTRING, 2, (LPARAM)"Asphalt");
    SendMessage(type, CB_INSERTSTRING, 3, (LPARAM)"Grass");
    SendMessage(type, CB_SETCURSEL, g_runwayType, 0);

    if (g_editingPlacedObject) {
        SetDlgItemText(g_runwayDialog, IDC_ADD, "SAVE");
        SetDlgItemText(g_runwayDialog, IDC_DONE, "CANCEL");
        ShowWindow(GetDlgItem(g_runwayDialog, IDC_DELETE), SW_SHOWNORMAL);
    } else {
        // STRING: BGL_EDIT 0x206ab3a4
        SetDlgItemText(g_runwayDialog, IDC_ADD, "ADD\0");
        SetDlgItemText(g_runwayDialog, IDC_DONE, "DONE");
        ShowWindow(GetDlgItem(g_runwayDialog, IDC_DELETE), SW_HIDE);
    }

    ShowWindow(g_runwayDialog, SW_SHOWNOACTIVATE);
    UpdateWindow(g_runwayDialog);
    return g_runwayDialog;
}

// Original: BGL_EDIT.DLL 0x206a3700
// FUNCTION: BGL_EDIT 0x206a3700
static BOOL CALLBACK RunwayDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char text[10] = "\0";
    int control;
    int notification;

    EnableAddAfterMove();

    switch (message) {
    case WM_COMMAND:
        control = LOWORD(wParam);
        notification = HIWORD(wParam);
        switch (control) {
        case IDC_ADD:
            if (notification == BN_CLICKED) {
                if (g_confirmAdd) {
                    char question[] = "Confirm that you want to add this object.";

                    if (ImportTable.utility.link->showMessage(BUTTON_YES | BUTTON_NO, ICON_WARNING,
                            question, NULL, NULL, NULL, NULL, 0) != BUTTON_YES) {
                        break;
                    }
                }
                if (g_editingPlacedObject) {
                    DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 0);
                    ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
                    AddObjectToScenery(1);
                    ReadPlacedObjects(0);
                    g_selectedPlacedObject = NO_OBJECT;
                    FillPlacedObjectList();
                    CloseRunwayDialog();
                } else {
                    AddObjectToScenery(1);
                    DisableAddUntilMove();
                }
            }
            break;

        case IDC_DONE:
            if (g_editingPlacedObject) {
                ShowPlacedObject();
            }
            CloseRunwayDialog();
            break;

        case IDC_LENGTH:
            if (notification == EN_KILLFOCUS) {
                GetDlgItemText(g_runwayDialog, IDC_LENGTH, text, sizeof(text));
                ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &g_runwayLength);
            }
            break;

        case IDC_WIDTH:
            if (notification == EN_KILLFOCUS) {
                GetDlgItemText(g_runwayDialog, IDC_WIDTH, text, sizeof(text));
                ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &g_runwayWidth);
            }
            break;

        case IDC_TYPE:
            if (notification == CBN_SELCHANGE) {
                g_runwayType = SendDlgItemMessage(dialog, IDC_TYPE, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_HEADING:
            TrackHeadingInput(notification);
            break;
        }
        break;

    case WM_CLOSE:
        if (g_editingPlacedObject) {
            ShowPlacedObject();
        }
        CloseRunwayDialog();
        break;
    }
    return FALSE;
}

// Original: BGL_EDIT.DLL 0x206a3970
// FUNCTION: BGL_EDIT 0x206a3970
void CloseRunwayDialog(void)
{
    g_objectKind = OBJECT_NONE;
    g_headingDialog = g_addDialog;
    DestroyWindow(g_runwayDialog);
    g_runwayDialog = NULL;
    if (g_editingPlacedObject) {
        ShowWindow(g_placedObjectsDialog, SW_SHOWNORMAL);
        UpdateWindow(g_placedObjectsDialog);
    } else {
        if (g_selectedObject != NO_OBJECT) {
            g_objectKind = OBJECT_LIBRARY;
        }
        ShowWindow(g_addDialog, SW_SHOWNORMAL);
        UpdateWindow(g_addDialog);
    }
}

// Original: BGL_EDIT.DLL 0x206a39f0
// FUNCTION: BGL_EDIT 0x206a39f0
void* ShowBuildingDialog(void* parent, void* data)
{
    char text[10] = "\0";
    HWND list;

    g_buildingDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_BUILDING), parent, BuildingDialogProc, 0);
    g_headingDialog = g_buildingDialog;
    ShowSceneryFileName(g_buildingDialog);
    g_objectKind = OBJECT_BUILDING;

    list = GetDlgItem(g_buildingDialog, IDC_TYPE);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"Rectangular flat roof");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"Rectangular ridge roof");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"Rectangular peak roof");
    SendMessage(list, CB_SETCURSEL, g_buildingType, 0);

    list = GetDlgItem(g_buildingDialog, IDC_DENSITY);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"Very Sparse");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"Sparse");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"Normal");
    SendMessage(list, CB_INSERTSTRING, 3, (LPARAM)"Dense");
    SendMessage(list, CB_INSERTSTRING, 4, (LPARAM)"Very Dense");
    SendMessage(list, CB_SETCURSEL, g_density, 0);

    list = GetDlgItem(g_buildingDialog, IDC_BOTTOM_TEXTURE);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 3, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 4, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 5, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 6, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 7, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 8, (LPARAM)"br_apt_1");
    SendMessage(list, CB_INSERTSTRING, 9, (LPARAM)"br_apt_2");
    SendMessage(list, CB_INSERTSTRING, 10, (LPARAM)"br_apt_3");
    SendMessage(list, CB_INSERTSTRING, 11, (LPARAM)"br_apt_4");
    SendMessage(list, CB_INSERTSTRING, 12, (LPARAM)"br_apt_5");
    SendMessage(list, CB_INSERTSTRING, 13, (LPARAM)"br_apt_6");
    SendMessage(list, CB_INSERTSTRING, 14, (LPARAM)"fr_apt_1");
    SendMessage(list, CB_INSERTSTRING, 15, (LPARAM)"fr_apt_2");
    SendMessage(list, CB_INSERTSTRING, 16, (LPARAM)"fr_apt_3");
    SendMessage(list, CB_INSERTSTRING, 17, (LPARAM)"fr_apt_4");
    SendMessage(list, CB_INSERTSTRING, 18, (LPARAM)"gr_apt_1");
    SendMessage(list, CB_INSERTSTRING, 19, (LPARAM)"gr_apt_2");
    SendMessage(list, CB_INSERTSTRING, 20, (LPARAM)"gr_apt_3");
    SendMessage(list, CB_INSERTSTRING, 21, (LPARAM)"gr_apt_4");
    SendMessage(list, CB_INSERTSTRING, 22, (LPARAM)"gr_apt_5");
    SendMessage(list, CB_INSERTSTRING, 23, (LPARAM)"gr_apt_6");
    SendMessage(list, CB_SETCURSEL, g_bottomTexture, 0);

    list = GetDlgItem(g_buildingDialog, IDC_WINDOW_TEXTURE);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 3, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 4, (LPARAM)"br_apt1w");
    SendMessage(list, CB_INSERTSTRING, 5, (LPARAM)"br_apt2w");
    SendMessage(list, CB_INSERTSTRING, 6, (LPARAM)"br_apt3w");
    SendMessage(list, CB_INSERTSTRING, 7, (LPARAM)"br_apt4w");
    SendMessage(list, CB_INSERTSTRING, 8, (LPARAM)"br_apt5w");
    SendMessage(list, CB_INSERTSTRING, 9, (LPARAM)"br_apt6w");
    SendMessage(list, CB_INSERTSTRING, 10, (LPARAM)"fr_apt1w");
    SendMessage(list, CB_INSERTSTRING, 11, (LPARAM)"fr_apt2w");
    SendMessage(list, CB_INSERTSTRING, 12, (LPARAM)"fr_apt3w");
    SendMessage(list, CB_INSERTSTRING, 13, (LPARAM)"fr_apt4w");
    SendMessage(list, CB_INSERTSTRING, 14, (LPARAM)"gr_apt1w");
    SendMessage(list, CB_INSERTSTRING, 15, (LPARAM)"gr_apt2w");
    SendMessage(list, CB_INSERTSTRING, 16, (LPARAM)"gr_apt3w");
    SendMessage(list, CB_INSERTSTRING, 17, (LPARAM)"gr_apt4w");
    SendMessage(list, CB_INSERTSTRING, 18, (LPARAM)"gr_apt5w");
    SendMessage(list, CB_INSERTSTRING, 19, (LPARAM)"gr_apt6w");
    SendMessage(list, CB_SETCURSEL, g_windowTexture, 0);

    list = GetDlgItem(g_buildingDialog, IDC_TOP_TEXTURE);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 3, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 4, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 5, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 6, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 7, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 8, (LPARAM)"br_apt_1");
    SendMessage(list, CB_INSERTSTRING, 9, (LPARAM)"br_apt_2");
    SendMessage(list, CB_INSERTSTRING, 10, (LPARAM)"br_apt_3");
    SendMessage(list, CB_INSERTSTRING, 11, (LPARAM)"br_apt_4");
    SendMessage(list, CB_INSERTSTRING, 12, (LPARAM)"br_apt_5");
    SendMessage(list, CB_INSERTSTRING, 13, (LPARAM)"br_apt_6");
    SendMessage(list, CB_INSERTSTRING, 14, (LPARAM)"fr_apt_1");
    SendMessage(list, CB_INSERTSTRING, 15, (LPARAM)"fr_apt_2");
    SendMessage(list, CB_INSERTSTRING, 16, (LPARAM)"fr_apt_3");
    SendMessage(list, CB_INSERTSTRING, 17, (LPARAM)"fr_apt_4");
    SendMessage(list, CB_INSERTSTRING, 18, (LPARAM)"gr_apt_1");
    SendMessage(list, CB_INSERTSTRING, 19, (LPARAM)"gr_apt_2");
    SendMessage(list, CB_INSERTSTRING, 20, (LPARAM)"gr_apt_3");
    SendMessage(list, CB_INSERTSTRING, 21, (LPARAM)"gr_apt_4");
    SendMessage(list, CB_INSERTSTRING, 22, (LPARAM)"gr_apt_5");
    SendMessage(list, CB_INSERTSTRING, 23, (LPARAM)"gr_apt_6");
    SendMessage(list, CB_SETCURSEL, g_topTexture, 0);

    list = GetDlgItem(g_buildingDialog, IDC_ROOF_TEXTURE);
    SendMessage(list, CB_INSERTSTRING, 0, (LPARAM)"solid white");
    SendMessage(list, CB_INSERTSTRING, 1, (LPARAM)"solid red");
    SendMessage(list, CB_INSERTSTRING, 2, (LPARAM)"solid green");
    SendMessage(list, CB_INSERTSTRING, 3, (LPARAM)"solid blue");
    SendMessage(list, CB_INSERTSTRING, 4, (LPARAM)"Roof_1");
    SendMessage(list, CB_INSERTSTRING, 5, (LPARAM)"Roof_2");
    SendMessage(list, CB_INSERTSTRING, 6, (LPARAM)"Roof_3");
    SendMessage(list, CB_INSERTSTRING, 7, (LPARAM)"Roof_4");
    SendMessage(list, CB_INSERTSTRING, 8, (LPARAM)"Roof_5");
    SendMessage(list, CB_SETCURSEL, g_roofTexture, 0);

    ImportTable.numeric.link->formatValue(&g_buildingLength, FORMAT_PLAIN, text);
    SetDlgItemText(g_buildingDialog, IDC_LENGTH, text);
    ImportTable.numeric.link->formatValue(&g_buildingWidth, FORMAT_PLAIN, text);
    SetDlgItemText(g_buildingDialog, IDC_WIDTH, text);
    ImportTable.numeric.link->formatValue(&g_lowerHeight, FORMAT_PLAIN, text);
    SetDlgItemText(g_buildingDialog, IDC_LOWER_HEIGHT, text);
    ImportTable.numeric.link->formatValue(&g_middleHeight, FORMAT_PLAIN, text);
    SetDlgItemText(g_buildingDialog, IDC_MIDDLE_HEIGHT, text);
    ImportTable.numeric.link->formatValue(&g_topHeight, FORMAT_PLAIN, text);
    SetDlgItemText(g_buildingDialog, IDC_TOP_HEIGHT, text);
    ImportTable.numeric.link->formatValue(&g_bottomWidthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_BOTTOM_WIDTH_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_bottomLengthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_BOTTOM_LENGTH_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_middleWidthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_MIDDLE_WIDTH_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_middleHeightRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_MIDDLE_HEIGHT_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_middleLengthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_MIDDLE_LENGTH_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_topWidthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_TOP_WIDTH_REPEAT, text);
    ImportTable.numeric.link->formatValue(&g_topLengthRepeat, FORMAT_PLAIN | FORMAT_FIXED8, text);
    SetDlgItemText(g_buildingDialog, IDC_TOP_LENGTH_REPEAT, text);

    if (g_editingPlacedObject) {
        SetDlgItemText(g_buildingDialog, IDC_ADD, "SAVE");
        SetDlgItemText(g_buildingDialog, IDC_DONE, "CANCEL");
        ShowWindow(GetDlgItem(g_buildingDialog, IDC_DELETE), SW_SHOWNORMAL);
    } else {
        SetDlgItemText(g_buildingDialog, IDC_ADD, "ADD\0");
        SetDlgItemText(g_buildingDialog, IDC_DONE, "DONE");
        ShowWindow(GetDlgItem(g_buildingDialog, IDC_DELETE), SW_HIDE);
    }

    ShowWindow(g_buildingDialog, SW_SHOWNOACTIVATE);
    UpdateWindow(g_buildingDialog);
    return g_buildingDialog;
}

// Original: BGL_EDIT.DLL 0x206a42b0
// FUNCTION: BGL_EDIT 0x206a42b0
static BOOL CALLBACK BuildingDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char text[10] = "\0";
    int control;
    int notification;

    EnableAddAfterMove();

    switch (message) {
    case WM_COMMAND:
        control = LOWORD(wParam);
        notification = HIWORD(wParam);
        switch (control) {
        case IDC_ADD:
            if (notification == BN_CLICKED) {
                if (g_confirmAdd) {
                    char question[] = "Confirm that you want to add this object.";

                    if (ImportTable.utility.link->showMessage(BUTTON_YES | BUTTON_NO, ICON_WARNING,
                            question, NULL, NULL, NULL, NULL, 0) != BUTTON_YES) {
                        break;
                    }
                }
                if (g_editingPlacedObject) {
                    DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 0);
                    ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
                    AddObjectToScenery(0);
                    ReadPlacedObjects(0);
                    g_selectedPlacedObject = NO_OBJECT;
                    FillPlacedObjectList();
                    CloseBuildingDialog();
                } else {
                    AddObjectToScenery(0);
                    DisableAddUntilMove();
                }
            }
            break;

        case IDC_DELETE:
            if (notification == BN_CLICKED) {
                if (DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 1) == 0) {
                    CloseBuildingDialog();
                    ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
                    g_selectedPlacedObject = NO_OBJECT;
                    if (ReadPlacedObjects(0) == 0) {
                        FillPlacedObjectList();
                    } else {
                        ClosePlacedObjectsDialog();
                        EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), FALSE);
                    }
                }
            }
            break;

        case IDC_DONE:
            if (g_editingPlacedObject) {
                ShowPlacedObject();
            }
            CloseBuildingDialog();
            break;

        case IDC_UPDATE: {
            unsigned length = 0;
            unsigned width = 0;
            unsigned lowerHeight = 0;
            unsigned middleHeight = 0;
            unsigned topHeight = 0;
            unsigned bottomWidthRepeat = 0;
            unsigned bottomLengthRepeat = 0;
            unsigned middleWidthRepeat = 0;
            unsigned middleHeightRepeat = 0;
            unsigned middleLengthRepeat = 0;
            unsigned topWidthRepeat = 0;
            unsigned topLengthRepeat = 0;

            // Retail reads the height of the top twice.
            GetDlgItemText(g_buildingDialog, IDC_LENGTH, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &length);
            GetDlgItemText(g_buildingDialog, IDC_WIDTH, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &width);
            GetDlgItemText(g_buildingDialog, IDC_LOWER_HEIGHT, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &lowerHeight);
            GetDlgItemText(g_buildingDialog, IDC_MIDDLE_HEIGHT, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &middleHeight);
            GetDlgItemText(g_buildingDialog, IDC_TOP_HEIGHT, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &topHeight);
            GetDlgItemText(g_buildingDialog, IDC_TOP_HEIGHT, text, sizeof(text));
            ImportTable.numeric.link->parseValue(text, FORMAT_INTEGER, &topHeight);
            GetDlgItemText(g_buildingDialog, IDC_BOTTOM_WIDTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_BOTTOM_WIDTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &bottomWidthRepeat);
            GetDlgItemText(g_buildingDialog, IDC_BOTTOM_LENGTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_BOTTOM_LENGTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &bottomLengthRepeat);
            GetDlgItemText(g_buildingDialog, IDC_MIDDLE_WIDTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_MIDDLE_WIDTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &middleWidthRepeat);
            GetDlgItemText(g_buildingDialog, IDC_MIDDLE_HEIGHT_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_MIDDLE_HEIGHT_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &middleHeightRepeat);
            GetDlgItemText(g_buildingDialog, IDC_MIDDLE_LENGTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_MIDDLE_LENGTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &middleLengthRepeat);
            GetDlgItemText(g_buildingDialog, IDC_TOP_WIDTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_TOP_WIDTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &topWidthRepeat);
            GetDlgItemText(g_buildingDialog, IDC_TOP_LENGTH_REPEAT, text, sizeof(text));
            if (CheckNumber(text)) {
                SetFocus(GetDlgItem(g_buildingDialog, IDC_TOP_LENGTH_REPEAT));
                break;
            }
            ImportTable.numeric.link->parseValue(text, FORMAT_FIXED8, &topLengthRepeat);

            if (width < 2) {
                char message[] = "Width must be atleast 2.";

                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
                SetFocus(GetDlgItem(g_buildingDialog, IDC_WIDTH));
                break;
            }
            if (length < 2) {
                char message[] = "Length must be atleast 2.";

                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
                SetFocus(GetDlgItem(g_buildingDialog, IDC_LENGTH));
                break;
            }
            if ((g_buildingType == 1 || g_buildingType == 2) && topHeight == 0) {
                char message[] = "Top height cannot be 0.";

                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
                SetFocus(GetDlgItem(g_buildingDialog, IDC_TOP_HEIGHT));
                break;
            }
            if (topHeight + middleHeight + lowerHeight == 0) {
                char message[] = "All heights cannot be 0.";

                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
                SetFocus(GetDlgItem(g_buildingDialog, IDC_LOWER_HEIGHT));
                break;
            }

            g_buildingWidth = width;
            g_buildingLength = length;
            g_lowerHeight = lowerHeight;
            g_middleHeight = middleHeight;
            g_topHeight = topHeight;
            g_bottomWidthRepeat = bottomWidthRepeat;
            g_bottomLengthRepeat = bottomLengthRepeat;
            g_middleWidthRepeat = middleWidthRepeat;
            g_middleHeightRepeat = middleHeightRepeat;
            g_middleLengthRepeat = middleLengthRepeat;
            g_topWidthRepeat = topWidthRepeat;
            g_topLengthRepeat = topLengthRepeat;
            break;
        }

        case IDC_TYPE:
            if (notification == CBN_SELCHANGE) {
                g_buildingType = (unsigned short)SendDlgItemMessage(dialog, IDC_TYPE, CB_GETCURSEL, 0, 0);
                if ((g_buildingType == 2 || g_buildingType == 3) && g_topHeight == 0) {
                    g_topHeight = 1;
                }
            }
            break;

        case IDC_DENSITY:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_density = SendDlgItemMessage(dialog, IDC_DENSITY, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_BOTTOM_TEXTURE:
            if (notification == CBN_SELCHANGE) {
                g_bottomTexture = (unsigned short)SendDlgItemMessage(dialog, IDC_BOTTOM_TEXTURE, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_WINDOW_TEXTURE:
            if (notification == CBN_SELCHANGE) {
                g_windowTexture = (unsigned short)SendDlgItemMessage(dialog, IDC_WINDOW_TEXTURE, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_TOP_TEXTURE:
            if (notification == CBN_SELCHANGE) {
                g_topTexture = (unsigned short)SendDlgItemMessage(dialog, IDC_TOP_TEXTURE, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_ROOF_TEXTURE:
            if (notification == CBN_SELCHANGE) {
                g_roofTexture = (unsigned short)SendDlgItemMessage(dialog, IDC_ROOF_TEXTURE, CB_GETCURSEL, 0, 0);
            }
            break;

        case IDC_HEADING:
            TrackHeadingInput(notification);
            break;
        }
        break;

    case WM_CLOSE:
        if (g_editingPlacedObject) {
            ShowPlacedObject();
        }
        CloseBuildingDialog();
        break;
    }
    return FALSE;
}

// Returns 1 after a message if the text has other characters than digits and points.
// Original: BGL_EDIT.DLL 0x206a4bf0
// FUNCTION: BGL_EDIT 0x206a4bf0
int CheckNumber(char* text)
{
    int i;

    for (i = 0; text[i]; i++) {
        if ((text[i] < '0' || text[i] > '9') && text[i] != '.') {
            char message[] = "Must be numbers and decimal point.";

            ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
            return 1;
        }
    }
    return 0;
}

// Original: BGL_EDIT.DLL 0x206a4c70
// FUNCTION: BGL_EDIT 0x206a4c70
void CloseBuildingDialog(void)
{
    g_objectKind = OBJECT_NONE;
    g_headingDialog = g_addDialog;
    DestroyWindow(g_buildingDialog);
    g_buildingDialog = NULL;
    if (g_editingPlacedObject) {
        ShowWindow(g_placedObjectsDialog, SW_SHOWNORMAL);
        UpdateWindow(g_placedObjectsDialog);
    } else {
        if (g_selectedObject != NO_OBJECT) {
            g_objectKind = OBJECT_LIBRARY;
        }
        ShowWindow(g_addDialog, SW_SHOWNORMAL);
        UpdateWindow(g_addDialog);
    }
}

// Original: BGL_EDIT.DLL 0x206a4cf0
// FUNCTION: BGL_EDIT 0x206a4cf0
void* ShowPlacedObjectsDialog(void* parent, void* data)
{
    g_editingPlacedObject = 1;
    g_placedObjectsDialog =
        CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_PLACED_OBJECTS), parent, PlacedObjectsDialogProc, 0);
    ShowSceneryFileName(g_placedObjectsDialog);
    FillPlacedObjectList();
    EnableWindow(GetDlgItem(g_placedObjectsDialog, IDC_EDIT), FALSE);
    EnableWindow(GetDlgItem(g_placedObjectsDialog, IDC_DELETE), FALSE);
    ShowWindow(g_placedObjectsDialog, SW_SHOWNORMAL);
    UpdateWindow(g_placedObjectsDialog);
    return g_placedObjectsDialog;
}

// Original: BGL_EDIT.DLL 0x206a4d80
// FUNCTION: BGL_EDIT 0x206a4d80
static BOOL CALLBACK PlacedObjectsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_OBJECTS:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                char text[0x50] = { 0 };
                int index;
                unsigned i;

                index = SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETCURSEL, 0, 0);
                SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETTEXT, index, (LPARAM)text);
                for (i = 0; i < g_placedObjectCount; i++) {
                    if (ImportTable.api.link->string_compare(text, g_placedObjects[i].text) == 0) {
                        g_selectedPlacedObject = i;
                        ShowPlacedObject();
                        EnableWindow(GetDlgItem(dialog, IDC_EDIT), TRUE);
                        EnableWindow(GetDlgItem(dialog, IDC_DELETE), TRUE);
                        switch (g_placedObjects[i].density) {
                        case 0:
                            SetDlgItemText(dialog, IDC_DENSITY, " Very Sparse");
                            break;
                        case 1:
                            SetDlgItemText(dialog, IDC_DENSITY, " Sparse");
                            break;
                        case 2:
                            SetDlgItemText(dialog, IDC_DENSITY, " Normal");
                            break;
                        case 3:
                            SetDlgItemText(dialog, IDC_DENSITY, " Dense");
                            break;
                        case 4:
                            SetDlgItemText(dialog, IDC_DENSITY, " Very Dense");
                            break;
                        }
                        break;
                    }
                }
            }
            break;

        case IDC_EDIT: {
            PlacedObject* placed;

            ImportTable.graphics3D.link->setEditedObject(
                EDITED_OBJECT_SELECT, &g_placedObjects[g_selectedPlacedObject].position);
            ImportTable.global.state->plane0time.lla.lat.f++;

            placed = &g_placedObjects[g_selectedPlacedObject];
            switch (placed->kind) {
            case OBJECT_BUILDING:
                g_buildingType = placed->data.parameters[0];
                g_bottomTexture = placed->data.parameters[1];
                g_windowTexture = placed->data.parameters[2];
                g_topTexture = placed->data.parameters[3];
                g_roofTexture = placed->data.parameters[4];
                g_buildingLength = placed->data.parameters[9];
                g_lowerHeight = placed->data.parameters[6];
                g_middleHeight = placed->data.parameters[7];
                g_topHeight = placed->data.parameters[8];
                g_buildingWidth = placed->data.parameters[5];
                g_bottomWidthRepeat = placed->data.parameters[10];
                g_bottomLengthRepeat = placed->data.parameters[11];
                g_middleWidthRepeat = placed->data.parameters[12];
                g_middleHeightRepeat = placed->data.parameters[13];
                g_middleLengthRepeat = placed->data.parameters[14];
                g_topWidthRepeat = placed->data.parameters[15];
                g_topLengthRepeat = placed->data.parameters[16];
                ImportTable.api.link->dialog_show_modeless(DIALOG_BUILDING, NULL);
                break;

            case OBJECT_RUNWAY:
                // The dialog shows the values of the last new runway instead.
                g_runwayCommands.length = placed->data.parameters[0];
                g_runwayCommands.width = placed->data.parameters[1];
                g_runwayCommands.surface = placed->data.parameters[2];
                g_runwayCommands.position.altitudeFraction = placed->position.alt.f;
                g_runwayCommands.position.altitude = placed->position.alt.i;
                ImportTable.api.link->dialog_show_modeless(DIALOG_RUNWAY, NULL);
                break;

            case OBJECT_NONE:
                COPY_ID(g_objectId, placed->data.id);
                g_density = placed->density;
                ImportTable.api.link->dialog_show_modeless(DIALOG_EDIT_OBJECT, NULL);
                break;

            default:
                return FALSE;
            }
            ShowWindow(dialog, SW_HIDE);
            UpdateWindow(dialog);
            break;
        }

        case IDC_DELETE:
            if (DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 1) == 0) {
                EnableWindow(GetDlgItem(dialog, IDC_EDIT), FALSE);
                EnableWindow(GetDlgItem(dialog, IDC_DELETE), FALSE);
                ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
                g_selectedPlacedObject = NO_OBJECT;
                if (ReadPlacedObjects(0) == 0) {
                    FillPlacedObjectList();
                } else {
                    ClosePlacedObjectsDialog();
                    EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), FALSE);
                }
            }
            break;

        case IDC_DONE:
            ClosePlacedObjectsDialog();
            break;
        }
        break;

    case WM_CLOSE:
        ClosePlacedObjectsDialog();
        break;
    }
    return FALSE;
}

// Original: BGL_EDIT.DLL 0x206a5210
// FUNCTION: BGL_EDIT 0x206a5210
void ClosePlacedObjectsDialog(void)
{
    g_editingPlacedObject = 0;
    FreePlacedObjects();
    ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_NONE, NULL);
    DestroyWindow(g_placedObjectsDialog);
    g_placedObjectsDialog = NULL;
    g_selectedObject = FindObjectById(&g_objectId);
    if (g_selectedObject != NO_OBJECT) {
        g_objectKind = OBJECT_LIBRARY;
        SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_SELECTSTRING, (WPARAM)-1,
            (LPARAM)g_libraryObjects[g_selectedObject].name);
    }
    ShowWindow(g_addDialog, SW_SHOWNORMAL);
    UpdateWindow(g_addDialog);
}

// Original: BGL_EDIT.DLL 0x206a52b0
// FUNCTION: BGL_EDIT 0x206a52b0
void FillPlacedObjectList(void)
{
    char text[100] = "Object Count = ";
    HWND list;
    unsigned i;

    list = GetDlgItem(g_placedObjectsDialog, IDC_OBJECTS);
    SendMessage(list, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_placedObjectCount; i++) {
        SendMessage(list, LB_ADDSTRING, 0, (LPARAM)g_placedObjects[i].text);
    }

    ImportTable.numeric.link->formatValue(
        &g_placedObjectCount, FORMAT_PLAIN | FORMAT_COUNT, text + ImportTable.api.link->string_length(text));
    SetDlgItemText(g_placedObjectsDialog, IDC_OBJECT_COUNT, text);
    // STRING: BGL_EDIT 0x206ae640
    SetDlgItemText(g_placedObjectsDialog, IDC_DENSITY, "");
}

// Moves the aircraft to the selected object.
// Original: BGL_EDIT.DLL 0x206a53a0
// FUNCTION: BGL_EDIT 0x206a53a0
void ShowPlacedObject(void)
{
    ImportTable.global.state->plane0time.lla.lat.f = g_placedObjects[g_selectedPlacedObject].position.lat.f;
    ImportTable.global.state->plane0time.lla.lat.i = g_placedObjects[g_selectedPlacedObject].position.lat.i;
    ImportTable.global.state->plane0time.lla.lon.lo = g_placedObjects[g_selectedPlacedObject].position.lon.lo;
    ImportTable.global.state->plane0time.lla.lon.hi = g_placedObjects[g_selectedPlacedObject].position.lon.hi;
    ImportTable.global.state->plane0time.pbh.heading = g_placedObjects[g_selectedPlacedObject].heading;
    ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_VIEW, &g_placedObjects[g_selectedPlacedObject].position);
}

// Original: BGL_EDIT.DLL 0x206a54a0
// FUNCTION: BGL_EDIT 0x206a54a0
void* ShowEditObjectDialog(void* parent, void* data)
{
    HWND density;
    unsigned i;
    unsigned index;

    g_editObjectDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_EDIT_OBJECT), parent, EditObjectDialogProc, 0);
    ShowSceneryFileName(g_editObjectDialog);

    // The list also has the current object if its category is not selected.
    SendDlgItemMessage(g_editObjectDialog, IDC_OBJECTS, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_libraryObjectCount; i++) {
        if (IsCategorySelected(g_libraryObjects[i].category) || EQUAL_ID(g_libraryObjects[i].id, g_objectId)) {
            SendDlgItemMessage(g_editObjectDialog, IDC_OBJECTS, LB_ADDSTRING, 0, (LPARAM)g_libraryObjects[i].name);
        }
    }

    g_selectedObject = FindObjectById(&g_objectId);
    g_objectKind = OBJECT_LIBRARY;

    density = GetDlgItem(g_editObjectDialog, IDC_DENSITY);
    SendMessage(density, CB_INSERTSTRING, 0, (LPARAM)"Very Sparse");
    SendMessage(density, CB_INSERTSTRING, 1, (LPARAM)"Sparse");
    SendMessage(density, CB_INSERTSTRING, 2, (LPARAM)"Normal");
    SendMessage(density, CB_INSERTSTRING, 3, (LPARAM)"Dense");
    SendMessage(density, CB_INSERTSTRING, 4, (LPARAM)"Very Dense");
    SendMessage(density, CB_SETCURSEL, g_density, 0);

    g_tripleSize = 0;
    SetDlgItemText(g_addDialog, IDC_TRIPLE_SIZE, "Object 3X");
    SetDlgItemText(g_editObjectDialog, IDC_TRIPLE_SIZE, "Object 3X");

    index = FindObjectById(&g_objectId);
    if (index != NO_OBJECT) {
        SendDlgItemMessage(g_editObjectDialog, IDC_OBJECTS, LB_SELECTSTRING, (WPARAM)-1,
            (LPARAM)g_libraryObjects[index].name);
    }
    ShowWindow(g_editObjectDialog, SW_SHOWNORMAL);
    UpdateWindow(g_editObjectDialog);
    return g_editObjectDialog;
}

// Original: BGL_EDIT.DLL 0x206a5690
// FUNCTION: BGL_EDIT 0x206a5690
static BOOL CALLBACK EditObjectDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wParam) == IDC_CANCEL)) {
        ShowPlacedObject();
        CloseEditObjectDialog();
        return FALSE;
    }

    // Retail does not check for WM_COMMAND here.
    switch (LOWORD(wParam)) {
    case IDC_DENSITY:
        if (HIWORD(wParam) == CBN_SELCHANGE) {
            g_density = SendDlgItemMessage(dialog, IDC_DENSITY, CB_GETCURSEL, 0, 0);
        }
        break;

    case IDC_OBJECTS:
        if (HIWORD(wParam) == LBN_SELCHANGE) {
            char name[0x30] = { 0 };
            int index;
            unsigned i;

            index = SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETCURSEL, 0, 0);
            SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETTEXT, index, (LPARAM)name);
            for (i = 0; i < g_libraryObjectCount; i++) {
                if (ImportTable.api.link->string_compare(name, g_libraryObjects[i].name) == 0) {
                    g_selectedObject = i;
                    COPY_ID(g_objectId, g_libraryObjects[i].id);
                }
            }
        }
        break;

    case IDC_SAVE:
        DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 0);
        ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
        AddObjectToScenery(0);
        ReadPlacedObjects(0);
        g_selectedPlacedObject = NO_OBJECT;
        FillPlacedObjectList();
        CloseEditObjectDialog();
        break;

    case IDC_DELETE:
        if (DeletePlacedObject(&g_placedObjects[g_selectedPlacedObject], 1) == 0) {
            CloseEditObjectDialog();
            ImportTable.graphics3D.link->setEditedObject(EDITED_OBJECT_DELETE, NULL);
            g_selectedPlacedObject = NO_OBJECT;
            if (ReadPlacedObjects(0) == 0) {
                FillPlacedObjectList();
            } else {
                ClosePlacedObjectsDialog();
                EnableWindow(GetDlgItem(g_addDialog, IDC_EDIT), FALSE);
            }
        }
        // Retail has no break here.

    case IDC_TRIPLE_SIZE:
        if (g_tripleSize) {
            g_tripleSize = 0;
            SetDlgItemText(dialog, IDC_TRIPLE_SIZE, "Object 3X");
        } else {
            g_tripleSize = 1;
            SetDlgItemText(dialog, IDC_TRIPLE_SIZE, "Object 1X");
        }
        break;
    }
    return FALSE;
}

// Original: BGL_EDIT.DLL 0x206a5960
// FUNCTION: BGL_EDIT 0x206a5960
void CloseEditObjectDialog(void)
{
    ShowWindow(g_placedObjectsDialog, SW_SHOWNORMAL);
    UpdateWindow(g_placedObjectsDialog);
    DestroyWindow(g_editObjectDialog);
    g_editObjectDialog = NULL;
    g_selectedObject = NO_OBJECT;
    g_objectKind = OBJECT_NONE;
}

// Original: BGL_EDIT.DLL 0x206a59a0
// FUNCTION: BGL_EDIT 0x206a59a0
void* ShowGroupDialog(void* parent, void* data)
{
    char text[100];
    unsigned heading;

    g_groupDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_GROUP), parent, GroupDialogProc, 0);
    g_headingDialog = g_groupDialog;
    ShowSceneryFileName(g_groupDialog);
    FillGroupList();
    g_objectKind = OBJECT_NONE;

    heading = ImportTable.global.state->plane0time.pbh.heading >> 16;
    ImportTable.numeric.link->formatValue(&heading, FORMAT_DEGREES, text);
    SetDlgItemText(g_groupDialog, IDC_HEADING, text);
    ImportTable.numeric.link->formatValue(&ImportTable.global.state->plane0time.lla.lat, FORMAT_LATITUDE, text);
    SetDlgItemText(g_groupDialog, IDC_LATITUDE, text);
    ImportTable.numeric.link->formatValue(&ImportTable.global.state->plane0time.lla.lon, FORMAT_LONGITUDE, text);
    SetDlgItemText(g_groupDialog, IDC_LONGITUDE, text);

    EnableWindow(GetDlgItem(g_groupDialog, IDC_ADD), FALSE);
    ShowWindow(g_groupDialog, SW_SHOWNORMAL);
    UpdateWindow(g_groupDialog);
    return g_groupDialog;
}

// Original: BGL_EDIT.DLL 0x206a5ac0
// FUNCTION: BGL_EDIT 0x206a5ac0
static BOOL CALLBACK GroupDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char text[100];
    GroundPosition position;
    unsigned heading;
    int index;

    switch (message) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_OBJECTS:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                EnableWindow(GetDlgItem(g_groupDialog, IDC_ADD), TRUE);
            }
            break;

        case IDC_ADD:
            if (GetDlgItemText(dialog, IDC_LATITUDE, text, sizeof(text)) == 0) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Latitude is blank", NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (ImportTable.numeric.link->parseValue(text, FORMAT_LATITUDE, &position.lat)) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Latitude in bad format", NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (GetDlgItemText(dialog, IDC_LONGITUDE, text, sizeof(text)) == 0) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Longitude is blank", NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (ImportTable.numeric.link->parseValue(text, FORMAT_LONGITUDE, &position.lon)) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Longitude in bad format", NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (GetDlgItemText(dialog, IDC_HEADING, text, sizeof(text)) == 0) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Heading is blank", NULL, NULL, NULL, NULL, 0);
                break;
            }
            if (ImportTable.numeric.link->parseValue(text, FORMAT_DEGREES, &heading)) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Heading in bad format", NULL, NULL, NULL, NULL, 0);
                break;
            }

            // The name of the section starts the entry, for example "group.001".
            index = SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETCURSEL, 0, 0);
            SendDlgItemMessage(dialog, IDC_OBJECTS, LB_GETTEXT, index, (LPARAM)text);
            text[9] = '\0';
            AddGroupToScenery(text, &position, heading);
            CloseGroupDialog();
            break;

        case IDC_ADD_TO_TEMPLATES:
            if (GetDlgItemText(dialog, IDC_GROUP_TITLE, text, sizeof(text)) == 0) {
                ImportTable.utility.link->showMessage(BUTTON_CANCEL, ICON_WARNING,
                        "Group title is blank.", NULL, NULL, NULL, NULL, 0);
                break;
            }
            AddObjectsToTemplates(text);
            FillGroupList();
            break;

        case IDC_DONE:
            CloseGroupDialog();
            break;
        }
        break;

    case WM_CLOSE:
        CloseGroupDialog();
        break;
    }
    return FALSE;
}

// Original: BGL_EDIT.DLL 0x206a5d80
// FUNCTION: BGL_EDIT 0x206a5d80
void CloseGroupDialog(void)
{
    DestroyWindow(g_groupDialog);
    g_groupDialog = NULL;
    g_selectedObject = FindObjectById(&g_objectId);
    if (g_selectedObject != NO_OBJECT) {
        g_objectKind = OBJECT_LIBRARY;
        SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_SELECTSTRING, (WPARAM)-1,
            (LPARAM)g_libraryObjects[g_selectedObject].name);
    }
    ShowWindow(g_addDialog, SW_SHOWNORMAL);
    UpdateWindow(g_addDialog);
}

// Lists the groups of the template file.
// Original: BGL_EDIT.DLL 0x206a5e00
// FUNCTION: BGL_EDIT 0x206a5e00
void FillGroupList(void)
{
    char sections[1000] = { 0 };
    char prefix[] = "group.";
    char name[100] = { 0 };
    char line[100] = { 0 };
    HWND list;
    unsigned prefixLength;
    unsigned i;

    list = GetDlgItem(g_groupDialog, IDC_OBJECTS);
    SendMessage(list, LB_RESETCONTENT, 0, 0);
    GetPrivateProfileSectionNames(sections, sizeof(sections), g_groupFile);
    i = 0;
    prefixLength = ImportTable.api.link->string_length(prefix);
    while (i < sizeof(sections)) {
        char* section = &sections[i];

        if (!*section) {
            break;
        }
        // Retail ignores the result.
        ImportTable.api.link->memory_compare(section, prefix, prefixLength);
        GetPrivateProfileString(section, "name", name, name, sizeof(name), g_groupFile);
        ImportTable.api.link->string_copy(line, section);
        ImportTable.api.link->string_concatenate(line, " -- ");
        ImportTable.api.link->string_concatenate(line, name);
        SendMessage(list, LB_ADDSTRING, 0, (LPARAM)line);

        while (i < sizeof(sections) && sections[i]) {
            i++;
        }
        i++;
    }
}

// Original: BGL_EDIT.DLL 0x206a5fa0
// FUNCTION: BGL_EDIT 0x206a5fa0
void* ShowOptionsDialog(void* parent, void* data)
{
    g_optionsDialog = CreateDialogParam(g_module, MAKEINTRESOURCE(IDD_OPTIONS), parent, OptionsDialogProc, 0);
    CheckDlgButton(g_optionsDialog, IDC_CONFIRM_ADD, g_confirmAdd ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_CONFIRM_DELETE, g_confirmDelete ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_START_WITH_LAST_FILE, g_startWithLastFile ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_ENGLISH_BUILDINGS,
        IsCategorySelected(CATEGORY_ENGLISH_BUILDINGS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_FRENCH_BUILDINGS,
        IsCategorySelected(CATEGORY_FRENCH_BUILDINGS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_GERMAN_BUILDINGS,
        IsCategorySelected(CATEGORY_GERMAN_BUILDINGS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_GENERIC_BUILDINGS,
        IsCategorySelected(CATEGORY_GENERIC_BUILDINGS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_BERLIN,
        IsCategorySelected(CATEGORY_BERLIN) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_LONDON,
        IsCategorySelected(CATEGORY_LONDON) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_PARIS,
        IsCategorySelected(CATEGORY_PARIS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_OTHER_LANDMARKS,
        IsCategorySelected(CATEGORY_OTHER_LANDMARKS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_VEHICLES,
        IsCategorySelected(CATEGORY_VEHICLES) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_SHIPS_AND_TRAINS,
        IsCategorySelected(CATEGORY_SHIPS_AND_TRAINS) ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_optionsDialog, IDC_AIRCRAFT,
        IsCategorySelected(CATEGORY_AIRCRAFT) ? BST_CHECKED : BST_UNCHECKED);
    ShowWindow(g_optionsDialog, SW_SHOWNORMAL);
    UpdateWindow(g_optionsDialog);
    return g_optionsDialog;
}

// Original: BGL_EDIT.DLL 0x206a6190
// FUNCTION: BGL_EDIT 0x206a6190
static BOOL CALLBACK OptionsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wParam) == IDC_CANCEL)) {
        CloseOptionsDialog();
        return FALSE;
    }

    switch (message) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            g_confirmAdd = IsDlgButtonChecked(g_optionsDialog, IDC_CONFIRM_ADD) ? 1 : 0;
            g_confirmDelete = IsDlgButtonChecked(g_optionsDialog, IDC_CONFIRM_DELETE) ? 1 : 0;
            g_startWithLastFile = IsDlgButtonChecked(g_optionsDialog, IDC_START_WITH_LAST_FILE) ? 1 : 0;
            ImportTable.api.link->configuration_int_set(g_configurationSection, "Scenery_Edit_Add", g_confirmAdd);
            ImportTable.api.link->configuration_int_set(g_configurationSection, "Scenery_Edit_Delete", g_confirmDelete);

            ClearCategories();
            AddCheckedCategory(CATEGORY_ENGLISH_BUILDINGS, IDC_ENGLISH_BUILDINGS);
            AddCheckedCategory(CATEGORY_FRENCH_BUILDINGS, IDC_FRENCH_BUILDINGS);
            AddCheckedCategory(CATEGORY_GERMAN_BUILDINGS, IDC_GERMAN_BUILDINGS);
            AddCheckedCategory(CATEGORY_GENERIC_BUILDINGS, IDC_GENERIC_BUILDINGS);
            AddCheckedCategory(CATEGORY_OTHER_LANDMARKS, IDC_OTHER_LANDMARKS);
            AddCheckedCategory(CATEGORY_BERLIN, IDC_BERLIN);
            AddCheckedCategory(CATEGORY_LONDON, IDC_LONDON);
            AddCheckedCategory(CATEGORY_PARIS, IDC_PARIS);
            AddCheckedCategory(CATEGORY_VEHICLES, IDC_VEHICLES);
            AddCheckedCategory(CATEGORY_SHIPS_AND_TRAINS, IDC_SHIPS_AND_TRAINS);
            AddCheckedCategory(CATEGORY_AIRCRAFT, IDC_AIRCRAFT);
            ImportTable.api.link->configuration_int_array_set(
                g_configurationSection, "Scenery_Categories", g_categories, g_categoryCount);

            FillObjectList();
            g_selectedObject = FindObjectById(&g_objectId);
            if (g_selectedObject != NO_OBJECT) {
                SendDlgItemMessage(g_addDialog, IDC_OBJECTS, LB_SELECTSTRING, (WPARAM)-1,
                    (LPARAM)g_libraryObjects[g_selectedObject].name);
            }
            SaveSceneryFileName();
            CloseOptionsDialog();
            break;

        case IDCANCEL:
            CloseOptionsDialog();
            break;
        }
        break;
    }
    return FALSE;
}

// A category of -1 selects all objects.
// Original: BGL_EDIT.DLL 0x206a6380
// FUNCTION: BGL_EDIT 0x206a6380
int IsCategorySelected(int category)
{
    unsigned i;

    for (i = 0; i < CATEGORY_LIMIT; i++) {
        if (category == CATEGORY_HIDDEN || g_categories[i] == 0) {
            return 0;
        }
        if (g_categories[i] == category || g_categories[i] == CATEGORY_ALL) {
            return 1;
        }
    }
    return 0;
}

// Original: BGL_EDIT.DLL 0x206a63c0
// FUNCTION: BGL_EDIT 0x206a63c0
void ClearCategories(void)
{
    memset(g_categories, 0, sizeof(g_categories));
}

// Original: BGL_EDIT.DLL 0x206a63e0
// FUNCTION: BGL_EDIT 0x206a63e0
void AddCheckedCategory(int category, int control)
{
    unsigned i;

    if (IsDlgButtonChecked(g_optionsDialog, control)) {
        for (i = 0; i < CATEGORY_LIMIT; i++) {
            if (g_categories[i] == 0) {
                g_categories[i] = category;
                g_categoryCount = i + 1;
                break;
            }
        }
    }
}

// Original: BGL_EDIT.DLL 0x206a6430
// FUNCTION: BGL_EDIT 0x206a6430
void CloseOptionsDialog(void)
{
    ShowWindow(g_addDialog, SW_SHOWNORMAL);
    UpdateWindow(g_addDialog);
    DestroyWindow(g_optionsDialog);
    g_optionsDialog = NULL;
}

// Original: BGL_EDIT.DLL 0x206a6470
// FUNCTION: BGL_EDIT 0x206a6470
void SaveSceneryFileName(void)
{
    if (g_startWithLastFile) {
        ImportTable.api.link->configuration_string_set(g_configurationSection, "Scenery_Edit_File", g_sceneryFile);
    } else {
        ImportTable.api.link->configuration_string_set(g_configurationSection, "Scenery_Edit_File", NULL);
    }
}

// Original: BGL_EDIT.DLL 0x206a64b0
// FUNCTION: BGL_EDIT 0x206a64b0
void ShowSceneryFileName(HWND dialog)
{
    char text[0x104] = { 0 };
    int i;

    ImportTable.api.link->string_copy(text, g_sceneryFile);
    ImportTable.api.link->string_concatenate(text, ".bgl");
    for (i = 0; text[i]; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] -= 'a' - 'A';
        }
    }
    SetDlgItemText(dialog, IDC_FILE_NAME, text);
}

// Lists the objects of the scenery file that the tool can edit. Returns 0 or an error.
// Original: BGL_EDIT.DLL 0x206a6540
// FUNCTION: BGL_EDIT 0x206a6540
int ReadPlacedObjects(int omitPositions)
{
    LatitudeBand* firstBand;
    LatitudeBand* band;
    ObjectRecord* record;
    ObjectCommands* object;
    BuildingCommands* building;
    PlacedObject* placed;
    int density;

    g_omitPositions = omitPositions;
    if (!ReadSceneryFile(OPEN_READ, NULL)) {
        return -1;
    }
    FreePlacedObjects();

    if (((SceneryHeader*)g_scenery)->objects == 0) {
        // STRING: BGL_EDIT 0x206ab7b8
        char message[] = "Unable to edit scenery file.  File is EMPTY!\0";

        ImportTable.api.link->memory_free(&g_scenery);
        ImportTable.utility.link->showMessage(BUTTON_OK, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
        return -1;
    }

    firstBand = (LatitudeBand*)(g_scenery + ((SceneryHeader*)g_scenery)->objects);
    for (band = firstBand; band->type == RECORD_LATITUDE_BAND; band++) {
        record = (ObjectRecord*)((unsigned char*)firstBand + band->offset);
        while (record->type == RECORD_OBJECT) {
            object = (ObjectCommands*)(record + 1);
            density = 0;
            if (object->shadowCall == SCENERY_IFIN1) {
                density = ((DensityCondition*)object)->minimum;
                object = (ObjectCommands*)((DensityCondition*)object + 1);
            }
            building = (BuildingCommands*)object;
            if (object->shadowCall == SCENERY_CRASH_INDIRECT) {
                object = (ObjectCommands*)((CrashIndirect*)object + 1);
            }

            if (object->shadowCall == SCENERY_SHADOW_CALL && object->addObject == SCENERY_ADDOBJ &&
                object->jump == SCENERY_JUMP && object->header == SCENERY_BGL &&
                object->scaleAgl == SCENERY_SCALE_AGL && object->call == SCENERY_LIBRARY_CALL) {
                placed = AddPlacedObject(&object->position, OBJECT_NONE, &object->object.library.id);
                placed->scale = object->scale;
                placed->radius = object->radius;
                placed->heading = 0;
                placed->bandsOffset = (unsigned char*)firstBand - g_scenery;
                placed->bandOffset = (unsigned char*)band - g_scenery;
                placed->recordOffset = (unsigned char*)record - g_scenery;
                placed->density = density;
            } else if (object->shadowCall == SCENERY_SHADOW_CALL && object->addObject == SCENERY_ADDOBJ &&
                object->jump == SCENERY_JUMP && object->header == SCENERY_BGL &&
                object->scaleAgl == SCENERY_SCALE_AGL && object->call == SCENERY_INSTANCE_CALL &&
                object->object.rotated.end == SCENERY_RETURN &&
                object->object.rotated.libraryCall == SCENERY_LIBRARY_CALL) {
                placed = AddPlacedObject(&object->position, OBJECT_NONE, &object->object.rotated.id);
                placed->scale = object->scale;
                placed->radius = object->radius;
                placed->heading = object->object.rotated.heading << 16;
                placed->bandsOffset = (unsigned char*)firstBand - g_scenery;
                placed->bandOffset = (unsigned char*)band - g_scenery;
                placed->recordOffset = (unsigned char*)record - g_scenery;
                placed->density = density;
            } else if (((RunwayCommands*)object)->addCategory == SCENERY_ADDCAT &&
                ((RunwayCommands*)object)->jump == SCENERY_JUMP &&
                ((RunwayCommands*)object)->runway == SCENERY_TEXTURE_RUNWAY) {
                RunwayCommands* runway = (RunwayCommands*)object;

                placed = AddPlacedObject(&runway->position, OBJECT_RUNWAY, NULL);
                placed->scale = 0;
                placed->radius = 0;
                placed->data.parameters[0] = runway->length;
                placed->data.parameters[1] = runway->width;
                placed->data.parameters[2] = runway->surface;
                placed->heading = runway->heading << 16;
                placed->bandsOffset = (unsigned char*)firstBand - g_scenery;
                placed->bandOffset = (unsigned char*)band - g_scenery;
                placed->recordOffset = (unsigned char*)record - g_scenery;
            } else if (building->shadowCall == SCENERY_SHADOW_CALL && building->addObject == SCENERY_ADDOBJ &&
                building->jump == SCENERY_JUMP && building->scaleAgl == SCENERY_SCALE_AGL &&
                building->object.building.command == SCENERY_BUILDING) {
                placed = AddPlacedObject(&building->position, OBJECT_BUILDING, NULL);
                placed->scale = building->scale;
                placed->radius = building->radius;
                placed->heading = 0;
                placed->data.parameters[0] = building->object.building.type - 1;
                placed->data.parameters[1] = building->object.building.textures[0];
                placed->data.parameters[2] = building->object.building.textures[1];
                placed->data.parameters[3] = building->object.building.textures[2];
                placed->data.parameters[4] = building->object.building.textures[3];
                placed->data.parameters[5] = building->object.building.width;
                placed->data.parameters[6] = building->object.building.lowerHeight;
                placed->data.parameters[7] = building->object.building.middleHeight;
                placed->data.parameters[8] = building->object.building.topHeight;
                placed->data.parameters[9] = building->object.building.length;
                placed->data.parameters[10] = building->object.building.repeats[0];
                placed->data.parameters[11] = building->object.building.repeats[1];
                placed->data.parameters[12] = building->object.building.repeats[2];
                placed->data.parameters[13] = building->object.building.repeats[3];
                placed->data.parameters[14] = building->object.building.repeats[4];
                placed->data.parameters[15] = building->object.building.repeats[5];
                placed->data.parameters[16] = building->object.building.repeats[6];
                placed->bandsOffset = (unsigned char*)firstBand - g_scenery;
                placed->bandOffset = (unsigned char*)band - g_scenery;
                placed->recordOffset = (unsigned char*)record - g_scenery;
                placed->density = density;
            } else if (building->shadowCall == SCENERY_SHADOW_CALL && building->addObject == SCENERY_ADDOBJ &&
                building->jump == SCENERY_JUMP && building->scaleAgl == SCENERY_SCALE_AGL &&
                building->object.rotated.call == SCENERY_INSTANCE_CALL &&
                building->object.rotated.building.command == SCENERY_BUILDING) {
                placed = AddPlacedObject(&building->position, OBJECT_BUILDING, NULL);
                placed->scale = building->scale;
                placed->radius = building->radius;
                placed->heading = building->object.rotated.heading << 16;
                placed->data.parameters[0] = building->object.rotated.building.type - 1;
                placed->data.parameters[1] = building->object.rotated.building.textures[0];
                placed->data.parameters[2] = building->object.rotated.building.textures[1];
                placed->data.parameters[3] = building->object.rotated.building.textures[2];
                placed->data.parameters[4] = building->object.rotated.building.textures[3];
                placed->data.parameters[5] = building->object.rotated.building.width;
                placed->data.parameters[6] = building->object.rotated.building.lowerHeight;
                placed->data.parameters[7] = building->object.rotated.building.middleHeight;
                placed->data.parameters[8] = building->object.rotated.building.topHeight;
                placed->data.parameters[9] = building->object.rotated.building.length;
                placed->data.parameters[10] = building->object.rotated.building.repeats[0];
                placed->data.parameters[11] = building->object.rotated.building.repeats[1];
                placed->data.parameters[12] = building->object.rotated.building.repeats[2];
                placed->data.parameters[13] = building->object.rotated.building.repeats[3];
                placed->data.parameters[14] = building->object.rotated.building.repeats[4];
                placed->data.parameters[15] = building->object.rotated.building.repeats[5];
                placed->data.parameters[16] = building->object.rotated.building.repeats[6];
                placed->bandsOffset = (unsigned char*)firstBand - g_scenery;
                placed->bandOffset = (unsigned char*)band - g_scenery;
                placed->recordOffset = (unsigned char*)record - g_scenery;
                placed->density = density;
            }
            record = (ObjectRecord*)((unsigned char*)record + record->size);
        }
    }
    return ImportTable.api.link->memory_free(&g_scenery);
}

// Original: BGL_EDIT.DLL 0x206a6ab0
// FUNCTION: BGL_EDIT 0x206a6ab0
void FreePlacedObjects(void)
{
    if (g_placedObjects) {
        ImportTable.api.link->memory_free(&g_placedObjects);
        g_placedObjectCount = 0;
    }
}

// Original: BGL_EDIT.DLL 0x206a6ae0
// FUNCTION: BGL_EDIT 0x206a6ae0
PlacedObject* AddPlacedObject(const SceneryPosition* position, int kind, const GUID* id)
{
    unsigned index;
    unsigned length;

    if (!g_placedObjects) {
        ImportTable.api.link->memory_alloc(1, sizeof(PlacedObject), &g_placedObjects, 1);
    } else {
        ImportTable.api.link->memory_realloc(1, (g_placedObjectCount + 1) * sizeof(PlacedObject), &g_placedObjects);
    }

    g_placedObjects[g_placedObjectCount].kind = kind;
    g_placedObjects[g_placedObjectCount].position.lat.f = position->latitudeFraction;
    g_placedObjects[g_placedObjectCount].position.lat.i = position->latitude;
    g_placedObjects[g_placedObjectCount].position.lon.lo = position->longitudeFraction;
    g_placedObjects[g_placedObjectCount].position.lon.hi = position->longitude;
    g_placedObjects[g_placedObjectCount].position.alt.f = position->altitudeFraction;
    g_placedObjects[g_placedObjectCount].position.alt.i = position->altitude;

    if (kind == OBJECT_NONE) {
        g_placedObjects[g_placedObjectCount].data.parameters[0] = ((const unsigned*)id)[0];
        g_placedObjects[g_placedObjectCount].data.parameters[1] = ((const unsigned*)id)[1];
        g_placedObjects[g_placedObjectCount].data.parameters[2] = ((const unsigned*)id)[2];
        g_placedObjects[g_placedObjectCount].data.parameters[3] = ((const unsigned*)id)[3];
        index = FindObjectById(id);
        if (index == NO_OBJECT) {
            ImportTable.api.link->string_copy(g_placedObjects[g_placedObjectCount].text, "<UNKNOWN>");
        } else {
            ImportTable.api.link->string_copy(g_placedObjects[g_placedObjectCount].text, g_libraryObjects[index].name);
        }
    } else if (kind == OBJECT_RUNWAY) {
        ImportTable.api.link->string_copy(g_placedObjects[g_placedObjectCount].text, "RUNWAY");
    } else if (kind == OBJECT_BUILDING) {
        ImportTable.api.link->string_copy(g_placedObjects[g_placedObjectCount].text, "BUILDING");
    }

    if (!g_omitPositions) {
        ImportTable.api.link->string_concatenate(g_placedObjects[g_placedObjectCount].text, "  ");
        length = ImportTable.api.link->string_length(g_placedObjects[g_placedObjectCount].text);
        ImportTable.numeric.link->formatValue(
            &g_placedObjects[g_placedObjectCount].position.lat, FORMAT_LATITUDE,
            g_placedObjects[g_placedObjectCount].text + length);
        ImportTable.api.link->string_concatenate(g_placedObjects[g_placedObjectCount].text, "  ");
        length = ImportTable.api.link->string_length(g_placedObjects[g_placedObjectCount].text);
        ImportTable.numeric.link->formatValue(
            &g_placedObjects[g_placedObjectCount].position.lon, FORMAT_LONGITUDE,
            g_placedObjects[g_placedObjectCount].text + length);
    }

    g_placedObjectCount++;
    return &g_placedObjects[g_placedObjectCount - 1];
}

// Removes the object from the scenery file, and its latitude band if it is empty then.
// Returns 0 or -1.
// Original: BGL_EDIT.DLL 0x206a6e80
// FUNCTION: BGL_EDIT 0x206a6e80
int DeletePlacedObject(PlacedObject* object, int confirm)
{
    int bandRemoved = 0;
    // STRING: BGL_EDIT 0x206ab80c
    char question[] = "Confirm that you want to delete this object.\0";
    unsigned long size;
    AFILE* file;
    LatitudeBand* band;
    ObjectRecord* record;
    unsigned recordSize;

    if (confirm && g_confirmDelete) {
        if (ImportTable.utility.link->showMessage(BUTTON_YES | BUTTON_NO, ICON_WARNING,
                question, NULL, NULL, NULL, NULL, 0) != BUTTON_YES) {
            return -1;
        }
    }

    file = ReadSceneryFile(OPEN_READ_WRITE, &size);
    if (!file) {
        return -1;
    }

    band = (LatitudeBand*)(g_scenery + object->bandOffset);
    record = (ObjectRecord*)(g_scenery + object->recordOffset);
    recordSize = record->size;
    ImportTable.api.link->memory_copy(
        record, (unsigned char*)record + recordSize, size - recordSize - object->recordOffset);
    size -= recordSize;

    if (object->recordOffset == band->offset + object->bandsOffset && record->type == RECORD_END) {
        bandRemoved = 1;
        ImportTable.api.link->memory_copy(record, (unsigned char*)record + 1, size - object->recordOffset - 1);
        size--;
        recordSize++;
        ImportTable.api.link->memory_copy(band, band + 1, size - object->bandOffset - sizeof(LatitudeBand));
        size -= sizeof(LatitudeBand);
        if (object->bandOffset == object->bandsOffset && band->type == RECORD_END) {
            // Retail copies to the record instead of the band.
            ImportTable.api.link->memory_copy(record, (unsigned char*)band + 1, size - object->bandOffset - 1);
            size--;
            ((SceneryHeader*)g_scenery)->objects = 0;
        }
    }

    if (((SceneryHeader*)g_scenery)->objects) {
        for (band = (LatitudeBand*)(g_scenery + object->bandsOffset); band->type == RECORD_LATITUDE_BAND; band++) {
            if (band->offset + object->bandsOffset > object->recordOffset) {
                band->offset -= recordSize;
            }
            if (bandRemoved == 1) {
                band->offset -= sizeof(LatitudeBand);
            }
        }
    }

    ImportTable.api.link->file_size_set(file, size);
    ImportTable.api.link->file_write(file, g_scenery, size, NULL);
    ImportTable.api.link->file_close(file);
    ImportTable.api.link->memory_free(&g_scenery);
    g_sceneryChanged = 1;
    return 0;
}
