#include "library.h"
#include "module/imports.h"

typedef struct BoosterEditor {
    int result;
    int (*validate)(struct BoosterEditor*);
    int (*help)(void);
    char* world;
    BoosterRow* row;
    BoosterDialog* parent;
} BoosterEditor;

static int InitializeEditBooster(BoosterRow* row);
static int ValidateEditBooster(BoosterEditor* dialog);
static int ApplyBoosterEdit(BoosterRow* row);
static int FreeBoosterEdit(void);
static int InitializeAddBooster(void);
static int ValidateAddBooster(BoosterEditor* dialog);

// GLOBAL: FE 0x20743230
static BoosterEditor g_editBooster = {0, ValidateEditBooster, BoosterHelp};
// GLOBAL: FE 0x20743260
static BoosterEditor g_addBooster = {0, ValidateAddBooster, BoosterHelp};
// GLOBAL: FE 0x20746040
static BoosterRow g_editRow;
// GLOBAL: FE 0x20744cf8
static unsigned g_editMinimum;
// GLOBAL: FE 0x20744cfc
static unsigned g_editMaximum;
// GLOBAL: FE 0x20744d00
static char g_editMinimumText[16];
// GLOBAL: FE 0x20744d10
static char g_editMaximumText[16];
// GLOBAL: FE 0x20744d20
static char g_editDescription[257];
// GLOBAL: FE 0x20744e28
static unsigned g_addMinimum;
// GLOBAL: FE 0x20744e2c
static unsigned g_addMaximum;
// GLOBAL: FE 0x20744e30
static char g_addDescription[257];
// GLOBAL: FE 0x20744f38
static char g_addMinimumText[16];
// GLOBAL: FE 0x20744f48
static char g_addMaximumText[16];

// Original: FE.DLL 0x20739440
// FUNCTION: FE 0x20739440
int ShowEditBoosterDialog(char* world, BoosterRow* row, int* result, BoosterDialog* parent)
{
    int error;

    g_editBooster.world = world;
    g_editBooster.row = &g_editRow;
    g_editBooster.parent = parent;
    *result = 0;
    error = InitializeEditBooster(row);
    if (!error) {
        error = ImportTable.api.link->dialog_show(0x13080007, &g_editBooster);
        if (!error) {
            if (g_editBooster.result) {
                *result = 1;
                error = ApplyBoosterEdit(row);
            }
            if (!error)
                error = FreeBoosterEdit();
        }
    }
    return error;
}

// Original: FE.DLL 0x207394c0
// FUNCTION: FE 0x207394c0
static int InitializeEditBooster(BoosterRow* row)
{
    g_editBooster.result = 0;
    if (ImportTable.api.link->memory_copy(&g_editRow, row, sizeof(g_editRow)))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 261, (void**)&g_editRow.sourcePath.text, 1))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 261, (void**)&g_editRow.cachePath.text, 1))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 261, (void**)&g_editRow.title.text, 1))
        return -1;
    if (ImportTable.api.link->memory_alloc(5, 257, (void**)&g_editRow.description.text, 1))
        return -1;
    ImportTable.api.link->string_copy(g_editRow.sourcePath.text, row->sourcePath.text);
    ImportTable.api.link->string_copy(g_editRow.cachePath.text, row->cachePath.text);
    ImportTable.api.link->string_copy(g_editRow.title.text, row->title.text);
    ImportTable.api.link->string_copy(g_editRow.description.text, row->description.text);
    g_editRow.unknown60[0] = 0;
    g_editRow.unknown60[1] = 0;
    g_editRow.unknown60[2] = 0;
    g_editRow.minimum = g_editMinimumText;
    g_editRow.maximum = g_editMaximumText;
    ImportTable.api.link->string_copy(g_editDescription, row->description.text);
    g_editMinimum = row->recommended;
    g_editMaximum = row->recommended * 5 / 2;
    return 0;
}

