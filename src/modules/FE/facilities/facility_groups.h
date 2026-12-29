#ifndef FE_FACILITY_GROUPS_H
#define FE_FACILITY_GROUPS_H

#include "database/database.h"

#pragma pack(push, 1)
// Header of a group in the facility section of a BGL file.
typedef struct FacilityGroupHeader {
    unsigned char type;
    unsigned short size; // with this header
    int facilities; // +0x03, offset in the section
} FacilityGroupHeader;
typedef char CheckFacilityGroupHeader[sizeof(FacilityGroupHeader) == 7 ? 1 : -1];

// Record of NextFacilityGroup. The size counts the data only.
typedef struct FacilityGroup {
    unsigned area;
    unsigned file;
    int facilities; // +0x08, position in the file
    unsigned char data[1]; // +0x0c
} FacilityGroup;
typedef char CheckFacilityGroup[offsetof(FacilityGroup, data) == 0x0c ? 1 : -1];
#pragma pack(pop)

#endif
