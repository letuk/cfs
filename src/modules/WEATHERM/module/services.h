#ifndef WEATHERM_SERVICES_H
#define WEATHERM_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/file_types.h>

// Callback tables of the modules in WEATHERM's import table. Offsets come from
// the retail call sites. The member names are reconstructions from the callers.

// CHAIN.DLL, module 4.
typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
    void (*post)(unsigned chain, unsigned value, unsigned data); // +0x20
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// FLIGHT.DLL, module 44. The variable types match its flight_file.h.
typedef struct FlightFile FlightFile;

#define VARIABLE_RECORD 3 // The location is an offset in the record.
#define VARIABLE_CALLBACK 1 // The conversion is a converter function.
#define VARIABLE_TEXT 2 // The conversion is the size of the buffer.
#define VARIABLE_SHORT 4
#define VARIABLE_BOOL_CHAR 6
#define VARIABLE_BOOL_SHORT 7
#define VARIABLE_NAME_SHORT 16
#define VARIABLE_NUMBER 21 // The conversion is a format number of NUMERIC.DLL.
#define VARIABLE_GLOBAL 2 // The location is an offset in GLOBAL.

enum {
    NUMBER_FIXED32 = 0x01,
    NUMBER_TRUE_HEADING = 0x0e,
    NUMBER_NAUTICAL_MILES = 0x33,
    NUMBER_PERCENT14 = 0x53,
    NUMBER_LONGITUDE_SECONDS = 0x5c,
    NUMBER_LATITUDE_SECONDS = 0x5d
};

typedef void (*VariableConverter)(unsigned short* value, char* text, int parse);

typedef struct VariableName {
    int value; // -1 in the last element.
    const char* name;
} VariableName;

typedef struct FlightVariable {
    const char* name;
    unsigned location;
    int storage;
    int format;
    unsigned conversion;
    int source; // Set by loadVariables.
} FlightVariable;
typedef char CheckFlightVariable[sizeof(FlightVariable) == 0x18 ? 1 : -1];

typedef struct FlightLinkage {
    FS6LINK header;
    void* unknown18[11];
    int (*loadVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x44
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x48
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x4c ? 1 : -1];

// G3D.DLL, module 14. Only the two used slots are named.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18[2]; // +0x18, +0x1c
    void* (*getPosition)(const void* position); // +0x20, returns an object owned here
    void* unknown24[13]; // +0x24 through +0x54
    // G3D 0x20895d5f; the same slot as SLEW's queryGround. It reads the
    // elevation in meters at a position. Normal and result are optional.
    int (*queryGround)(const LATLONALT* position, double* elevation,
        double* normal, int* result, int flags); // +0x58
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x5c ? 1 : -1];

