#include "library/library.h"

typedef struct AreaDialog {
    int result;
    int (*accept)(void*);
    int (*add)(struct AreaDialog*);
    int (*edit)(struct AreaDialog*);
    int (*remove)(struct AreaDialog*);
    int (*search)(struct AreaDialog*);
    int (*arrange)(struct AreaDialog*);
    int (*help)(void);
    char* world;
    int count;
    AreaRow* rows;
    int selected;
} AreaDialog;

int InitializeAreaDialog(void);
int ApplyAreaDialog(void);
int LoadAreaRows(void);
int StoreAreaRows(void);
int AreaPathField(DialogEdit* edit, void* dialog, int action);
int AreaTitleField(DialogEdit* edit, void* dialog, int action);
int FreeAreaRows(void);
int AddArea(AreaDialog* dialog);
int EditArea(AreaDialog* dialog);
int DeleteArea(AreaDialog* dialog);
int SearchAreas(AreaDialog* dialog);
int ArrangeLayers(AreaDialog* dialog);
int AreaHelp(void);
int ShowAreaSearch(char* world, AreaRow* rows, int count);

// GLOBAL: FE 0x207441d8
RecordTable g_areaRows;
// GLOBAL: FE 0x207441f8
char g_areaDialogText[256];
// GLOBAL: FE 0x20743000
AreaDialog g_areaDialog = {
    0, AcceptLibraryDialog, AddArea, EditArea, DeleteArea, SearchAreas,
    ArrangeLayers, AreaHelp, g_areaDialogText
};

// GLOBAL: FE 0x207460c0
LibraryArea g_dialogAreaRecord;
// GLOBAL: FE 0x207462e0
AreaRow g_currentAreaRow;
// GLOBAL: FE 0x20743030
DialogField g_areaFields[] = {
    { DIALOG_EDIT, offsetof(AreaRow, path), DIALOG_CALLBACK, AreaPathField },
    { DIALOG_EDIT, offsetof(AreaRow, title), DIALOG_CALLBACK, AreaTitleField },
    { DIALOG_CHOICE, offsetof(AreaRow, type), DIALOG_CHOICE_CHAR, &g_dialogAreaRecord.type },
    { DIALOG_FLAG, offsetof(AreaRow, active), 0x41100001, &g_dialogAreaRecord.flags },
    { DIALOG_FLAG, offsetof(AreaRow, required), 0x41100002, &g_dialogAreaRecord.flags }
};

// Original: FE.DLL 0x20737890
// FUNCTION: FE 0x20737890
int ShowAreaDialog(int* result)
{
    int error;
    *result = 0;
    g_areaRows.count = 0;
    g_areaRows.capacity = 0;
    g_areaRows.growth = 32;
    g_areaRows.recordSize = sizeof(AreaRow);
    g_areaRows.iterationDepth = 0;
    g_areaRows.hasPendingRemovals = 0;
    g_areaRows.records = NULL;

    error = InitializeAreaDialog();
    if (!error)
        g_areaDialog.world = g_worldTitle;
    if (!error)
        error = ImportTable.api.link->dialog_show(0x13080001, &g_areaDialog);
    if (!error)
        *result = g_areaDialog.result;
    if (!error && g_areaDialog.result == 1)
        error = ApplyAreaDialog();
    if (!error)
        error = FreeAreaRows();
    ImportTable.api.link->table_deinit(&g_areaRows);
    return error;
}

// Original: FE.DLL 0x20737950
// FUNCTION: FE 0x20737950
int InitializeAreaDialog(void)
{
    if (LoadAreaRows())
        return -1;
    g_areaDialog.count = g_areaRows.count;
    g_areaDialog.rows = g_areaRows.records;
    g_areaDialog.selected = 0;
    g_areaDialog.result = 0;
    return 0;
}

// Original: FE.DLL 0x20737980
// FUNCTION: FE 0x20737980
int ApplyAreaDialog(void)
{
    return StoreAreaRows() ? -1 : 0;
}

