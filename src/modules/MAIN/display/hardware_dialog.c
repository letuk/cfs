#include "display/hardware_dialog.h"
#include "display/performance_modes.h"
#include <stdlib.h>

// Data exchange of the display settings dialog: visual settings of GLOBAL, the
// performance mode and the hardware settings of COMBATFS.EXE.

static int ValidateDisplayDialog(DisplayDialog* dialog);
static int ListHardwareDevices(HardwarePage* page);
static int ListHardwareModes(HardwarePage* page);
static int RestoreHardwareDefaults(HardwarePage* page);
static void FreeHardwareNames(HardwareNames* list);
static int SaveHardwarePage(HardwarePage* page);

enum { displayFieldCount = 16 };

// GLOBAL: MAIN 0x2094fd28
DisplayDialog g_displayDialog = {
    0,
    ValidateDisplayDialog,
    { 0 },
    { 0, 1 }, // aircraftTexture
    { 0, 1 }, // aircraftShadows
    { 0, 0 }, // seeSelf
    { 0, 1 }, // propellerVisible
    0,
    { 0, 0 }, // mapOrientation
    { 0, 1 }, // mapGroundTexture
    0,
    { 0, 0 }, // groundShadows
    { 0, 1 }, // groundTexture
    { 0, 1 }, // buildingTexture
    { 0, 1 }, // skyTexture
    { 0, 0 }, // cloudWhisping
    { 0, 1 }, // cloudThickness
    { 0, 1 }, // gradientHorizon
    { 0, 1 }, // smoothView
    { 0, 1 }, // imageSmoothing
    { 0, 1 }, // waterTexture
    { ListHardwareDevices, ListHardwareModes, RestoreHardwareDefaults }
};

// GLOBAL: MAIN 0x20950000
DialogField g_displayFields[displayFieldCount] = {
    { DIALOG_FLAG, offsetof(DisplayDialog, aircraftTexture), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, aircraft_texture), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, aircraftShadows), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, aircraft_shadows), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, seeSelf), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, ui_see_self_cycl), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, propellerVisible), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, propeller_visible), 1 },
    { DIALOG_CHOICE, offsetof(DisplayDialog, mapOrientation), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, map_orientation), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, mapGroundTexture), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, map_ground_textures), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, groundShadows), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, ground_shadows), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, groundTexture), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, ground_texture), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, buildingTexture), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, building_texture), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, skyTexture), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, sky_textured), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, cloudWhisping), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, cloud_whisping), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, cloudThickness), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, cloud_thickness), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, gradientHorizon), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, gradient_horizon), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, smoothView), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, smooth_view_trans), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, imageSmoothing), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, image_smoothing), 1 },
    { DIALOG_FLAG, offsetof(DisplayDialog, waterTexture), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, water_texture), 1 }
};

// GLOBAL: MAIN 0x209527d0
static HARDWARE_SETTINGS g_hardwareSettings = { 0 };

// Mode selected in the dialog, 0 for individual settings.
// GLOBAL: MAIN 0x20952a70
static int g_performanceMode = 0;

// Fills the dialog from GLOBAL. A performance mode replaces its settings.
// Original: MAIN.DLL 0x20941d90
// FUNCTION: MAIN 0x20941d90
int LoadDisplayDialog(void)
{
    ImportTable.utilities.link->writeDialogFields(g_displayFields, displayFieldCount, &g_displayDialog);
    if (g_performanceMode) {
        g_displayDialog.groundShadows.value = g_performanceModes[g_performanceMode].groundShadows;
        g_displayDialog.groundTexture.value = g_performanceModes[g_performanceMode].groundTexture;
        g_displayDialog.buildingTexture.value = g_performanceModes[g_performanceMode].buildingTexture;
        g_displayDialog.skyTexture.value = g_performanceModes[g_performanceMode].skyTexture;
        g_displayDialog.cloudWhisping.value = g_performanceModes[g_performanceMode].cloudWhisping;
        g_displayDialog.cloudThickness.value = g_performanceModes[g_performanceMode].cloudThickness;
        g_displayDialog.gradientHorizon.value = g_performanceModes[g_performanceMode].gradientHorizon;
        g_displayDialog.smoothView.value = g_performanceModes[g_performanceMode].smoothView;
        g_displayDialog.imageSmoothing.value = g_performanceModes[g_performanceMode].imageSmoothing;
        g_displayDialog.waterTexture.value = g_performanceModes[g_performanceMode].waterTexture;
        g_displayDialog.aircraftTexture.value = g_performanceModes[g_performanceMode].aircraftTexture;
        g_displayDialog.aircraftShadows.value = g_performanceModes[g_performanceMode].aircraftShadows;
        g_displayDialog.seeSelf.value = g_performanceModes[g_performanceMode].seeSelf;
        g_displayDialog.propellerVisible.value = g_performanceModes[g_performanceMode].propellerVisible;
    }
    return 0;
}