// MAIN.DLL, module 3. Only the used slot is named.
typedef struct MainLinkage {
    FS6LINK header;
    void* unknown18[18]; // +0x18 through +0x5c
    void (*updateCloudTextures)(void); // +0x60
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0x64 ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    unsigned (*squareRoot64)(const __int64* square); // +0x18
    unsigned (*squareRoot32)(unsigned square); // +0x1c
    unsigned (*squareRoot16)(unsigned short square); // +0x20
    void (*multiplyFixed48)(const SIF48* value, short factor, SIF48* product); // +0x24
    int (*vectorLength)(short x, short y); // +0x28
    void (*sinCos)(unsigned short angle, short* sine, short* cosine); // +0x2c
    void (*divideFixed48)(const SIF48* value, unsigned short divisor, SIF48* quotient); // +0x30
    void (*rotatePoint)(int x, int y, short sine, short cosine, int* rotatedX, int* rotatedY); // +0x34
    int (*arcSine)(short sine, short cosine); // +0x38
    int (*vectorAngle)(int x, int y); // +0x3c
    void (*shortMetersToLongitude)(const int* meters, const SIF48* latitude, ANGL48* longitude); // +0x40
    void (*metersToLongitude)(const SIF48* meters, const SIF48* latitude, ANGL48* longitude); // +0x44
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void (*rotateVector)(const short* angles, const short* vector, int* rotated); // +0x4c
    void (*convertPosition24)(const void* source, LATLONALT* target); // +0x50
    void (*comparePositions)(const LATLONALT* from, const LATLONALT* to, unsigned char options, unsigned* distance, unsigned short* bearing, unsigned char* scale); // +0x54
    void (*comparePoints)(const int* from, const int* to, unsigned char options, unsigned* distance, unsigned short* bearing); // +0x58
    int (*random)(void); // +0x5c
    int (*random32)(void); // +0x60
    void (*addPositions)(LATLONALT* sum, const LATLONALT* a, const LATLONALT* b); // +0x64
    void (*subtractPositions)(LATLONALT* difference, const LATLONALT* a, const LATLONALT* b); // +0x68
    void (*copyPosition)(LATLONALT* target, const LATLONALT* source); // +0x6c
    int (*equalPositions)(const LATLONALT* a, const LATLONALT* b); // +0x70
    void (*shiftRight48)(SIF48* target, const SIF48* source, int bits); // +0x74
    void (*transferFields)(const void* source, const void* fields, int count); // +0x78
    int (*readDialogFields)(void* fields, int count, void* dialog, int checkOnly); // +0x7c
    int (*writeDialogFields)(void* fields, int count, void* dialog); // +0x80
    int (*findFiles)(void** files, unsigned* count, const char* directory, const char* pattern, FILETYPE type); // +0x84
    int (*findFlights)(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, void** flights,
        int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
        int (*readDetails)(char* path, char* details), int order); // +0x88
    char* (*longerText)(char* first, char* second); // +0x8c
    int (*directoryExists)(const char* path); // +0x90
    int (*showMessage)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x94
    int (*showProgress)(void** progress, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x98
    int (*closeProgress)(void** progress); // +0x9c
    int (*roundToInteger)(double value); // +0xa0
    unsigned (*roundToUnsigned)(double value); // +0xa4
    double (*randomFraction)(void); // +0xa8
    void (*doubleToLongitude)(const double* value, ANGL48* longitude); // +0xac
    void (*longitudeToDouble)(double* value, const ANGL48* longitude); // +0xb0
    void (*doubleToLatitude)(const double* meters, SIF48* latitude); // +0xb4
    void (*latitudeToDouble)(double* meters, const SIF48* latitude); // +0xb8
    void (*getPositionOffset)(const LATLONALT* position, const LATLONALT* origin, void* offset); // +0xbc
    void (*movePosition)(const void* offset, const LATLONALT* origin, LATLONALT* moved); // +0xc0
    void (*binaryToRadians)(const void* binary, void* rotation); // +0xc4
    void (*radiansToBinary)(const void* rotation, void* binary); // +0xc8
    void (*buildRotationMatrix)(const void* rotation, void* matrix); // +0xcc
    void (*rotateByMatrix)(const void* vector, const void* matrix, void* rotated); // +0xd0
    void (*rotateByInverse)(const void* vector, const void* matrix, void* rotated); // +0xd4
    void (*getVectorRotation)(const void* vector, void* rotation); // +0xd8
    void (*positionToRadians)(const LATLONALT* position, double* latitude, double* longitude); // +0xdc
    double (*getDistance)(const LATLONALT* position, const LATLONALT* origin); // +0xe0
    void (*getDirection)(void* direction, double* distance, const LATLONALT* position, const LATLONALT* origin); // +0xe4
    void (*getGreatCircle)(const LATLONALT* from, const LATLONALT* to, double* bearing, double* distance); // +0xe8
    int (*loadVariables)(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // +0xec
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // +0xf0
    int (*loadVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf4
    int (*saveVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf8
    int (*readValue)(const char* section, const char* keyword, void* value, int format, const void* conversion, const char* path, FILETYPE type); // +0xfc
    int (*writeValue)(const char* section, const char* keyword, const void* value, int format, const void* conversion, const char* path, FILETYPE type); // +0x100
    void (*convertName)(const VariableName* names, int* value, char* text, int parse); // +0x104
    unsigned (*calculateChecksum)(const unsigned char* data, unsigned size); // +0x108
    unsigned (*compress1)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x10c
    unsigned (*compress2)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x110
    unsigned (*decompress1)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x114
    unsigned (*decompress2)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x118
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x11c ? 1 : -1];

#endif