// Original: FE.DLL 0x20737990
// FUNCTION: FE 0x20737990
int LoadAreaRows(void)
{
    unsigned count = g_areaTable->count;
    LibraryArea* areas = g_areaTable->records;
    unsigned i;
    for (i = 0; i < count; ++i) {
        AreaRow* row;
        if (ImportTable.api.link->memory_copy(&g_dialogAreaRecord, &areas[i], sizeof(LibraryArea)))
            return -1;
        row = ImportTable.api.link->table_create_entry(&g_areaRows);
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&g_currentAreaRow.title.text, 1))
            return -1;
        // Retail also allocates 257 bytes for the MAX_PATH field.
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&g_currentAreaRow.path.text, 1))
            return -1;
        ImportTable.utilities.link->writeDialogFields(g_areaFields, 5, &g_currentAreaRow);
        if (ImportTable.api.link->memory_copy(row, &g_currentAreaRow, sizeof(AreaRow)))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20737a70
// FUNCTION: FE 0x20737a70
int StoreAreaRows(void)
{
    unsigned count = g_areaDialog.count;
    AreaRow* rows = g_areaDialog.rows;
    unsigned i = 0;
    ImportTable.api.link->table_delete_all(g_areaTable);
    for (; i < count; ++i) {
        LibraryArea* area;
        if (ImportTable.api.link->memory_copy(&g_currentAreaRow, &rows[i], sizeof(AreaRow)))
            return -1;
        ImportTable.utilities.link->readDialogFields(g_areaFields, 5, &g_currentAreaRow, 0);
        area = ImportTable.api.link->table_create_entry(g_areaTable);
        if (ImportTable.api.link->memory_copy(area, &g_dialogAreaRecord, sizeof(LibraryArea)))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20737b10
// FUNCTION: FE 0x20737b10
int AreaPathField(DialogEdit* edit, void* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_STORE:
        ImportTable.api.link->string_copy(g_dialogAreaRecord.path, g_currentAreaRow.path.text);
        break;
    case DIALOG_FIELD_SHOW:
        ImportTable.api.link->string_copy(g_currentAreaRow.path.text, g_dialogAreaRecord.path);
        g_currentAreaRow.path.size = sizeof(g_dialogAreaRecord.path);
        break;
    case DIALOG_FIELD_CHECK:
        break;
    default:
        return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20737b70
// FUNCTION: FE 0x20737b70
int AreaTitleField(DialogEdit* edit, void* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_STORE:
        ImportTable.api.link->string_copy(g_dialogAreaRecord.title, g_currentAreaRow.title.text);
        break;
    case DIALOG_FIELD_SHOW:
        ImportTable.api.link->string_copy(g_currentAreaRow.title.text, g_dialogAreaRecord.title);
        g_currentAreaRow.title.size = sizeof(g_dialogAreaRecord.title);
        break;
    case DIALOG_FIELD_CHECK:
        break;
    default:
        return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20737bd0
// FUNCTION: FE 0x20737bd0
int FreeAreaRows(void)
{
    AreaRow* rows = g_areaRows.records;
    unsigned i = g_areaRows.count;
    while (i) {
        --i;
        if (rows[i].path.text && ImportTable.api.link->memory_free((void**)&rows[i].path.text))
            return -1;
        if (rows[i].title.text && ImportTable.api.link->memory_free((void**)&rows[i].title.text))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20737c40
// FUNCTION: FE 0x20737c40
int AddArea(AreaDialog* dialog)
{
    int accepted;
    unsigned layer;
    int error;
    AreaRow* row = ImportTable.api.link->table_create_entry(&g_areaRows);
    if (ImportTable.api.link->memory_set(row, 0, sizeof(AreaRow)))
        return -1;
    dialog->rows = g_areaRows.records;
    row->title.size = 256;
    if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row->title.text, 1))
        return -1;
    // Retail writes the path limit to the title control a second time.
    row->title.size = MAX_PATH;
    if (ImportTable.api.link->memory_alloc(5, MAX_PATH + 1, (void**)&row->path.text, 1))
        return -1;

    error = ShowAddAreaDialog(dialog->world, dialog->count, dialog->rows, &accepted, row, &layer);
    if (!error && accepted) {
        MoveLibraryRecord(dialog->count, layer - 1, dialog->rows, sizeof(AreaRow));
        dialog->count = g_areaRows.count;
    } else {
        if (ImportTable.api.link->memory_free((void**)&row->title.text))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&row->path.text))
            return -1;
        ImportTable.api.link->table_delete_entry(&g_areaRows, row);
        dialog->rows = g_areaRows.records;
        dialog->count = g_areaRows.count;
        if (dialog->selected == g_areaRows.count)
            --dialog->selected;
    }
    return error;
}

// Original: FE.DLL 0x20737dc0
// FUNCTION: FE 0x20737dc0
int EditArea(AreaDialog* dialog)
{
    AreaRow copy;
    AreaRow* row;
    int accepted;
    int error;
    unsigned layer;
    if (dialog->selected >= dialog->count)
        return -1;
    row = &dialog->rows[dialog->selected];
    if (ImportTable.api.link->memory_copy(&copy, row, sizeof(AreaRow)))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 256, (void**)&copy.title.text, 1))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, MAX_PATH, (void**)&copy.path.text, 1))
        return -1;
    ImportTable.api.link->string_copy(copy.title.text, row->title.text);
    ImportTable.api.link->string_copy(copy.path.text, row->path.text);
    error = ShowEditAreaDialog(dialog->world, dialog->count, dialog->rows, &accepted,
        &copy, dialog->selected + 1, &layer);
    if (!error && accepted) {
        char* title = row->title.text;
        char* path = row->path.text;
        if (ImportTable.api.link->memory_copy(row, &copy, sizeof(AreaRow)))
            return -1;
        ImportTable.api.link->string_copy(title, row->title.text);
        ImportTable.api.link->string_copy(path, row->path.text);
        row->title.text = title;
        row->path.text = path;
        MoveLibraryRecord(dialog->selected, layer - 1, g_areaDialog.rows, sizeof(AreaRow));
        g_areaDialog.count = g_areaRows.count;
    }
    if (ImportTable.api.link->memory_free((void**)&copy.title.text))
        return -1;
    if (ImportTable.api.link->memory_free((void**)&copy.path.text))
        return -1;
    return error;
}