// Stores the dialog in GLOBAL. The performance mode becomes "custom" when a
// setting differs from it. The cloud thickness is not compared, because
// ApplyPerformanceMode always turns it off.
// Original: MAIN.DLL 0x20941e70
// FUNCTION: MAIN 0x20941e70
int StoreDisplayDialog(void)
{
    int result = ImportTable.utilities.link->readDialogFields(g_displayFields, displayFieldCount, &g_displayDialog, 0);
    if (g_performanceMode) {
        if (g_displayDialog.groundShadows.value != g_performanceModes[g_performanceMode].groundShadows
            || g_displayDialog.groundTexture.value != g_performanceModes[g_performanceMode].groundTexture
            || g_displayDialog.buildingTexture.value != g_performanceModes[g_performanceMode].buildingTexture
            || g_displayDialog.skyTexture.value != g_performanceModes[g_performanceMode].skyTexture
            || g_displayDialog.cloudWhisping.value != g_performanceModes[g_performanceMode].cloudWhisping
            || g_displayDialog.gradientHorizon.value != g_performanceModes[g_performanceMode].gradientHorizon
            || g_displayDialog.smoothView.value != g_performanceModes[g_performanceMode].smoothView
            || g_displayDialog.imageSmoothing.value != g_performanceModes[g_performanceMode].imageSmoothing
            || g_displayDialog.waterTexture.value != g_performanceModes[g_performanceMode].waterTexture
            || g_displayDialog.aircraftTexture.value != g_performanceModes[g_performanceMode].aircraftTexture
            || g_displayDialog.aircraftShadows.value != g_performanceModes[g_performanceMode].aircraftShadows
            || g_displayDialog.seeSelf.value != g_performanceModes[g_performanceMode].seeSelf
            || g_displayDialog.propellerVisible.value != g_performanceModes[g_performanceMode].propellerVisible)
            g_performanceMode = 0;
    }
    return result;
}

// Original: MAIN.DLL 0x20941f90
// FUNCTION: MAIN 0x20941f90
static int ValidateDisplayDialog(DisplayDialog* dialog)
{
    return ImportTable.utilities.link->readDialogFields(g_displayFields, displayFieldCount, dialog, 1);
}

// Fills the device list and selects the device of the profile. The result of the
// enumeration is ignored, only a failure to load the profile is returned.
// Original: MAIN.DLL 0x20941fb0
// FUNCTION: MAIN 0x20941fb0
static int ListHardwareDevices(HardwarePage* page)
{
    int result;
    int i;

    FreeHardwareNames(&page->devices);
    if (ImportTable.api.link->memory_alloc(5, maximumHardwareNames * sizeof(char*), (void**)&page->devices.names, 1))
        return -1;
    page->devices.count = maximumHardwareNames;

    if (page->direct3D)
        g_hardwareSettings.Options |= HARDWARE_DIRECT3D;
    else
        g_hardwareSettings.Options &= ~HARDWARE_DIRECT3D;
    if (page->filter)
        g_hardwareSettings.Options |= HARDWARE_FILTER;
    else
        g_hardwareSettings.Options &= ~HARDWARE_FILTER;
    if (page->mipmap)
        g_hardwareSettings.Options |= HARDWARE_MIPMAP;
    else
        g_hardwareSettings.Options &= ~HARDWARE_MIPMAP;
    if (page->texture8Bit)
        g_hardwareSettings.Options |= HARDWARE_TEXTURE_8BIT;
    else
        g_hardwareSettings.Options &= ~HARDWARE_TEXTURE_8BIT;

    g_hardwareSettings.List = page->devices.names;
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_ENUMERATE_DEVICES, &g_hardwareSettings, sizeof(g_hardwareSettings));

    result = ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_LOAD, &g_hardwareSettings, sizeof(g_hardwareSettings));
    page->device = 0;
    for (i = 0; page->devices.names[i]; ++i)
        if (lstrcmpi(page->devices.names[i], g_hardwareSettings.Device) == 0)
            page->device = i;
    return result;
}

// Original: MAIN.DLL 0x209420c0
// FUNCTION: MAIN 0x209420c0
static void FreeHardwareNames(HardwareNames* list)
{
    while (list->count > 0) {
        --list->count;
        ImportTable.api.link->memory_free((void**)&list->names[list->count]);
    }
    ImportTable.api.link->memory_free((void**)&list->names);
}

