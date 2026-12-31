#ifndef FACILITIES_LINKAGE_H
#define FACILITIES_LINKAGE_H

#include "database/facility_database.h"
#include "dialogs/dialogs.h"

void ModuleInit(void); // 0x20721020
void ModuleDeinit(void); // 0x20721030

typedef struct FacilitiesLinkage {
    FS6LINK header;
    int (*findFacilities)(FacilityCriteria* path, FacilityCriterion* criterion, FacilityMatches* matches, int unique); // +0x18
    int (*getFacilityPath)(NodePosition node, FacilityCriteria* path, FacilityMatches* matches); // +0x1c
    int (*readFacilityNode)(NodePosition node, FacilityNode** data, unsigned* size); // +0x20
    int (*showAirportDialog)(AirportSelection* selection, LATLONALTPBH* position); // +0x24
    int (*showPositionDialog)(void); // +0x28
    int (*updateDatabase)(void); // +0x2c
    int (*showFacilityDirectory)(void); // +0x30
    int (*moveToPosition)(LATLONALTPBH* position); // +0x34
} FacilitiesLinkage;
typedef char CheckFacilitiesLinkage[sizeof(FacilitiesLinkage) == 0x38 ? 1 : -1];

extern __declspec(dllexport) FacilitiesLinkage Linkage;

#endif
