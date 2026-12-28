#ifndef FS6_NAVIGATION_H
#define FS6_NAVIGATION_H

#include "global.h"

// FrontUI PDB types 0x10bc, 0x10e1 and 0x1215. GLOBAL already declares
// the VOR_ADF_INFO tag and holds a pointer to the receiver table.
#pragma pack(push, 4)
typedef struct LLA2416 {
    char stream[8];
} LLA2416;

typedef struct VOR_INFO_STRUCTURE {
    LATLONALT lla;
    unsigned short signal_strength;
    unsigned short magvar;
    unsigned char code;
    unsigned short localizer_direction;
    unsigned short range;
    char ident[6];
    char vor_name[25];
    LLA2416 ils_gs_lla;
    unsigned short ils_gs_slope;
    unsigned short dme_flags;
    LLA2416 dme_lla;
} VOR_INFO_STRUCTURE;

struct VOR_ADF_INFO {
    VOR_INFO_STRUCTURE* vor1_offset;
    VOR_INFO_STRUCTURE* vor2_offset;
    struct ADF_INFO_STRUCTURE* adf_offset;
};
#pragma pack(pop)

typedef char VerifyPdb_LLA2416[sizeof(LLA2416) == 8 ? 1 : -1];
typedef char VerifyPdb_VOR_INFO_STRUCTURE[
    sizeof(VOR_INFO_STRUCTURE) == 88 &&
    offsetof(VOR_INFO_STRUCTURE, lla) == 0 &&
    offsetof(VOR_INFO_STRUCTURE, signal_strength) == 24 &&
    offsetof(VOR_INFO_STRUCTURE, magvar) == 26 &&
    offsetof(VOR_INFO_STRUCTURE, code) == 28 &&
    offsetof(VOR_INFO_STRUCTURE, localizer_direction) == 30 &&
    offsetof(VOR_INFO_STRUCTURE, range) == 32 &&
    offsetof(VOR_INFO_STRUCTURE, ident) == 34 &&
    offsetof(VOR_INFO_STRUCTURE, vor_name) == 40 &&
    offsetof(VOR_INFO_STRUCTURE, ils_gs_lla) == 65 &&
    offsetof(VOR_INFO_STRUCTURE, ils_gs_slope) == 74 &&
    offsetof(VOR_INFO_STRUCTURE, dme_flags) == 76 &&
    offsetof(VOR_INFO_STRUCTURE, dme_lla) == 78 ? 1 : -1];
typedef char VerifyPdb_VOR_ADF_INFO[
    sizeof(VOR_ADF_INFO) == 12 &&
    offsetof(VOR_ADF_INFO, vor1_offset) == 0 &&
    offsetof(VOR_ADF_INFO, vor2_offset) == 4 &&
    offsetof(VOR_ADF_INFO, adf_offset) == 8 ? 1 : -1];

#endif