// Original: FE.DLL 0x20737fa0
// FUNCTION: FE 0x20737fa0
int DeleteArea(AreaDialog* dialog)
{
    if (dialog->selected >= dialog->count)
        return -1;
    if (dialog->rows[dialog->selected].required.value)
        return -1;
    if (ImportTable.utilities.link->message(6, 1, MAKEINTRESOURCE(0xf44b), "\n\n",
            dialog->rows[dialog->selected].title.text, NULL, NULL, NULL) & 2) {
        if (dialog->rows[dialog->selected].title.text &&
            ImportTable.api.link->memory_free((void**)&dialog->rows[dialog->selected].title.text))
            return -1;
        if (dialog->rows[dialog->selected].path.text &&
            ImportTable.api.link->memory_free((void**)&dialog->rows[dialog->selected].path.text))
            return -1;
        ImportTable.api.link->table_delete_entry(&g_areaRows, &dialog->rows[dialog->selected]);
        dialog->rows = g_areaRows.records;
        dialog->count = g_areaRows.count;
    }
    return 0;
}

// Original: FE.DLL 0x20738090
// FUNCTION: FE 0x20738090
int SearchAreas(AreaDialog* dialog)
{
    return ShowAreaSearch(dialog->world, dialog->rows, dialog->count);
}

// Original: FE.DLL 0x207380b0
// FUNCTION: FE 0x207380b0
int ArrangeLayers(AreaDialog* dialog)
{
    return ShowLayerDialog(dialog->world, dialog->rows, dialog->count);
}

// Original: FE.DLL 0x207380d0
// FUNCTION: FE 0x207380d0
int InsertAreaRow(void* row, unsigned layer, void** rows, unsigned* count)
{
    AreaRow* source = row;
    AreaRow* dest = ImportTable.api.link->table_create_entry(&g_areaRows);
    if (ImportTable.api.link->memory_copy(dest, source, sizeof(AreaRow)))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 256, (void**)&dest->title.text, 1))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, MAX_PATH, (void**)&dest->path.text, 1))
        return -1;
    ImportTable.api.link->string_copy(dest->path.text, source->path.text);
    ImportTable.api.link->string_copy(dest->title.text, source->title.text);
    g_areaDialog.rows = g_areaRows.records;
    g_areaDialog.count = g_areaRows.count;
    *rows = g_areaDialog.rows;
    *count = g_areaDialog.count;
    return MoveLibraryRecord(g_areaDialog.count - 1, layer - 1, g_areaDialog.rows, sizeof(AreaRow));
}

// Original: FE.DLL 0x207381c0
// FUNCTION: FE 0x207381c0
int AreaHelp(void)
{
    ImportTable.api.link->application_event(0x1687, 0);
    return 0;
}

