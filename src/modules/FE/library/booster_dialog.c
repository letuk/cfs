#include "library.h"
#include "module/imports.h"

typedef char CheckBoosterRow[sizeof(BoosterRow) == 0x80 && offsetof(BoosterRow, recommended) == 0x74 ? 1 : -1];

static int InitializeBoosters(void);
static int ApplyBoosters(void);
static int LoadBoosterRows(void);
static int SaveBoosterRows(void);
static int FreeBoosterRows(void);
static int AddBooster(BoosterDialog* dialog);
static int EditBooster(BoosterDialog* dialog);
static int RemoveBooster(BoosterDialog* dialog);
static int FlushBoosters(BoosterDialog* dialog);
static int BoosterCachePathField(void* control, void* dialog, int action);
static int BoosterSourcePathField(void* control, void* dialog, int action);
static int BoosterTitleField(void* control, void* dialog, int action);
static int BoosterDescriptionField(void* control, void* dialog, int action);

// GLOBAL: FE 0x20743140
static BoosterDialog g_boosterDialog = {
    0, AcceptLibraryDialog, AddBooster, EditBooster, RemoveBooster, FlushBoosters, BoosterHelp
};
// GLOBAL: FE 0x20743170
RecordTable g_boosterRows = {0, 0, 32, sizeof(BoosterRow)};
// GLOBAL: FE 0x20744860
static LibraryBooster g_boosterRecord;
// GLOBAL: FE 0x20744c70
static BoosterRow g_row;
// GLOBAL: FE 0x20744cf0
static int g_flushBoosters;
// GLOBAL: FE 0x20743190
static DialogField g_boosterFields[] = {
    {DIALOG_EDIT, offsetof(BoosterRow, cachePath), DIALOG_CALLBACK, BoosterCachePathField, 0},
    {DIALOG_EDIT, offsetof(BoosterRow, sourcePath), DIALOG_CALLBACK, BoosterSourcePathField, 0},
    {DIALOG_EDIT, offsetof(BoosterRow, title), DIALOG_CALLBACK, BoosterTitleField, 0},
    {DIALOG_EDIT, offsetof(BoosterRow, description), DIALOG_CALLBACK, BoosterDescriptionField, 0},
    {DIALOG_FLAG, offsetof(BoosterRow, option), DIALOG_CHOICE_CHAR, &g_boosterRecord.unknown200, 0},
    {DIALOG_VALUE, offsetof(BoosterRow, sizeError), DIALOG_VALUE_SHORT, &g_boosterRecord.cacheSize, 0},
    {DIALOG_INT, offsetof(BoosterRow, recommended), DIALOG_VALUE_SHORT, &g_boosterRecord.recommendedSize, 0},
    {DIALOG_CHOICE, offsetof(BoosterRow, flushPolicy), DIALOG_CHOICE_CHAR, &g_boosterRecord.flushPolicy, 0}
};

// Original: FE.DLL 0x20738be0
// FUNCTION: FE 0x20738be0
int ShowBoosterDialog(int* result)
{
    int error;

    *result = 0;
    error = InitializeBoosters();
    if (!error) {
        error = ImportTable.api.link->dialog_show(0x13080006, &g_boosterDialog);
        if (!error) {
            if (g_boosterDialog.result == 1)
                error = ApplyBoosters();
            if (!error)
                error = FreeBoosterRows();
        }
    }
    ImportTable.api.link->table_delete_all(&g_boosterRows);
    *result = g_boosterDialog.result;
    return error;
}

// Original: FE.DLL 0x20738c50
// FUNCTION: FE 0x20738c50
static int InitializeBoosters(void)
{
    g_boosterDialog.rows = NULL;
    g_boosterDialog.count = 0;
    g_boosterDialog.world = g_worldTitle;
    g_boosterDialog.result = 0;
    if (LoadBoosterRows())
        return -1;
    g_boosterDialog.rows = g_boosterRows.records;
    g_flushBoosters = 0;
    g_boosterDialog.count = g_boosterRows.count;
    return 0;
}