// Original: FE.DLL 0x20739640
// FUNCTION: FE 0x20739640
static int ValidateEditBooster(BoosterEditor* dialog)
{
    int error = 0;

    dialog->row->sizeError = 0;
    g_editMaximum = dialog->row->recommended * 5 / 2;
    if (dialog->row->size < g_editMinimum) {
        dialog->row->sizeError = 5;
        error = -1;
    }
    if (dialog->row->size > g_editMaximum) {
        dialog->row->sizeError = DIALOG_ERROR_ABOVE_RANGE;
        error = -1;
    }

    dialog->row->cachePath.status = 0;
    if (ImportTable.api.link->file_path_valid(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!IsLibraryDriveValid(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (IsDuplicateBoosterCache(dialog->row->cachePath.text, BOOSTER_EDIT, dialog->parent)) {
        error = -1;
        dialog->row->cachePath.status = 0x1006;
    }
    if (!BoosterInformationExists(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateSceneryDirectory(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateTextureDirectory(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }

    dialog->row->sourcePath.status = 0;
    if (!IsLibraryDriveValid(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    if (ImportTable.api.link->file_path_valid(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    // Retail marks duplicate sources without changing the return code.
    if (IsDuplicateBoosterSource(dialog->row->sourcePath.text, BOOSTER_EDIT, dialog->parent))
        dialog->row->sourcePath.status = 0x1006;

    if (!dialog->row->cachePath.status) {
        ReadBoosterInformation(dialog->row->cachePath.text, dialog->row->title.text,
                               dialog->row->description.text, &dialog->row->recommended);
        if (ImportTable.api.link->string_compare(g_editDescription, dialog->row->description.text)) {
            dialog->row->size = dialog->row->recommended;
            dialog->row->sizeError = 0;
            g_editMinimum = dialog->row->recommended;
            g_editMaximum = dialog->row->recommended * 5 / 2;
        }
    } else {
        ImportTable.api.link->string_copy(dialog->row->title.text, dialog->row->sourcePath.text);
        ImportTable.api.link->resource_string_get(0xf448, dialog->row->description.text, 256);
        dialog->row->recommended = 1000;
        dialog->row->size = 1000;
        dialog->row->sizeError = 0;
        g_editMinimum = 1000;
        g_editMaximum = 2500;
    }
    ImportTable.api.link->string_copy(g_editDescription, dialog->row->description.text);
    ImportTable.numeric.link->formatValue(&g_editMinimum, 0x1001b, g_editMinimumText);
    ImportTable.numeric.link->formatValue(&g_editMaximum, 0x1001b, g_editMaximumText);
    return error;
}

// Original: FE.DLL 0x207398e0
// FUNCTION: FE 0x207398e0
static int ApplyBoosterEdit(BoosterRow* row)
{
    char* cachePath = row->cachePath.text;
    char* sourcePath = row->sourcePath.text;
    char* title = row->title.text;
    char* description = row->description.text;

    if (ImportTable.api.link->memory_copy(row, &g_editRow, sizeof(*row)))
        return -1;
    row->cachePath.text = cachePath;
    row->sourcePath.text = sourcePath;
    row->title.text = title;
    row->description.text = description;
    ImportTable.api.link->string_copy(row->cachePath.text, g_editRow.cachePath.text);
    ImportTable.api.link->string_copy(row->sourcePath.text, g_editRow.sourcePath.text);
    ImportTable.api.link->string_copy(row->title.text, g_editRow.title.text);
    ImportTable.api.link->string_copy(row->description.text, g_editRow.description.text);
    return 0;
}

// Original: FE.DLL 0x20739990
// FUNCTION: FE 0x20739990
static int FreeBoosterEdit(void)
{
    if (ImportTable.api.link->memory_free((void**)&g_editRow.sourcePath.text))
        return -1;
    if (ImportTable.api.link->memory_free((void**)&g_editRow.cachePath.text))
        return -1;
    if (ImportTable.api.link->memory_free((void**)&g_editRow.title.text))
        return -1;
    if (ImportTable.api.link->memory_free((void**)&g_editRow.description.text))
        return -1;
    return 0;
}

// Original: FE.DLL 0x207399f0
// FUNCTION: FE 0x207399f0
int BoosterHelp(void)
{
    ImportTable.api.link->application_event(0x168c, 0);
    return 0;
}

// Original: FE.DLL 0x20739a10
// FUNCTION: FE 0x20739a10
int ShowAddBoosterDialog(char* world, BoosterRow* row, int* result, BoosterDialog* parent)
{
    int error;

    *result = 0;
    g_addBooster.world = world;
    g_addBooster.row = row;
    g_addBooster.parent = parent;
    error = InitializeAddBooster();
    if (!error) {
        error = ImportTable.api.link->dialog_show(0x13080008, &g_addBooster);
        if (!error && g_addBooster.result)
            error = FinishAreaEdit();
    }
    *result = g_addBooster.result;
    return error;
}

// Original: FE.DLL 0x20739a80
// FUNCTION: FE 0x20739a80
static int InitializeAddBooster(void)
{
    g_addBooster.result = 0;
    g_addBooster.row->option.value = 0;
    g_addBooster.row->size = 1000;
    g_addBooster.row->recommended = 1000;
    g_addBooster.row->flushPolicy.value = 0;
    ImportTable.api.link->resource_string_get(0xf448, g_addBooster.row->description.text, 256);
    g_addBooster.row->title.status = 0;
    g_addBooster.row->description.status = 0;
    g_addBooster.row->sourcePath.status = 0;
    g_addBooster.row->cachePath.status = 0;
    g_addBooster.row->option.status = 0;
    g_addBooster.row->sizeError = 0;
    g_addBooster.row->flushPolicy.status = 0;
    g_addBooster.row->unknown60[0] = 0;
    g_addBooster.row->unknown60[1] = 0;
    g_addBooster.row->unknown60[2] = 0;
    g_addBooster.row->minimum = g_addMinimumText;
    g_addBooster.row->maximum = g_addMaximumText;
    return 0;
}

// Original: FE.DLL 0x20739b50
// FUNCTION: FE 0x20739b50
static int ValidateAddBooster(BoosterEditor* dialog)
{
    int error = 0;

    dialog->row->sizeError = 0;
    g_addMaximum = dialog->row->recommended * 5 / 2;
    if (dialog->row->size < g_addMinimum) {
        dialog->row->sizeError = 5;
        error = -1;
    }
    if (dialog->row->size > g_addMaximum) {
        dialog->row->sizeError = DIALOG_ERROR_ABOVE_RANGE;
        error = -1;
    }

    dialog->row->cachePath.status = 0;
    if (ImportTable.api.link->file_path_valid(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!IsLibraryDriveValid(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (IsDuplicateBoosterCache(dialog->row->cachePath.text, BOOSTER_ADD, dialog->parent)) {
        error = -1;
        dialog->row->cachePath.status = 0x1006;
    }
    if (!BoosterInformationExists(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateSceneryDirectory(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateTextureDirectory(dialog->row->cachePath.text)) {
        error = -1;
        dialog->row->cachePath.status = DIALOG_ERROR_PATH;
    }

    dialog->row->sourcePath.status = 0;
    if (ImportTable.api.link->file_path_valid(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    if (!IsLibraryDriveValid(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    // Retail marks duplicate sources without changing the return code.
    if (IsDuplicateBoosterSource(dialog->row->sourcePath.text, BOOSTER_ADD, dialog->parent))
        dialog->row->sourcePath.status = 0x1006;
    if (!BoosterInformationExists(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateSceneryDirectory(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }
    if (!CreateTextureDirectory(dialog->row->sourcePath.text)) {
        error = -1;
        dialog->row->sourcePath.status = DIALOG_ERROR_PATH;
    }

    if (!dialog->row->cachePath.status) {
        ReadBoosterInformation(dialog->row->cachePath.text, dialog->row->title.text,
                               dialog->row->description.text, &dialog->row->recommended);
        if (ImportTable.api.link->string_compare(g_addDescription, dialog->row->description.text)) {
            dialog->row->size = dialog->row->recommended;
            dialog->row->sizeError = 0;
            g_addMinimum = dialog->row->recommended;
            g_addMaximum = dialog->row->recommended * 5 / 2;
        }
    } else {
        ImportTable.api.link->string_copy(dialog->row->title.text, dialog->row->sourcePath.text);
        ImportTable.api.link->resource_string_get(0xf448, dialog->row->description.text, 256);
        dialog->row->recommended = 1000;
        dialog->row->size = 1000;
        dialog->row->sizeError = 0;
        g_addMinimum = 1000;
        g_addMaximum = 2500;
    }
    ImportTable.api.link->string_copy(g_addDescription, dialog->row->description.text);
    ImportTable.numeric.link->formatValue(&g_addMinimum, 0x1001b, g_addMinimumText);
    ImportTable.numeric.link->formatValue(&g_addMaximum, 0x1001b, g_addMaximumText);
    return error;
}
