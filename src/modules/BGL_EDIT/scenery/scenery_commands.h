#ifndef BGL_EDIT_SCENERY_COMMANDS_H
#define BGL_EDIT_SCENERY_COMMANDS_H

#include <windows.h>
#include <stddef.h>

// Commands of scenery files. WriteScenerySource uses the names of the macros in the
// original include files, for example IFIN1.
#define SCENERY_JUMP 0x0d
#define SCENERY_RETURN 0x22
#define SCENERY_IFIN1 0x24
#define SCENERY_ADDOBJ 0x32
#define SCENERY_INSTANCE_CALL 0x33
#define SCENERY_SHADOW_CALL 0x3f
#define SCENERY_TEXTURE_RUNWAY 0x44
#define SCENERY_LIBRARY_CALL 0x63
#define SCENERY_ADDCAT 0x74
#define SCENERY_BGL 0x76
#define SCENERY_SCALE_AGL 0x77
#define SCENERY_CRASH_INDIRECT 0x95
#define SCENERY_BUILDING 0xa0

// Bytes that start an entry of the object data.
#define RECORD_END 0x00
#define RECORD_OBJECT 0x0a
#define RECORD_LATITUDE_BAND 0x15

#define SCENERY_IMAGE_COMPLEXITY 0x346
#define SCENERY_CAT_RUNWAY 0x18
#define SCENERY_UNIT_SCALE 0x10000

// Byte offsets from the start of the command that branches.
#define SCENERY_SHADOW_OFFSET 14
#define SCENERY_ADDOBJ_OFFSET 8
#define SCENERY_INSTANCE_OFFSET 12

#pragma pack(push, 1)

// Start of a scenery file. The bounds use the integral parts of the coordinates.
typedef struct SceneryHeader {
    unsigned short version;
    long north;
    long south;
    unsigned long east;
    unsigned long west;
    unsigned char unknown12[0x28];
    int objects; // +0x3a, offset of the first latitude band, 0 without objects
    unsigned char unknown3e[0x42];
} SceneryHeader;
typedef char CheckSceneryHeader[sizeof(SceneryHeader) == 0x80 ? 1 : -1];

// Position in scenery commands. Fractions come first.
typedef struct SceneryPosition {
    unsigned short latitudeFraction;
    long latitude;
    unsigned short longitudeFraction;
    unsigned long longitude;
    unsigned short altitudeFraction;
    long altitude;
} SceneryPosition;
typedef char CheckSceneryPosition[sizeof(SceneryPosition) == 0x12 ? 1 : -1];

// Objects are grouped by bands of latitude. The offset counts from the first band.
typedef struct LatitudeBand {
    unsigned char type; // RECORD_LATITUDE_BAND
    short south;
    short north;
    int offset;
} LatitudeBand;
typedef char CheckLatitudeBand[sizeof(LatitudeBand) == 9 ? 1 : -1];

// Header of an object. The commands follow it.
typedef struct ObjectRecord {
    unsigned char type; // RECORD_OBJECT
    long latitude;
    unsigned long longitude;
    unsigned char range;
    unsigned char size; // With the header
} ObjectRecord;
typedef char CheckObjectRecord[sizeof(ObjectRecord) == 11 ? 1 : -1];

// Skips the object unless the scenery complexity (variable 0x346) lies in the limits.
typedef struct DensityCondition {
    unsigned short command; // SCENERY_IFIN1
    unsigned short elseOffset;
    unsigned short variable;
    short minimum;
    short maximum;
} DensityCondition;
typedef char CheckDensityCondition[sizeof(DensityCondition) == 10 ? 1 : -1];

typedef struct CrashIndirect {
    unsigned short command;
    unsigned short offset;
    unsigned short category;
    unsigned short alternateOffset;
    unsigned char flags;
    unsigned char density;
} CrashIndirect;
typedef char CheckCrashIndirect[sizeof(CrashIndirect) == 10 ? 1 : -1];

// Commands submitted to the drawing queue for the current library object.
typedef struct LibraryDrawing {
    unsigned short header;
    unsigned short scaleAgl;
    unsigned short scaleOffset;
    unsigned short unknown06;
    unsigned short radius;
    unsigned short unknown0a;
    unsigned scale;
    SceneryPosition position;
    unsigned short instanceCall;
    unsigned short instanceOffset;
    unsigned short pitch;
    unsigned short bank;
    unsigned short heading;
    unsigned short instanceReturn;
    unsigned short libraryCall;
    unsigned short unknown30;
    GUID id;
    unsigned short end;
} LibraryDrawing;
typedef char CheckLibraryDrawing[sizeof(LibraryDrawing) == 0x44 ? 1 : -1];