// Original: FE.DLL 0x20738ca0
// FUNCTION: FE 0x20738ca0
static int ApplyBoosters(void)
{
    if (SaveBoosterRows())
        return -1;
    if (g_flushBoosters)
        ImportTable.global.state->database_reinterrogate |= 0x10;
    return 0;
}

// Original: FE.DLL 0x20738cd0
// FUNCTION: FE 0x20738cd0
static int LoadBoosterRows(void)
{
    unsigned count = g_boosterTable->count;
    LibraryBooster* record = g_boosterTable->records;
    unsigned i = 0;

    FreeBoosterRows();
    ImportTable.api.link->table_delete_all(&g_boosterRows);
    for (; i < count; ++i, ++record) {
        BoosterRow* row;
        if (ImportTable.api.link->memory_copy(&g_boosterRecord, record, sizeof(g_boosterRecord)))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 261, (void**)&g_row.sourcePath.text, 1))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 261, (void**)&g_row.cachePath.text, 1))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&g_row.title.text, 1))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&g_row.description.text, 1))
            return -1;
        ImportTable.utilities.link->writeDialogFields(g_boosterFields, 8, &g_row);
        row = ImportTable.api.link->table_create_entry(&g_boosterRows);
        if (ImportTable.api.link->memory_copy(row, &g_row, sizeof(g_row)))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20738e00
// FUNCTION: FE 0x20738e00
static int SaveBoosterRows(void)
{
    unsigned count = g_boosterDialog.count;
    BoosterRow* row = g_boosterDialog.rows;
    unsigned i = 0;

    ImportTable.api.link->table_delete_all(g_boosterTable);
    for (; i < count; ++i, ++row) {
        LibraryBooster* record;
        if (ImportTable.api.link->memory_copy(&g_row, row, sizeof(g_row)))
            return -1;
        ImportTable.utilities.link->readDialogFields(g_boosterFields, 8, &g_row, 0);
        record = ImportTable.api.link->table_create_entry(g_boosterTable);
        if (ImportTable.api.link->memory_copy(record, &g_boosterRecord, sizeof(g_boosterRecord)))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20738ea0
// FUNCTION: FE 0x20738ea0
static int BoosterTitleField(void* control, void* dialog, int action)
{
    if (action == DIALOG_FIELD_SHOW) {
        ImportTable.api.link->string_copy(g_row.title.text, g_boosterRecord.title);
        g_row.title.size = 256;
    }
    return 0;
}

// Original: FE.DLL 0x20738ed0
// FUNCTION: FE 0x20738ed0
static int BoosterDescriptionField(void* control, void* dialog, int action)
{
    if (action == DIALOG_FIELD_SHOW) {
        ImportTable.api.link->string_copy(g_row.description.text, g_boosterRecord.description);
        g_row.description.size = 256;
    }
    return 0;
}

// Original: FE.DLL 0x20738f00
// FUNCTION: FE 0x20738f00
static int BoosterCachePathField(void* control, void* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_SHOW:
        ImportTable.api.link->string_copy(g_row.cachePath.text, g_boosterRecord.cachePath);
        g_row.cachePath.size = 260;
        break;
    case DIALOG_FIELD_STORE:
        ImportTable.api.link->string_copy(g_boosterRecord.cachePath, g_row.cachePath.text);
        break;
    }
    return 0;
}

// Original: FE.DLL 0x20738f50
// FUNCTION: FE 0x20738f50
static int BoosterSourcePathField(void* control, void* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_SHOW:
        ImportTable.api.link->string_copy(g_row.sourcePath.text, g_boosterRecord.sourcePath);
        g_row.sourcePath.size = 260;
        break;
    case DIALOG_FIELD_STORE:
        ImportTable.api.link->string_copy(g_boosterRecord.sourcePath, g_row.sourcePath.text);
        break;
    }
    return 0;
}

