#ifndef FACILITIES_SERVICES_H
#define FACILITIES_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>

// Callback tables of the modules in the import table. Offsets come from the retail call
// sites, prototypes from the reconstructed modules named in the comments.

// CHAIN.DLL, module 4.
typedef struct EventLinkage {
    FS6LINK header;
    void* unknown18[2];
    void (*post)(unsigned event, unsigned value, unsigned data); // +0x20
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// Records of the facility index of a scenery file. See src/modules/FE/index/facility_index.h.
typedef struct FacilityId {
    GUID file;
    unsigned position; // +0x10, position in the file. 0 stands for the whole index
} FacilityId;
typedef char CheckFacilityId[sizeof(FacilityId) == 0x14 ? 1 : -1];

typedef enum FacilityRecordType {
    RECORD_GROUP = 1, // the children of a record
    RECORD_AIRPORT = 0x10001,
    RECORD_RUNWAY = 0x10002, // one direction
    RECORD_START = 0x10003, // position on the ground
    RECORD_STATION = 0x10004, // VOR, NDB or ILS
    RECORD_10005 = 0x10005, // parking position or another start. The meaning is open
    RECORD_NAME = 0x10006,
    RECORD_FREQUENCIES = 0x20001,
    RECORD_NAMES = 0x30001,
    RECORD_NAME_ENTRY = 0x30002
} FacilityRecordType;

typedef struct FacilityRecord {
    int type; // FacilityRecordType
    int size; // of the data behind this header
} FacilityRecord;

// FE.DLL, module 18. Prototypes from src/modules/FE/module/linkage.h.
typedef struct SceneryLinkage {
    FS6LINK header;
    void* unknown18[7];
    int (*nextFacilityGroup)(void** record, unsigned long* size); // +0x34
    int (*nextFacility)(void** record, unsigned long* size); // +0x38
    void* unknown3c[5];
    void (*updateDatabase)(void); // +0x50
    void (*beginFacilityGroup)(int position, unsigned area, unsigned file); // +0x54
    void* unknown58[10];
    int (*getIndexedFiles)(GUID** ids, unsigned* count); // +0x80
    int (*readFacilityNameIndex)(GUID* id, void** index); // +0x84
    int (*readFacilityRecords)(FacilityId* id, unsigned offset, int type, void** records, unsigned* size); // +0x88
    int (*readFacilityGroup)(FacilityId* id, unsigned offset, int type, void** records, unsigned* size); // +0x8c
} SceneryLinkage;
typedef char CheckSceneryLinkage[offsetof(SceneryLinkage, getIndexedFiles) == 0x80 && sizeof(SceneryLinkage) == 0x90 ? 1 : -1];

// FLIGHT.DLL, module 44.
typedef struct FlightLinkage {
    FS6LINK header;
    void* unknown18[3];
    int (*showSelectFlightDialog)(void); // +0x24
    void* unknown28;
    int (*saveTemporaryFlight)(void); // +0x2c
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x30 ? 1 : -1];

// MAIN.DLL, module 3.
typedef struct MainLinkage {
    FS6LINK header;
    void* unknown18;
    void (*limitLatitude)(void); // +0x1c
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0x20 ? 1 : -1];

// NUMERIC.DLL, module 17.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18
    int (*parseValue)(const char* text, int format, void* value); // +0x1c
    int (__cdecl *printText)(char* text, const char* format, ...); // +0x20
    int (*parseValueInRange)(const char* text, int format, void* value, const void* limits); // +0x24
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x28 ? 1 : -1];

// Description of a variable in a dialog. See src/modules/UTIL/dialogs/dialog_fields.h.
typedef struct DialogField {
    int control; // Kind of the control at the offset.
    int offset; // Position of the control in the dialog block.
    int format; // Type of the variable, 0x10xx for text converted by NUMERIC.
    void* variable;
    int global; // 1: variable is an offset in GLOBAL.
} DialogField;
typedef char CheckDialogField[sizeof(DialogField) == 0x14 ? 1 : -1];

// Run of values to copy from a packed record. The types select the conversion.
typedef struct FieldTransfer {
    int count;
    int sourceType;
    int targetType;
    void* target;
} FieldTransfer;
typedef char CheckFieldTransfer[sizeof(FieldTransfer) == 0x10 ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[5];
    void (*sinCos)(unsigned short angle, short* sine, short* cosine); // +0x2c
    void* unknown30[4];
    void (*shortMetersToLongitude)(const int* meters, const SIF48* latitude, ANGL48* longitude); // +0x40
    void* unknown44;
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void* unknown4c[11];
    void (*transferFields)(const void* source, const FieldTransfer* fields, int count); // +0x78
    int (*readDialogFields)(DialogField* fields, int count, void* dialog, int checkOnly); // +0x7c
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog); // +0x80
    void* unknown84[11];
    void (*longitudeToDouble)(double* value, const ANGL48* longitude); // +0xb0
    void (*doubleToLatitude)(const double* meters, SIF48* latitude); // +0xb4
    void (*latitudeToDouble)(double* meters, const SIF48* latitude); // +0xb8
} UtilityLinkage;
typedef char CheckUtilityLinkage[offsetof(UtilityLinkage, transferFields) == 0x78 &&
    offsetof(UtilityLinkage, longitudeToDouble) == 0xb0 && sizeof(UtilityLinkage) == 0xbc ? 1 : -1];

#endif
