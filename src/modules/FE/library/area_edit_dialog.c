#include "library.h"
#include "module/imports.h"

typedef struct AreaControls {
    DialogEdit path;
    DialogEdit title;
    DialogValue type;
    DialogValue active;
    DialogValue required;
} AreaControls;

typedef struct AreaEditor {
    int result;
    int (*validate)(struct AreaEditor*);
    int (*help)(void);
    char* world;
    AreaControls* area;
    int layerError;
    unsigned layer;
    int unknown1c[3];
    char* minimum;
    char* maximum;
    unsigned limit;
} AreaEditor;

// GLOBAL: FE 0x20746020
static void* g_editorRows;
// GLOBAL: FE 0x20746024
static unsigned g_originalLayer;
// GLOBAL: FE 0x20746028
static unsigned g_editorCount;

static int ResetEditArea(void);
static int ValidateEditArea(AreaEditor* dialog);
static int EditAreaHelp(void);

// GLOBAL: FE 0x20743278
static unsigned g_editMinimum = 1;
// GLOBAL: FE 0x20744f5c
static char g_editMinimumText[8];
// GLOBAL: FE 0x20744f54
static char g_editMaximumText[8];
// GLOBAL: FE 0x20743280
static AreaEditor g_editArea = {
    0, ValidateEditArea, EditAreaHelp, NULL, NULL, 0, 1, {0},
    g_editMinimumText, g_editMaximumText
};

// Original: FE.DLL 0x20739e20
// FUNCTION: FE 0x20739e20
int ShowEditAreaDialog(char* world, unsigned count, void* rows, int* result,
                       void* row, unsigned layer, unsigned* newLayer)
{
    int error;

    g_editArea.area = row;
    error = ResetEditArea();
    g_editArea.world = world;
    g_editArea.layer = layer;
    g_originalLayer = layer;
    g_editorRows = rows;
    g_editArea.limit = count;
    g_editorCount = count;
    if (!error) {
        error = ImportTable.api.link->dialog_show(0x13080004, &g_editArea);
        if (!error && g_editArea.result == 1) {
            error = FinishAreaEdit();
            *newLayer = g_editArea.layer;
        }
    }
    *result = g_editArea.result;
    return error;
}

// Original: FE.DLL 0x20739eb0
// FUNCTION: FE 0x20739eb0
static int ResetEditArea(void)
{
    g_editArea.layerError = 0;
    g_editArea.area->path.status = 0;
    g_editArea.area->title.status = 0;
    g_editArea.area->type.status = 0;
    g_editArea.area->active.status = 0;
    g_editArea.area->required.status = 0;
    return 0;
}

// Original: FE.DLL 0x20739ef0
// FUNCTION: FE 0x20739ef0
static int ValidateEditArea(AreaEditor* dialog)
{
    int error = 0;
    char directory[261];

    if (dialog->layer > dialog->limit) {
        error = -1;
        dialog->layerError = DIALOG_ERROR_ABOVE_RANGE;
    } else if (dialog->layer < g_editMinimum) {
        error = -1;
        dialog->layerError = 5;
    } else {
        dialog->layerError = 0;
    }

    dialog->area->path.status = 0;
    if (ImportTable.api.link->file_path_split(dialog->area->path.text, NULL, directory, NULL, NULL))
        return -1;
    if (ImportTable.api.link->file_path_valid(directory)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsBglPath(dialog->area->path.text)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsLibraryDriveValid(dialog->area->path.text)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsSceneryDirectory(dialog->area->path.text)) {
        dialog->area->path.status = DIALOG_ERROR_PATH;
        error = -1;
    } else if (IsDuplicateAreaPath(dialog->area->path.text, g_editorCount,
                                   g_editorRows, g_originalLayer - 1)) {
        dialog->area->path.status = 0x1006;
        error = -1;
    } else if (!AreaPathExists(dialog->area->path.text)) {
        dialog->area->path.status = DIALOG_ERROR_PATH;
        error = -1;
    }

    switch (dialog->area->type.value) {
    case 10:
    case 20:
    case 30:
    case 40:
    case 50:
        dialog->area->type.status = 0;
        break;
    default:
        dialog->area->type.status = 0x1005;
        error = -1;
    }
    ImportTable.numeric.link->formatValue(&g_editMinimum, 0x1001a, g_editMinimumText);
    ImportTable.numeric.link->formatValue(&dialog->limit, 0x1001a, g_editMaximumText);
    return error;
}

