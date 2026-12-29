#include "library/library.h"

typedef struct LayerDialog {
    int result;
    int (*validate)(struct LayerDialog*);
    int (*up)(struct LayerDialog*);
    int (*down)(struct LayerDialog*);
    int (*sort)(struct LayerDialog*);
    int (*move)(struct LayerDialog*);
    int (*help)(void);
    char* world;
    int count;
    int selected;
    AreaRow* rows;
    DialogValue layer;
    int unknown34[3];
    char* minimum;
    char* maximum;
} LayerDialog;

int CopyLayers(AreaRow* rows, int count);
int ValidateLayer(LayerDialog* dialog);
int StoreLayers(AreaRow* rows, int count);
int MoveLayerUp(LayerDialog* dialog);
int MoveLayerDown(LayerDialog* dialog);
int SortLayers(LayerDialog* dialog);
int MoveToLayer(LayerDialog* dialog);
int CompareLayers(void* left, void* right);
int LayerHelp(void);

// GLOBAL: FE 0x20742fa8
int g_firstLayer = 1;
// GLOBAL: FE 0x207441c4
char g_layerMaximum[8];
// GLOBAL: FE 0x207441cc
char g_layerMinimum[8];
// GLOBAL: FE 0x20742fb0
LayerDialog g_layerDialog = {
    0, ValidateLayer, MoveLayerUp, MoveLayerDown, SortLayers, MoveToLayer,
    LayerHelp, NULL, 0, 0, NULL, {0}, {0}, g_layerMinimum, g_layerMaximum
};

// Original: FE.DLL 0x207375a0
// FUNCTION: FE 0x207375a0
int ShowLayerDialog(char* world, AreaRow* rows, int count)
{
    int error = CopyLayers(rows, count);
    if (!error) {
        g_layerDialog.count = count;
        g_layerDialog.world = world;
    }
    if (!error)
        error = ImportTable.api.link->dialog_show(0x13080005, &g_layerDialog);
    if (!error && g_layerDialog.result == 1)
        error = StoreLayers(rows, count);
    ImportTable.api.link->memory_free((void**)&g_layerDialog.rows);
    return error;
}

// Original: FE.DLL 0x20737620
// FUNCTION: FE 0x20737620
int CopyLayers(AreaRow* rows, int count)
{
    if (ImportTable.api.link->memory_alloc(5, count * sizeof(AreaRow), (void**)&g_layerDialog.rows, 1))
        return -1;
    return ImportTable.api.link->memory_copy(g_layerDialog.rows, rows, count * sizeof(AreaRow)) ? -1 : 0;
}

// Original: FE.DLL 0x20737670
// FUNCTION: FE 0x20737670
int ValidateLayer(LayerDialog* dialog)
{
    int error = 0;
    dialog->layer.status = 0;
    if (dialog->layer.value > dialog->count) {
        dialog->layer.status = DIALOG_ERROR_MAXIMUM;
        error = -1;
    }
    if (dialog->layer.value < g_firstLayer) {
        dialog->layer.status = DIALOG_ERROR_MINIMUM;
        error = -1;
    }
    ImportTable.numeric.link->formatValue(&g_firstLayer, 0x1001a, g_layerMinimum);
    ImportTable.numeric.link->formatValue(&dialog->count, 0x1001a, g_layerMaximum);
    return error;
}

// Original: FE.DLL 0x207376e0
// FUNCTION: FE 0x207376e0
int StoreLayers(AreaRow* rows, int count)
{
    return ImportTable.api.link->memory_copy(rows, g_layerDialog.rows, count * sizeof(AreaRow)) ? -1 : 0;
}

// Original: FE.DLL 0x20737710
// FUNCTION: FE 0x20737710
int MoveLayerUp(LayerDialog* dialog)
{
    if (dialog->selected >= dialog->count)
        return -1;
    if (dialog->selected) {
        ImportTable.api.link->memory_swap(&dialog->rows[dialog->selected],
            &dialog->rows[dialog->selected - 1], sizeof(AreaRow));
        --dialog->selected;
    }
    return 0;
}

// Original: FE.DLL 0x20737750
// FUNCTION: FE 0x20737750
int MoveLayerDown(LayerDialog* dialog)
{
    if (dialog->selected >= dialog->count)
        return -1;
    if (dialog->selected != dialog->count - 1) {
        ImportTable.api.link->memory_swap(&dialog->rows[dialog->selected],
            &dialog->rows[dialog->selected + 1], sizeof(AreaRow));
        ++dialog->selected;
    }
    return 0;
}

// Original: FE.DLL 0x207377a0
// FUNCTION: FE 0x207377a0
int SortLayers(LayerDialog* dialog)
{
    ImportTable.api.link->memory_sort(dialog->rows, dialog->count, sizeof(AreaRow), CompareLayers);
    return 0;
}

// Original: FE.DLL 0x207377d0
// FUNCTION: FE 0x207377d0
int MoveToLayer(LayerDialog* dialog)
{
    if (dialog->layer.value > dialog->count || !dialog->layer.value)
        return -1;
    if (MoveLibraryRecord(dialog->selected, dialog->layer.value - 1, g_layerDialog.rows, sizeof(AreaRow)))
        return -1;
    dialog->selected = dialog->layer.value - 1;
    return 0;
}

// Original: FE.DLL 0x20737810
// FUNCTION: FE 0x20737810
int CompareLayers(void* left, void* right)
{
    AreaRow* a = left;
    AreaRow* b = right;
    if (a->type.value < b->type.value)
        return 1;
    if (a->type.value == b->type.value) {
        if (a->required.value == b->required.value)
            return ImportTable.api.link->string_compare(a->title.text, b->title.text);
        if (!a->required.value)
            return b->required.value != 0;
    }
    return -1;
}

// Original: FE.DLL 0x20737870
// FUNCTION: FE 0x20737870
int LayerHelp(void)
{
    ImportTable.api.link->application_event(0x168b, 0);
    return 0;
}
