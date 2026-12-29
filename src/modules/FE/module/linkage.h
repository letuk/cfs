#ifndef FE_LINKAGE_H
#define FE_LINKAGE_H

#include "module/imports.h"

#ifdef __cplusplus
extern "C" {
#endif

// Writable FS6 module 18 ABI. Entry addresses and argument counts are verified
// against retail. Names are reconstructions.
struct FacilityCriterion;
struct FacilityEntry;
struct FacilityId;
struct FacilityReference;
struct FacilityResult;

typedef struct FeLinkage {
    FS6LINK header;
    int (*readScenery)(void* buffer, int size, int* used, char** path); // +0x18
    int (*readTexture)(void* output, char* name, char* directory, FILETYPE type); // +0x1c
    int (*nextSceneryRecord)(unsigned short next, void** record, int* size); // +0x20
    int (*findComStation)(unsigned short frequency, const LATLONALT* position, void** record); // +0x24
    int (*findNdbStation)(unsigned short frequency, unsigned char extension, const LATLONALT* position, void* record); // +0x28
    int (*findVorStation)(unsigned short frequency, const LATLONALT* position, void* record); // +0x2c
    int (*getMagneticVariation)(const LATLONALT* position); // +0x30
    int (*nextFacilityGroup)(void** record, unsigned long* size); // +0x34
    int (*nextFacility)(void** record, unsigned long* size); // +0x38
    int (*readLibraryObject)(const GUID* id, void* buffer, unsigned short next, unsigned capacity, unsigned long* size); // +0x3c
    int (*nextLibraryObject)(void* header, int first); // +0x40
    int (*nextComArea)(unsigned short mode, void* buffer, unsigned capacity, unsigned* required); // +0x44
    void (*resetSearches)(unsigned short recordsOnly); // +0x48
    void (*setGridDetail)(unsigned short bits); // +0x4c
    void (*updateDatabase)(void); // +0x50
    void (*beginFacilityGroup)(int position, unsigned area, unsigned file); // +0x54
    void (*setSearchBounds)(const LATLONALT* position, int radius, BOUNDBOX* bounds); // +0x58
    int (*boundsOverlap)(const BOUNDBOX* a, const BOUNDBOX* b); // +0x5c, returns a leftover value
    int (*boundsContain)(const BOUNDBOX* bounds, const struct MapPoint* point); // +0x60
    int (*latitudeToCell)(const long* latitude, unsigned short bits); // +0x64
    void (*cellToLatitude)(short index, unsigned short bits, SIF48* latitude); // +0x68
    unsigned (*longitudeToCell)(const unsigned long* longitude, unsigned short bits); // +0x6c
    void (*cellToLongitude)(unsigned short index, unsigned short bits, ANGL48* longitude); // +0x70
    int (*addSceneryFile)(unsigned area, char* name); // +0x74
    void (*removeSceneryFile)(unsigned area, char* name); // +0x78
    int (*showSceneryLibrary)(void); // +0x7c
    int (*getIndexedFiles)(GUID** ids, unsigned* count); // +0x80
    int (*readFacilityNameIndex)(GUID* id, void** index); // +0x84
    int (*readFacilityRecords)(GUID* id, unsigned offset, int type, void** records, unsigned* size); // +0x88
    int (*readFacilityGroup)(GUID* id, unsigned offset, int type, void** records, unsigned* size); // +0x8c
    void (*readLinkedFacility)(struct FacilityEntry* entry, struct FacilityResult* result); // +0x90
    void (*findFacilitiesByName)(char* name, struct FacilityId* scope, struct FacilityResult* result); // +0x94
    void (*findFacilities)(struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // +0x98
    void (*findFacilitiesInBounds)(const ANGL48* bounds, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // +0x9c
    void (*findNearestFacilities)(const void* position, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // +0xa0
    void (*findFacilitiesNear)(const void* position, double distance, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // +0xa4
    void (*findFacilitiesWithin)(const void* position, double distance, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // +0xa8
    void (*findGroupOfFacility)(struct FacilityReference* reference, struct FacilityCriterion* group, struct FacilityResult* result); // +0xac
} FeLinkage;
typedef char CheckFeLinkage[sizeof(FeLinkage) == 0xb0 ? 1 : -1];

extern __declspec(dllexport) FeLinkage Linkage;

void ModuleInit(void); // 0x20731020
void ModuleDeinit(void); // 0x207311f3

int ReadScenery(void* buffer, int size, int* used, char** path); // 0x20733ce5, Linkage +0x18
int ReadTexture(void* output, char* name, char* directory, FILETYPE type); // 0x2073de70, Linkage +0x1c
int NextSceneryRecord(unsigned short next, void** record, int* size); // 0x207347c9, Linkage +0x20
int FindComStation(unsigned short frequency, const LATLONALT* position, void** record); // 0x207344c9, Linkage +0x24
int FindNdbStation(unsigned short frequency, unsigned char extension, const LATLONALT* position, void* record); // 0x20734250, Linkage +0x28
int FindVorStation(unsigned short frequency, const LATLONALT* position, void* record); // 0x20734a3e, Linkage +0x2c
int GetMagneticVariation(const LATLONALT* position); // 0x20735269, Linkage +0x30
int NextFacilityGroup(void** record, unsigned long* size); // 0x2073563f, Linkage +0x34
int NextFacility(void** record, unsigned long* size); // 0x2073583c, Linkage +0x38
int ReadLibraryObject(const GUID* id, void* buffer, unsigned short next, unsigned capacity, unsigned long* size); // 0x20735982, Linkage +0x3c
int NextLibraryObject(void* header, int first); // 0x20735c56, Linkage +0x40
int NextComArea(unsigned short mode, void* buffer, unsigned capacity, unsigned* required); // 0x20735eac, Linkage +0x44
void ResetSearches(unsigned short recordsOnly); // 0x2073474d, Linkage +0x48
void SetGridDetail(unsigned short bits); // 0x20731f20, Linkage +0x4c
void UpdateDatabase(void); // 0x207355eb, Linkage +0x50
void BeginFacilityGroup(int position, unsigned area, unsigned file); // 0x207357ca, Linkage +0x54
void SetSearchBounds(const LATLONALT* position, int radius, BOUNDBOX* bounds); // 0x20733397, Linkage +0x58
int BoundsOverlap(const BOUNDBOX* a, const BOUNDBOX* b); // 0x20732e2a, Linkage +0x5c
int BoundsContain(const BOUNDBOX* bounds, const struct MapPoint* point); // 0x20732eea, Linkage +0x60
int LatitudeToCell(const long* latitude, unsigned short bits); // 0x2073324a, Linkage +0x64
void CellToLatitude(short index, unsigned short bits, SIF48* latitude); // 0x207332b6, Linkage +0x68
unsigned LongitudeToCell(const unsigned long* longitude, unsigned short bits); // 0x20733348, Linkage +0x6c
void CellToLongitude(unsigned short index, unsigned short bits, ANGL48* longitude); // 0x20733369, Linkage +0x70
int AddSceneryFile(unsigned area, char* name); // 0x207334b8, Linkage +0x74
void RemoveSceneryFile(unsigned area, char* name); // 0x20733a96, Linkage +0x78
int ShowSceneryLibrary(void); // 0x20736b20, Linkage +0x7c
int GetIndexedFiles(GUID** ids, unsigned* count); // 0x2073c990, Linkage +0x80
int ReadFacilityNameIndex(GUID* id, void** index); // 0x2073ca60, Linkage +0x84
int ReadFacilityRecords(GUID* id, unsigned offset, int type, void** records, unsigned* size); // 0x2073cd20, Linkage +0x88
int ReadFacilityGroup(GUID* id, unsigned offset, int type, void** records, unsigned* size); // 0x2073ce90, Linkage +0x8c
void ReadLinkedFacility(struct FacilityEntry* entry, struct FacilityResult* result); // 0x2073d990, Linkage +0x90
void FindFacilitiesByName(char* name, struct FacilityId* scope, struct FacilityResult* result); // 0x2073d2c0, Linkage +0x94
void FindFacilities(struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // 0x2073d340, Linkage +0x98
void FindFacilitiesInBounds(const ANGL48* bounds, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // 0x2073d420, Linkage +0x9c
void FindNearestFacilities(const void* position, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // 0x2073d570, Linkage +0xa0
void FindFacilitiesNear(const void* position, double distance, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // 0x2073d6a0, Linkage +0xa4
void FindFacilitiesWithin(const void* position, double distance, struct FacilityId* scope, struct FacilityCriterion* criteria, unsigned count, struct FacilityResult* result); // 0x2073d7d0, Linkage +0xa8
void FindGroupOfFacility(struct FacilityReference* reference, struct FacilityCriterion* group, struct FacilityResult* result); // 0x2073d8a0, Linkage +0xac

#ifdef __cplusplus
}
#endif

#endif
