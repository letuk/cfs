#include "database/database.h"

// Variables shared by the scenery database, the grid scan and the facility
// searches. Variables with one user are defined next to that user.

// Retail: 0x20740139
AFILE* g_databaseFile;
// Retail: 0x2074013d
unsigned long g_bytesRead;
// Retail: 0x207402d5
unsigned g_areaIndex;
// Retail: 0x207402d9
unsigned g_fileIndex;
// Retail: 0x207402dd
char* g_currentAreaPath;
// Retail: 0x207402e1
unsigned g_scanArea;
// Retail: 0x207402e5
unsigned g_scanFile = 0xffffffff;
// Retail: 0x207402e9
int g_scanFileValid = 1;
// Retail: 0x207402ed
int g_scanInterrupted;
// Retail: 0x207402f1
SceneryArea* g_areas;
// Retail: 0x207402f5
unsigned g_areasSize;
// Retail: 0x207402f9
unsigned g_areaCount;
// Retail: 0x207402fd
SceneryFile* g_currentFile;
// Retail: 0x20740301
SceneryArea* g_currentArea;
// Retail: 0x20740305
unsigned short g_searchState;
// Retail: 0x2074032a
StationOffset g_vorOffset;
// Retail: 0x20740332
StationOffset g_stationOffset;
// Retail: 0x2074073e
char g_path[256];
// Retail: 0x2074083e
char g_sceneryDirectory[256];
// Retail: 0x20740942
unsigned short g_scanState;
// Records read by the current call of ReadScenery, which stops after 15.
// Retail: 0x20740948
unsigned short g_scanCount;
// Retail: 0x2074094a
int g_bandPosition;
// Retail: 0x2074094e
int g_objectPosition;
// Retail: 0x20740952
int g_recordPosition;
// Retail: 0x20740956
int g_scanBandPosition;
// Retail: 0x2074096a
const LATLONALT* g_searchPosition;
// Retail: 0x20740a1b
ObjectExclusion* g_exclusions;
// Retail: 0x20740a1f
unsigned short g_exclusionCount;
// Retail: 0x20740a53
int g_sectionOffset;
// Retail: 0x20740a57
int g_scanSectionOffset;
// Retail: 0x20740a5b
int g_recordOffset;
// Retail: 0x20740a67
unsigned short g_gridBits = 8;
// Retail: 0x20740a71
int g_seedShift;
// Retail: 0x20740a75
int g_gridColumns;
// Retail: 0x20740a79
int g_gridRows;
// Retail: 0x20740a7d
struct GridCell* g_grid;
// Retail fills the buffer with the word 0x00a7. No reader depends on it.
// Retail: 0x20740aee
SceneryRecord g_record;
// Retail: 0x20740f3a
unsigned short g_loadAllWorldSets;
// Retail: 0x20741867
CRITICAL_SECTION g_databaseLock;