// Original: FE.DLL 0x20738fa0
// FUNCTION: FE 0x20738fa0
static int FreeBoosterRows(void)
{
    BoosterRow* rows = g_boosterRows.records;
    unsigned i = g_boosterRows.count;

    while (i-- > 0) {
        BoosterRow* row = &rows[i];
        if (row->title.text && ImportTable.api.link->memory_free((void**)&row->title.text))
            return -1;
        if (row->description.text && ImportTable.api.link->memory_free((void**)&row->description.text))
            return -1;
        if (row->cachePath.text && ImportTable.api.link->memory_free((void**)&row->cachePath.text))
            return -1;
        if (row->sourcePath.text && ImportTable.api.link->memory_free((void**)&row->sourcePath.text))
            return -1;
    }
    g_boosterDialog.count = 0;
    g_boosterDialog.rows = NULL;
    return 0;
}

// Original: FE.DLL 0x20739050
// FUNCTION: FE 0x20739050
static int AddBooster(BoosterDialog* dialog)
{
    BoosterRow row;
    int result;

    if (ImportTable.api.link->memory_set(&row, 0, sizeof(row)))
        return -1;
    row.title.size = 256;
    if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row.title.text, 1))
        return -1;
    row.description.size = 256;
    if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row.description.text, 1))
        return -1;
    row.sourcePath.size = 260;
    if (ImportTable.api.link->memory_alloc(5, 261, (void**)&row.sourcePath.text, 1))
        return -1;
    row.cachePath.size = 260;
    if (ImportTable.api.link->memory_alloc(5, 261, (void**)&row.cachePath.text, 1))
        return -1;
    if (ShowAddBoosterDialog(dialog->world, &row, &result, dialog))
        return -1;
    if (result) {
        BoosterRow* entry = ImportTable.api.link->table_create_entry(&g_boosterRows);
        if (ImportTable.api.link->memory_copy(entry, &row, sizeof(row)))
            return -1;
        dialog->count = g_boosterRows.count;
        dialog->selected = dialog->count - 1;
        dialog->rows = g_boosterRows.records;
    } else {
        if (ImportTable.api.link->memory_free((void**)&row.title.text))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&row.description.text))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&row.sourcePath.text))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&row.cachePath.text))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x20739270
// FUNCTION: FE 0x20739270
static int EditBooster(BoosterDialog* dialog)
{
    BoosterRow* row = &dialog->rows[dialog->selected];
    int result;

    if (dialog->selected >= dialog->count)
        return -1;
    return ShowEditBoosterDialog(dialog->world, row, &result, dialog) ? -1 : 0;
}

// Original: FE.DLL 0x207392b0
// FUNCTION: FE 0x207392b0
static int RemoveBooster(BoosterDialog* dialog)
{
    if (dialog->selected >= dialog->count)
        return -1;
    if (ImportTable.utilities.link->message(6, 1, (char*)0xf44a, NULL, NULL, NULL, NULL, NULL) & 2) {
        ImportTable.api.link->table_delete_entry(&g_boosterRows, &dialog->rows[dialog->selected]);
        dialog->count = g_boosterRows.count;
    }
    return 0;
}

// Original: FE.DLL 0x20739320
// FUNCTION: FE 0x20739320
static int FlushBoosters(BoosterDialog* dialog)
{
    if (ImportTable.utilities.link->message(2, 1, (char*)0xf449, NULL, NULL, NULL, NULL, NULL) & 2)
        g_flushBoosters = 1;
    return 0;
}

// Original: FE.DLL 0x20739360
// FUNCTION: FE 0x20739360
int IsDuplicateBoosterSource(char* path, int action, BoosterDialog* dialog)
{
    int i = dialog->count;

    while (i > 0) {
        --i;
        if ((i != dialog->selected || action == BOOSTER_ADD) &&
            !ImportTable.api.link->string_compare_ignore_case(dialog->rows[i].sourcePath.text, path))
            return 1;
    }
    return 0;
}

// Original: FE.DLL 0x207393d0
// FUNCTION: FE 0x207393d0
int IsDuplicateBoosterCache(char* path, int action, BoosterDialog* dialog)
{
    int i = dialog->count;

    while (i > 0) {
        --i;
        if ((i != dialog->selected || action == BOOSTER_ADD) &&
            !ImportTable.api.link->string_compare_ignore_case(dialog->rows[i].cachePath.text, path))
            return 1;
    }
    return 0;
}
