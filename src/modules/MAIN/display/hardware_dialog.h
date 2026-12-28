#ifndef MAIN_HARDWARE_DIALOG_H
#define MAIN_HARDWARE_DIALOG_H

#include "module/functions.h"
#include "module/dialogs.h"

#ifdef __cplusplus
extern "C" {
#endif

// Parameter of FS6API::hardware_settings. Member names, types and offsets are
// original (FrontUI.pdb type 0x134c). COMBATFS.EXE provides the implementation.
typedef struct HARDWARE_SETTINGS {
    char Device[128];
    const struct _GUID* DriverID;
    char Mode[40];
    unsigned long Options; // HardwareOption bits
    unsigned long ModeW;
    unsigned long ModeH;
    unsigned long ModeC;
    unsigned long ModeZ;
    unsigned long Memory;
    char** List; // Receives the names of the enumeration commands.
} HARDWARE_SETTINGS;
typedef char CheckHardwareSettings[sizeof(HARDWARE_SETTINGS) == 200 ? 1 : -1];

// Commands of FS6API::hardware_settings. The names are inferred.
typedef enum HardwareSettingsCommand {
    HARDWARE_SETTINGS_LOAD = 1,
    HARDWARE_SETTINGS_LOAD_DEFAULTS = 2,
    HARDWARE_SETTINGS_ENUMERATE_DEVICES = 3,
    HARDWARE_SETTINGS_ENUMERATE_MODES = 4,
    HARDWARE_SETTINGS_SAVE = 5,
    HARDWARE_SETTINGS_SAVE_DEFAULTS = 6
} HardwareSettingsCommand;

// HARDWARE_SETTINGS::Options. The first four carry the names of their keys in the
// profile, the last one is set when the device has a usable Direct3D driver.
typedef enum HardwareOption {
    HARDWARE_DIRECT3D = 0x4,
    HARDWARE_FILTER = 0x10,
    HARDWARE_MIPMAP = 0x80,
    HARDWARE_TEXTURE_8BIT = 0x400,
    HARDWARE_3D_AVAILABLE = 0x10000000
} HardwareOption;

// List of names allocated by FS6API::memory_alloc. A null pointer ends the names,
// count is the capacity.
typedef struct HardwareNames {
    unsigned count;
    char** names;
} HardwareNames;

enum { maximumHardwareNames = 200 };

// Page with the display hardware settings.
typedef struct HardwarePage HardwarePage;
struct HardwarePage {
    int (*listDevices)(HardwarePage* page);
    int (*listModes)(HardwarePage* page);
    int (*restoreDefaults)(HardwarePage* page);
    int unknown0c;
    int direct3D; // +0x10
    int changed; // +0x14, set by the dialog, the settings are saved only then.
    HardwareNames devices; // +0x18
    int device; // +0x20, selected device
    HardwareNames modes; // +0x24
    int mode; // +0x2c, selected mode
    int direct3DAvailable; // +0x30
    int filter; // +0x34
    int mipmap; // +0x38
    int texture8Bit; // +0x3c
};
typedef char CheckHardwarePage[sizeof(HardwarePage) == 0x40 ? 1 : -1];

// Parameter block of the display settings, shared with AI_PLAYR.DLL, which embeds
// its address in the block of the settings dialog.
typedef struct DisplayDialog DisplayDialog;
struct DisplayDialog {
    int unknown00;
    int (*validate)(DisplayDialog* dialog);
    int unknown08[4];
    DialogValue aircraftTexture; // +0x18
    DialogValue aircraftShadows; // +0x20
    DialogValue seeSelf; // +0x28
    DialogValue propellerVisible; // +0x30
    int unknown38;
    DialogValue mapOrientation; // +0x3c
    DialogValue mapGroundTexture; // +0x44
    int unknown4c;
    DialogValue groundShadows; // +0x50
    DialogValue groundTexture; // +0x58
    DialogValue buildingTexture; // +0x60
    DialogValue skyTexture; // +0x68
    DialogValue cloudWhisping; // +0x70
    DialogValue cloudThickness; // +0x78
    DialogValue gradientHorizon; // +0x80
    DialogValue smoothView; // +0x88
    DialogValue imageSmoothing; // +0x90
    DialogValue waterTexture; // +0x98
    HardwarePage hardware; // +0xa0
};
typedef char CheckDisplayDialog[sizeof(DisplayDialog) == 0xe0 ? 1 : -1];

extern DisplayDialog g_displayDialog; // 0x2094fd28

#ifdef __cplusplus
}
#endif

#endif