// Fills the mode list of the selected device. Selects the mode of the profile, a
// mode with 640 pixels per line or the first one.
// Original: MAIN.DLL 0x20942100
// FUNCTION: MAIN 0x20942100
static int ListHardwareModes(HardwarePage* page)
{
    int result;
    int i;

    FreeHardwareNames(&page->modes);
    if (ImportTable.api.link->memory_alloc(5, maximumHardwareNames * sizeof(char*), (void**)&page->modes.names, 1))
        return -1;
    page->modes.count = maximumHardwareNames;

    if (page->direct3D)
        g_hardwareSettings.Options |= HARDWARE_DIRECT3D;
    else
        g_hardwareSettings.Options &= ~HARDWARE_DIRECT3D;
    if (page->filter)
        g_hardwareSettings.Options |= HARDWARE_FILTER;
    else
        g_hardwareSettings.Options &= ~HARDWARE_FILTER;
    if (page->mipmap)
        g_hardwareSettings.Options |= HARDWARE_MIPMAP;
    else
        g_hardwareSettings.Options &= ~HARDWARE_MIPMAP;
    if (page->texture8Bit)
        g_hardwareSettings.Options |= HARDWARE_TEXTURE_8BIT;
    else
        g_hardwareSettings.Options &= ~HARDWARE_TEXTURE_8BIT;

    lstrcpy(g_hardwareSettings.Device, page->devices.names[page->device]);
    g_hardwareSettings.List = page->modes.names;
    result = ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_ENUMERATE_MODES, &g_hardwareSettings, sizeof(g_hardwareSettings));
    if (g_hardwareSettings.Options & HARDWARE_3D_AVAILABLE)
        page->direct3DAvailable = 1;
    else
        page->direct3DAvailable = 0;

    page->mode = -1;
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_LOAD, &g_hardwareSettings, sizeof(g_hardwareSettings));
    for (i = 0; page->modes.names[i]; ++i)
        if (lstrcmpi(page->modes.names[i], g_hardwareSettings.Mode) == 0)
            page->mode = i;
    if (page->mode == -1) {
        for (i = 0; page->modes.names[i]; ++i)
            if (atoi(page->modes.names[i]) == 640)
                page->mode = i;
        if (page->mode == -1)
            page->mode = 0;
    }
    return result;
}

// Original: MAIN.DLL 0x20942280
// FUNCTION: MAIN 0x20942280
static int RestoreHardwareDefaults(HardwarePage* page)
{
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_SAVE_DEFAULTS, 0, 0);
    LoadHardwarePage(page);
    return 0;
}

// Original: MAIN.DLL 0x209422a0
// FUNCTION: MAIN 0x209422a0
void LoadHardwarePage(HardwarePage* page)
{
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_LOAD_DEFAULTS, &g_hardwareSettings, sizeof(g_hardwareSettings));
    page->direct3DAvailable = (g_hardwareSettings.Options & HARDWARE_3D_AVAILABLE) != 0;
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_LOAD, &g_hardwareSettings, sizeof(g_hardwareSettings));
    page->direct3D = (g_hardwareSettings.Options & HARDWARE_DIRECT3D) != 0;
    page->mipmap = (g_hardwareSettings.Options & HARDWARE_MIPMAP) != 0;
    page->texture8Bit = (g_hardwareSettings.Options & HARDWARE_TEXTURE_8BIT) != 0;
    page->filter = (g_hardwareSettings.Options & HARDWARE_FILTER) != 0;
    page->changed = 0;
}

// Original: MAIN.DLL 0x20942330
// FUNCTION: MAIN 0x20942330
void CloseHardwarePage(HardwarePage* page, int save)
{
    if (save && page->changed)
        SaveHardwarePage(page);
    FreeHardwareNames(&page->modes);
    FreeHardwareNames(&page->devices);
}

// Original: MAIN.DLL 0x20942360
// FUNCTION: MAIN 0x20942360
static int SaveHardwarePage(HardwarePage* page)
{
    if (page->direct3D)
        g_hardwareSettings.Options |= HARDWARE_DIRECT3D;
    else
        g_hardwareSettings.Options &= ~HARDWARE_DIRECT3D;
    if (page->filter)
        g_hardwareSettings.Options |= HARDWARE_FILTER;
    else
        g_hardwareSettings.Options &= ~HARDWARE_FILTER;
    if (page->mipmap)
        g_hardwareSettings.Options |= HARDWARE_MIPMAP;
    else
        g_hardwareSettings.Options &= ~HARDWARE_MIPMAP;
    if (page->texture8Bit)
        g_hardwareSettings.Options |= HARDWARE_TEXTURE_8BIT;
    else
        g_hardwareSettings.Options &= ~HARDWARE_TEXTURE_8BIT;

    if (page->devices.names) {
        lstrcpy(g_hardwareSettings.Device, page->devices.names[page->device]);
        lstrcpy(g_hardwareSettings.Mode, page->modes.names[page->mode]);
    }
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_SAVE, &g_hardwareSettings, sizeof(g_hardwareSettings));
    return 0;
}

// Original: MAIN.DLL 0x20942410
// FUNCTION: MAIN 0x20942410
DisplayDialog* GetDisplayDialog(void)
{
    return &g_displayDialog;
}

// Remembers the performance mode and resolution before the dialog changes them.
// Original: MAIN.DLL 0x20942420
// FUNCTION: MAIN 0x20942420
int BeginDisplaySettings(void)
{
    CheckPerformanceMode(g_performanceMode);
    g_performanceMode = ImportTable.global.state->perf_mode;
    g_windowTitleResolution = ImportTable.global.state->lo_res_render;
    return 0;
}

// Original: MAIN.DLL 0x20942450
// FUNCTION: MAIN 0x20942450
int EndDisplaySettings(void)
{
    UpdateWindowTitles();
    return 0;
}

// Original: MAIN.DLL 0x20942460
// FUNCTION: MAIN 0x20942460
int* GetPerformanceMode(void)
{
    return &g_performanceMode;
}