typedef struct SearchDialog {
    int result;
    int (*actions[6])(void*);
    int (*help)(void);
    char* world;
    DialogEdit path;
    DialogEdit title;
    DialogValue type;
    DialogValue active;
    DialogValue required;
    int layerError;
    unsigned layer;
    int driveCount;
    int selected;
    char (*drives)[4];
    int addFile;
    int addDirectory;
    int nextFile;
    int nextDirectory;
} SearchDialog;

int InitializeAreaSearch(void);
int ValidateAreaSearch(void* dialog);

// GLOBAL: FE 0x207442f8
unsigned g_searchAreaCount;
// GLOBAL: FE 0x20744510
void* g_searchAreaRows;
// GLOBAL: FE 0x20744518
RecordTable g_searchDrives;
// GLOBAL: FE 0x20744538
char g_searchTitle[256];
// GLOBAL: FE 0x20744640
char g_searchPath[MAX_PATH];
// GLOBAL: FE 0x20744850
FoundFile* g_searchFiles;
// GLOBAL: FE 0x20744854
unsigned g_searchFileCount;
// GLOBAL: FE 0x20744858
unsigned g_searchIndex;
// GLOBAL: FE 0x2074485c
int g_duplicateArea;

// GLOBAL: FE 0x207430a8
SearchDialog g_areaSearchDialog = {
    0, { ValidateAreaSearch, AddSearchResult, AddSearchDirectory, SearchDrive,
        NextSearchFile, NextSearchDirectory }, AreaSearchHelp, NULL,
    { 0, g_searchPath, MAX_PATH }, { 0, g_searchTitle, 256 },
    { 0, 10 }, { 0 }, { 0 }, 0, 1
};

// Original: FE.DLL 0x207381e0
// FUNCTION: FE 0x207381e0
int ShowAreaSearch(char* world, AreaRow* rows, int count)
{
    int error;
    g_searchDrives.count = 0;
    g_searchDrives.capacity = 0;
    g_searchDrives.growth = 32;
    g_searchDrives.recordSize = 4;
    g_searchDrives.iterationDepth = 0;
    g_searchDrives.hasPendingRemovals = 0;
    g_searchDrives.records = NULL;
    g_searchAreaRows = rows;
    g_searchAreaCount = count;
    error = InitializeAreaSearch();
    if (!error)
        g_areaSearchDialog.world = world;
    if (!error)
        error = ImportTable.api.link->dialog_show(0x13080002, &g_areaSearchDialog);
    if (!error && g_areaSearchDialog.result == 1)
        error = FinishAreaEdit();
    if (!error && g_searchFiles)
        error = ImportTable.api.link->memory_free((void**)&g_searchFiles);
    ImportTable.api.link->table_deinit(&g_searchDrives);
    return error;
}

// Original: FE.DLL 0x207382b0
// FUNCTION: FE 0x207382b0
int InitializeAreaSearch(void)
{
    if (g_searchFiles && ImportTable.api.link->memory_free((void**)&g_searchFiles))
        return -1;
    g_searchFileCount = 0;
    g_searchIndex = 0;
    g_areaSearchDialog.selected = 0;
    g_areaSearchDialog.addFile = 0;
    g_areaSearchDialog.addDirectory = 0;
    g_areaSearchDialog.nextFile = 0;
    g_areaSearchDialog.nextDirectory = 0;
    BuildSearchDriveList();
    g_areaSearchDialog.type.value = 10;
    g_areaSearchDialog.path.text[0] = 0;
    g_areaSearchDialog.title.text[0] = 0;
    g_areaSearchDialog.active.value = 0;
    g_areaSearchDialog.type.status = 0;
    g_areaSearchDialog.path.status = 0;
    g_areaSearchDialog.title.status = 0;
    g_areaSearchDialog.active.status = 0;
    g_areaSearchDialog.required.value = 0;
    g_areaSearchDialog.driveCount = g_searchDrives.count;
    g_areaSearchDialog.drives = g_searchDrives.records;
    return 0;
}

// Original: FE.DLL 0x20738360
// FUNCTION: FE 0x20738360
int ValidateAreaSearch(void* dialog)
{
    SearchDialog* search = dialog;
    int error = 0;
    if (g_duplicateArea) {
        search->path.status = 0x1006;
        error = -1;
    }
    return error;
}