// Original: FE.DLL 0x2073a0e0
// FUNCTION: FE 0x2073a0e0
int FinishAreaEdit(void)
{
    return 0;
}

// Original: FE.DLL 0x2073a0f0
// FUNCTION: FE 0x2073a0f0
static int EditAreaHelp(void)
{
    ImportTable.api.link->application_event(0x1689, 0);
    return 0;
}

static int ResetAddArea(void);
static int ValidateAddArea(AreaEditor* dialog);
static int AddAreaHelp(void);

// GLOBAL: FE 0x207432b8
static unsigned g_addMinimum = 1;
// GLOBAL: FE 0x20744f6c
static char g_addMinimumText[8];
// GLOBAL: FE 0x20744f64
static char g_addMaximumText[8];
// GLOBAL: FE 0x207432c0
static AreaEditor g_addArea = {
    0, ValidateAddArea, AddAreaHelp, NULL, NULL, 0, 1, {0},
    g_addMinimumText, g_addMaximumText
};

// Original: FE.DLL 0x2073a110
// FUNCTION: FE 0x2073a110
int ShowAddAreaDialog(char* world, unsigned count, void* rows, int* result,
                       void* row, unsigned* newLayer)
{
    int error;

    *result = 0;
    g_addArea.area = row;
    error = ResetAddArea();
    g_addArea.world = world;
    g_addArea.limit = count;
    g_editorCount = count;
    g_editorRows = rows;
    if (!error) {
        error = ImportTable.api.link->dialog_show(0x13080003, &g_addArea);
        if (!error && g_addArea.result) {
            error = AcceptLibraryDialog(row);
            *newLayer = g_addArea.layer;
        }
    }
    *result = g_addArea.result;
    return error;
}

// Original: FE.DLL 0x2073a1a0
// FUNCTION: FE 0x2073a1a0
static int ResetAddArea(void)
{
    g_addArea.layer = 1;
    g_addArea.result = 0;
    g_addArea.area->type.value = 10;
    g_addArea.area->active.value = 0;
    g_addArea.area->required.value = 0;
    g_addArea.layerError = 0;
    g_addArea.area->path.status = 0;
    g_addArea.area->title.status = 0;
    g_addArea.area->type.status = 0;
    g_addArea.area->active.status = 0;
    g_addArea.area->required.status = 0;
    return 0;
}

// Original: FE.DLL 0x2073a210
// FUNCTION: FE 0x2073a210
static int ValidateAddArea(AreaEditor* dialog)
{
    int error = 0;
    char directory[261];

    if (dialog->layer > dialog->limit) {
        dialog->layerError = DIALOG_ERROR_ABOVE_RANGE;
        error = -1;
    } else if (dialog->layer < g_addMinimum) {
        dialog->layerError = 5;
        error = -1;
    } else {
        dialog->layerError = 0;
    }

    dialog->area->path.status = 0;
    if (ImportTable.api.link->file_path_split(dialog->area->path.text, NULL, directory, NULL, NULL))
        error = -1;
    if (ImportTable.api.link->file_path_valid(directory)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsLibraryDriveValid(dialog->area->path.text)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsBglPath(dialog->area->path.text)) {
        error = -1;
        dialog->area->path.status = DIALOG_ERROR_PATH;
    }
    if (!IsSceneryDirectory(dialog->area->path.text)) {
        dialog->area->path.status = DIALOG_ERROR_PATH;
        error = -1;
    } else if (IsDuplicateAreaPath(dialog->area->path.text, g_editorCount,
                                   g_editorRows, g_editorCount + 1)) {
        dialog->area->path.status = 0x1006;
        error = -1;
    } else if (!AreaPathExists(dialog->area->path.text)) {
        dialog->area->path.status = DIALOG_ERROR_PATH;
        error = -1;
    }

    switch (dialog->area->type.value) {
    case 10:
    case 20:
    case 30:
    case 40:
    case 50:
        dialog->area->type.status = 0;
        break;
    default:
        dialog->area->type.status = 0x1005;
        error = -1;
    }
    ImportTable.numeric.link->formatValue(&g_addMinimum, 0x1001a, g_addMinimumText);
    ImportTable.numeric.link->formatValue(&dialog->limit, 0x1001a, g_addMaximumText);
    return error;
}

// Original: FE.DLL 0x2073a3f0
// FUNCTION: FE 0x2073a3f0
static int AddAreaHelp(void)
{
    ImportTable.api.link->application_event(0x1688, 0);
    return 0;
}
