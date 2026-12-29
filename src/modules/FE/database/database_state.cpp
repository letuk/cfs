#include "database/database.h"

// Variables shared by the scenery database, the grid scan and the facility
// searches. Variables with one user are defined next to that user.

// GLOBAL: FE 0x20740139
AFILE* g_databaseFile;
// GLOBAL: FE 0x2074013d
unsigned long g_bytesRead;
// GLOBAL: FE 0x207402d5
unsigned g_areaIndex;
// GLOBAL: FE 0x207402d9
unsigned g_fileIndex;
// GLOBAL: FE 0x207402dd
char* g_currentAreaPath;
// GLOBAL: FE 0x207402e1
unsigned g_scanArea;
// GLOBAL: FE 0x207402e5
unsigned g_scanFile = 0xffffffff;
// GLOBAL: FE 0x207402e9
int g_scanFileValid = 1;
// GLOBAL: FE 0x207402ed
int g_scanInterrupted;
// GLOBAL: FE 0x207402f1
SceneryArea* g_areas;
// GLOBAL: FE 0x207402f5
unsigned g_areasSize;
// GLOBAL: FE 0x207402f9
unsigned g_areaCount;
// GLOBAL: FE 0x207402fd
SceneryFile* g_currentFile;
// GLOBAL: FE 0x20740301
SceneryArea* g_currentArea;
// GLOBAL: FE 0x20740305
unsigned short g_searchState;
// GLOBAL: FE 0x2074032a
StationOffset g_vorOffset;
// GLOBAL: FE 0x20740332
StationOffset g_stationOffset;
// GLOBAL: FE 0x2074073e
char g_path[256];
// GLOBAL: FE 0x2074083e
char g_sceneryDirectory[256];
// GLOBAL: FE 0x20740942
unsigned short g_scanState;
// Records read by the current call of ReadScenery, which stops after 15.
// GLOBAL: FE 0x20740948
unsigned short g_scanCount;
// GLOBAL: FE 0x2074094a
int g_bandPosition;
// GLOBAL: FE 0x2074094e
int g_objectPosition;
// GLOBAL: FE 0x20740952
int g_recordPosition;
// GLOBAL: FE 0x20740956
int g_scanBandPosition;
// GLOBAL: FE 0x2074096a
const LATLONALT* g_searchPosition;
// GLOBAL: FE 0x20740a1b
ObjectExclusion* g_exclusions;
// GLOBAL: FE 0x20740a1f
unsigned short g_exclusionCount;
// GLOBAL: FE 0x20740a53
int g_sectionOffset;
// GLOBAL: FE 0x20740a57
int g_scanSectionOffset;
// GLOBAL: FE 0x20740a5b
int g_recordOffset;
// GLOBAL: FE 0x20740a67
unsigned short g_gridBits = 8;
// GLOBAL: FE 0x20740a71
int g_seedShift;
// GLOBAL: FE 0x20740a75
int g_gridColumns;
// GLOBAL: FE 0x20740a79
int g_gridRows;
// GLOBAL: FE 0x20740a7d
struct GridCell* g_grid;
// Retail fills the buffer with the word 0x00a7. No reader depends on it.
// GLOBAL: FE 0x20740aee
SceneryRecord g_record;
// GLOBAL: FE 0x20740f3a
unsigned short g_loadAllWorldSets;
// GLOBAL: FE 0x20741867
CRITICAL_SECTION g_databaseLock;
// GLOBAL: FE 0x20745cf0
int g_indexedFileCount;
// GLOBAL: FE 0x20745d00
char g_textureDirectory[256];