// Common start of the objects with a shadow.
typedef struct ObjectCommands {
    unsigned short shadowCall; // SCENERY_SHADOW_CALL
    unsigned short shadowOffset;
    unsigned short addObject; // +0x04, SCENERY_ADDOBJ
    unsigned short objectOffset;
    unsigned short jump; // +0x08, SCENERY_JUMP
    unsigned short jumpOffset;
    unsigned short header; // +0x0c, SCENERY_BGL
    unsigned short scaleAgl; // +0x0e, SCENERY_SCALE_AGL
    unsigned short scaleOffset;
    unsigned short unknown12;
    unsigned short radius; // +0x14
    unsigned short unknown16;
    unsigned scale; // +0x18
    SceneryPosition position; // +0x1c
    unsigned short call; // +0x2e, SCENERY_LIBRARY_CALL or SCENERY_INSTANCE_CALL
    union {
        struct {
            unsigned short unknown;
            GUID id; // +0x32
        } library;
        struct {
            unsigned short offset;
            unsigned short pitch;
            unsigned short bank;
            unsigned short heading; // +0x36
            unsigned short end; // +0x38, SCENERY_RETURN
            unsigned short libraryCall; // +0x3a, SCENERY_LIBRARY_CALL
            unsigned short unknown;
            GUID id; // +0x3e
        } rotated;
    } object;
} ObjectCommands;
typedef char CheckObjectCommands[sizeof(ObjectCommands) == 0x4e ? 1 : -1];

// Parts of a record with a library object, one behind the other.
typedef union RecordPart {
    ObjectRecord header;
    DensityCondition condition; // Only with a density
    CrashIndirect crash;
    ObjectCommands object;
} RecordPart;

// Runway
typedef struct RunwayCommands {
    unsigned short addCategory; // SCENERY_ADDCAT
    unsigned short offset;
    unsigned short category;
    unsigned short jump; // +0x06, SCENERY_JUMP
    unsigned short jumpOffset;
    unsigned short runway; // +0x0a, SCENERY_TEXTURE_RUNWAY
    SceneryPosition position; // +0x0c
    unsigned short heading; // +0x1e
    unsigned short length; // +0x20
    unsigned short width; // +0x22
    unsigned short unknown24[2];
    unsigned char surface; // +0x28
    unsigned char unknown29[33]; // Meaning unknown
    unsigned short end;
} RunwayCommands;
typedef char CheckRunwayCommands[offsetof(RunwayCommands, surface) == 0x28 ? 1 : -1];
typedef char CheckRunwaySize[sizeof(RunwayCommands) == 0x4c ? 1 : -1];

// Operands of SCENERY_BUILDING
typedef struct BuildingParameters {
    unsigned short command; // SCENERY_BUILDING
    unsigned short unknown;
    unsigned short type; // One more than the choice in the dialog
    unsigned short textures[4]; // Bottom, windows, top, roof
    unsigned short width;
    unsigned short lowerHeight;
    unsigned short middleHeight;
    unsigned short topHeight;
    unsigned short length;
    unsigned short repeats[7];
} BuildingParameters;
typedef char CheckBuildingParameters[sizeof(BuildingParameters) == 0x26 ? 1 : -1];

// Building, with the crash command in front
typedef struct BuildingCommands {
    CrashIndirect crash;
    unsigned short shadowCall; // +0x0a, SCENERY_SHADOW_CALL
    unsigned short shadowOffset;
    unsigned short addObject; // +0x0e, SCENERY_ADDOBJ
    unsigned short objectOffset;
    unsigned short jump; // +0x12, SCENERY_JUMP
    unsigned short jumpOffset;
    unsigned short scaleAgl; // +0x16, SCENERY_SCALE_AGL
    unsigned short scaleOffset;
    unsigned short unknown1a;
    unsigned short radius; // +0x1c
    unsigned short unknown1e;
    unsigned scale; // +0x20
    SceneryPosition position; // +0x24
    union {
        struct {
            unsigned short call; // +0x36, SCENERY_INSTANCE_CALL
            unsigned short offset;
            unsigned short pitch;
            unsigned short bank;
            unsigned short heading; // +0x3e
            unsigned short end; // SCENERY_RETURN
            BuildingParameters building; // +0x42
        } rotated;
        BuildingParameters building; // +0x36
    } object;
} BuildingCommands;
typedef char CheckBuildingCommands[sizeof(BuildingCommands) == 0x68 ? 1 : -1];

#pragma pack(pop)

#endif
