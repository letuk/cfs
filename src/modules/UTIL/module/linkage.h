#ifndef UTIL_LINKAGE_H
#define UTIL_LINKAGE_H

#include "module/functions.h"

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
    void (*transferFields)(const void* source, const FieldTransfer* fields, int count); // +0x78
    int (*readDialogFields)(DialogField* fields, int count, void* dialog, int checkOnly); // +0x7c
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog); // +0x80
    int (*findFiles)(FoundFile** files, unsigned* count, const char* directory, const char* pattern, FILETYPE type); // +0x84
    int (*findFlights)(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, FoundFlight** flights,
        int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
        int (*readDetails)(char* path, char* details), int order); // +0x88
    char* (*longerText)(char* first, char* second); // +0x8c
    int (*directoryExists)(const char* path); // +0x90
    int (*showMessage)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x94
    int (*showProgress)(ProgressMessage** progress, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x98
    int (*closeProgress)(ProgressMessage** progress); // +0x9c
    int (*roundToInteger)(double value); // +0xa0
    unsigned (*roundToUnsigned)(double value); // +0xa4
    double (*randomFraction)(void); // +0xa8
    void (*doubleToLongitude)(const double* value, ANGL48* longitude); // +0xac
    void (*longitudeToDouble)(double* value, const ANGL48* longitude); // +0xb0
    void (*doubleToLatitude)(const double* meters, SIF48* latitude); // +0xb4
    void (*latitudeToDouble)(double* meters, const SIF48* latitude); // +0xb8
    void (*getPositionOffset)(const LATLONALT* position, const LATLONALT* origin, Vector* offset); // +0xbc
    void (*movePosition)(const Vector* offset, const LATLONALT* origin, LATLONALT* moved); // +0xc0
    void (*binaryToRadians)(const BinaryRotation* binary, Rotation* rotation); // +0xc4
    void (*radiansToBinary)(const Rotation* rotation, BinaryRotation* binary); // +0xc8
    void (*buildRotationMatrix)(const Rotation* rotation, RotationMatrix* matrix); // +0xcc
    void (*rotateByMatrix)(const Vector* vector, const RotationMatrix* matrix, Vector* rotated); // +0xd0
    void (*rotateByInverse)(const Vector* vector, const RotationMatrix* matrix, Vector* rotated); // +0xd4
    void (*getVectorRotation)(const Vector* vector, Rotation* rotation); // +0xd8
    void (*positionToRadians)(const LATLONALT* position, double* latitude, double* longitude); // +0xdc
    double (*getDistance)(const LATLONALT* position, const LATLONALT* origin); // +0xe0
    void (*getDirection)(Vector* direction, double* distance, const LATLONALT* position, const LATLONALT* origin); // +0xe4
    void (*getGreatCircle)(const LATLONALT* from, const LATLONALT* to, double* bearing, double* distance); // +0xe8
    int (*loadVariables)(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // +0xec
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // +0xf0
    int (*loadVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf4
    int (*saveVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf8
    int (*readValue)(const char* section, const char* keyword, void* value, VariableFormat format, const void* conversion, const char* path, FILETYPE type); // +0xfc
    int (*writeValue)(const char* section, const char* keyword, const void* value, VariableFormat format, const void* conversion, const char* path, FILETYPE type); // +0x100
    void (*convertName)(const VariableName* names, int* value, char* text, int parse); // +0x104
    unsigned (*calculateChecksum)(const unsigned char* data, unsigned size); // +0x108
    unsigned (*compress1)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x10c
    unsigned (*compress2)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x110
    unsigned (*decompress1)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x114
    unsigned (*decompress2)(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // +0x118
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x11c ? 1 : -1];

extern __declspec(dllexport) UtilityLinkage Linkage;

#endif
