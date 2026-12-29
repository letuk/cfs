#ifndef FE_SERVICES_H
#define FE_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/app_window.h>

// Callback tables of the modules in FE's import table. Offsets come from the
// retail call sites, argument counts from the stack cleanup of the retail
// targets named in the comments. The member names are reconstructions from the
// callers and from the code of the targets.
typedef void (*EventHandler)(unsigned value, unsigned data);

// CHAIN.DLL, module 4.
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned event, EventHandler handler); // +0x18, retail target 0x206d1070
    int (*remove)(unsigned event, EventHandler handler); // +0x1c, retail target 0x206d11e0
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x20 ? 1 : -1];

// NUMERIC.DLL, module 17.
typedef struct NumericLinkage {
    FS6LINK header;
    int (*formatValue)(const void* value, int format, char* text); // +0x18, retail target 0x20a23e00
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x1c ? 1 : -1];

typedef struct DialogField DialogField;
typedef struct ProgressMessage ProgressMessage;
typedef struct FoundFile FoundFile;

// UTIL.DLL, module 20.
typedef struct UtilityLinkage {
    FS6LINK header;
    unsigned (*squareRoot64)(const __int64* square); // +0x18, retail target 0x20aa5a5b
    void* unknown1c[3];
    int (*vectorLength)(short x, short y); // +0x28, retail target 0x20aa58f5
    void* unknown2c[6];
    int (*metersToLongitude)(const void* meters, const SIF48* latitude, void* longitude); // +0x44, retail target 0x20aa5ce9
    int (*longitudeToMeters)(const void* longitude, const SIF48* latitude, void* meters); // +0x48, retail target 0x20aa5ddf
    void* unknown4c;
    int (*convertPosition24)(const void* source, LATLONALT* target); // +0x50, source has 24-bit coordinates, retail target 0x20aa6005
    void* unknown54[10];
    int (*readDialogFields)(DialogField* fields, int count, void* dialog, int checkOnly); // +0x7c, dialog to variables, retail target 0x20aa2956
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog); // +0x80, variables to dialog, retail target 0x20aa2fa4
    int (*findFiles)(FoundFile** files, unsigned* count, const char*, const char*, int); // +0x84, returns an allocated list of records of 0x108 bytes, retail target 0x20aa2120
    void* unknown88[2];
    int (*directoryExists)(const char* path); // +0x90, retail target 0x20aa2310
    int (*message)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, const char*); // +0x94, up to six texts or string IDs, retail target 0x20aa37c0
    int (*showProgress)(ProgressMessage** progress, const char*, const char*, const char*, const char*, const char*, const char*, const char*); // +0x98, modeless message, retail target 0x20aa3850
    int (*closeProgress)(ProgressMessage** progress); // +0x9c, retail target 0x20aa38f0
    void* unknowna0[6];
    int (*angleToDegrees)(double* degrees, const void* angle); // +0xb8, 48-bit angle, retail target 0x20aa4d70
    void* unknownbc[8];
    int (*unknowndc)(const void* position, double* latitude, double* longitude); // +0xdc, retail target 0x20aa5480
    void* unknowne0[2];
    int (*unknowne8)(const void*, const void*, void*, void*); // +0xe8, distance and bearing of two positions, retail target 0x20aa54c0
} UtilityLinkage;
typedef char CheckUtilityLinkage[offsetof(UtilityLinkage, metersToLongitude) == 0x44 &&
    offsetof(UtilityLinkage, readDialogFields) == 0x7c && offsetof(UtilityLinkage, message) == 0x94 &&
    offsetof(UtilityLinkage, angleToDegrees) == 0xb8 && sizeof(UtilityLinkage) == 0xec ? 1 : -1];

struct BoosterEntry;

// BOOSTER.DLL, module 34.
typedef struct BoosterLinkage {
    FS6LINK header;
    int (*start)(struct BoosterEntry* booster, int area); // +0x18, retail target 0x206c1360
    int (*stop)(struct BoosterEntry* booster); // +0x1c, retail target 0x206c1540
} BoosterLinkage;
typedef char CheckBoosterLinkage[sizeof(BoosterLinkage) == 0x20 ? 1 : -1];

// FACILITIES.DLL, module 37.
typedef struct FacilityDataLinkage {
    FS6LINK header;
    void* unknown18[5];
    int (*reload)(void); // +0x2c, reads the facility names of all scenery files, retail target 0x20723bb0
} FacilityDataLinkage;
typedef char CheckFacilityDataLinkage[sizeof(FacilityDataLinkage) == 0x30 ? 1 : -1];

#endif
