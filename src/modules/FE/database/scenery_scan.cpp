#include "module/assembler.h"
#include "database/surface.h"

// Bits of GLOBAL::fe_mode.
enum ScanMode {
    SCAN_KEEP_OBJECT = 0x01, // An object that does not fit into the buffer is offered again
    SCAN_WITHOUT_OBJECTS = 0x04,
    SCAN_WITHOUT_GROUND = 0x08
};

enum ScanState {
    SCAN_BEGIN = 0,
    SCAN_OBJECT_BANDS = 2,
    SCAN_OBJECTS = 3,
    SCAN_BORDER = 4,
    SCAN_SURFACE = 5,
    SCAN_RELEASE = 6,
    SCAN_SEED_FILE = 7,
    SCAN_SEED_LEVEL = 8,
    SCAN_SEEDS = 9,
    SCAN_END = 99
};

enum { SCAN_LIMIT = 15, FIRST_SEED_LEVEL = 8, LAST_SEED_LEVEL = 15 };

// Outcome of one step of the scan.
enum ScanStep {
    STEP_CONTINUE, // Look at g_scanState again
    STEP_NEXT_FILE,
    STEP_RETURN // ReadScenery is done
};

#pragma pack(push, 1)
// Head of an object record. The meaning of the bytes after the position depends on
// the type.
struct ScanObject {
    signed char type;
    MapPoint position;
    unsigned char distance; // +0x09, farthest one, nearest one for type 13
    unsigned char farDistance; // +0x0a, type 13
};
#pragma pack(pop)

// File offset within SceneryFile of the current seed section.
// GLOBAL: FE 0x20740a69
int g_seedSectionMember;
// GLOBAL: FE 0x20740a6d
int g_seedLevel;

// Returns to the file of the scan if a search has used the file list or if the file
// was removed. In the latter case the result is 0 and the scan has to go on with
// the next file.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20733c58
// FUNCTION: FE 0x20733c58
static int ResumeScan()
{
    if (g_scanInterrupted) {
        g_fileIndex = g_scanFile;
        g_areaIndex = g_scanArea;
        g_scanInterrupted = 0;
        if (!g_scanFileValid) {
            --g_fileIndex;
            return 0;
        }
        OpenSceneryFile();
    }
    g_sectionOffset = g_scanSectionOffset;
    return 1;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20733caa
// FUNCTION: FE 0x20733caa
bool SkipLatitudeBand()
{
    const BOUNDBOX& bounds = ImportTable.global.state->far_scan_bound;

    if ((g_record.latitudeBand.south << 9) - bounds.N >= 0 || (g_record.latitudeBand.north << 9) - bounds.S < 0) {
        g_bandPosition += 9;
        return true;
    }
    return false;
}

// EAX holds the offset.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20734731
// FUNCTION: FE 0x20734731
static void SetScanSection(int offset)
{
    g_sectionOffset = offset;
    g_scanBandPosition = offset;
    g_scanSectionOffset = offset;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20734741
// FUNCTION: FE 0x20734741
static void SkipObject()
{
    int header;

    g_objectPosition += GetObjectSize(&header);
}

// The steps below are parts of ReadScenery in retail.

static ScanStep ScanNextFile()
{
    const unsigned short mode = ImportTable.global.state->fe_mode;

    do {
        bool found = NextSceneryFile();
        g_scanFile = g_fileIndex;
        g_scanArea = g_areaIndex;
        g_scanFileValid = 1;
        if (!found) {
            g_scanState = mode & SCAN_WITHOUT_GROUND ? SCAN_END : SCAN_BORDER;
            return STEP_CONTINUE;
        }
    } while (!FileInScanBounds(g_currentFile));

    SetScanSection(g_currentFile->objectSection);
    if (g_currentFile->objectSection && !(mode & SCAN_WITHOUT_OBJECTS)) {
        OpenSceneryFile();
        g_scanState = SCAN_OBJECT_BANDS;
    } else {
        g_scanState = SCAN_SEED_FILE;
    }
    return STEP_CONTINUE;
}

// Decides whether the object in g_record is shown: by its distance, the near and
// far scan bounds and the exclusions of other files.
static bool IsObjectVisible()
{
    const GLOBAL* state = ImportTable.global.state;
    const ScanObject& object = (const ScanObject&)g_record;
    const signed char type = object.type;

    if (type != 14) {
        if (PointInBounds(&state->near_scan_bound, &object.position)) {
            if (type >= 7 && type < 10)
                return false;
        } else {
            if (!PointInBounds(&state->far_scan_bound, &object.position) || type < 7)
                return false;
        }

        const unsigned char distance = GetObjectDistance();
        if (type == 13)
            return distance >= object.distance && distance <= object.farDistance;
        if (distance > object.distance)
            return false;
    }
    return !IsPointExcluded(1, &object.position) && !IsObjectExcluded(object.type);
}

static ScanStep ScanObjects(void* buffer, int size, int* used, int* result)
{
    for (;;) {
        if ((short)++g_scanCount > SCAN_LIMIT) {
            *used = 0;
            break;
        }

        if (g_scanState == SCAN_OBJECT_BANDS) {
            if (!ReadScanLatitudeBand()) {
                g_scanState = SCAN_SEED_FILE;
                return STEP_CONTINUE;
            }
            if (SkipLatitudeBand()) {
                g_scanBandPosition += 9;
                continue;
            }
            g_objectPosition = g_record.latitudeBand.offset + g_sectionOffset;
            g_scanState = SCAN_OBJECTS;
            continue;
        }

        if (!ReadSceneryRecord(&g_objectPosition, 14)) {
            g_scanBandPosition += 9;
            g_scanState = SCAN_OBJECT_BANDS;
            return STEP_CONTINUE;
        }
        if (!IsObjectVisible()) {
            SkipObject();
            continue;
        }

        int header;
        int length = GetObjectSize(&header);
        if (length - size >= 0) {
            if (!(ImportTable.global.state->fe_mode & SCAN_KEEP_OBJECT))
                SkipObject();
            *used = GetObjectSize(&header);
            *result = -1;
            return STEP_RETURN;
        }
        length -= header;
        g_objectPosition += header;
        ImportTable.api.link->file_position_set_abort(g_databaseFile, g_objectPosition, POSITION_BEGINNING);
        ImportTable.api.link->file_read_abort(g_databaseFile, buffer, length, &g_bytesRead);
        g_objectPosition += length;
        *used = length;
        break;
    }
    *result = 1;
    return STEP_RETURN;
}

// Publishes the seeds at the four edges of the grid. GLOBAL declares the member as
// bounds, but the scan stores the first half of a seed in each part.
static void StoreBorderSeeds()
{
    GLOBAL* state = ImportTable.global.state;

    state->border_seed.S = *(const long*)GetGridCell(0, (unsigned)g_gridColumns >> 1);
    state->border_seed.N = *(const long*)GetGridCell(g_gridRows - 1, (unsigned)g_gridColumns >> 1);
    state->border_seed.W = *(const unsigned long*)GetGridCell((unsigned)g_gridRows >> 1, 0);
    state->border_seed.E = *(const unsigned long*)GetGridCell((unsigned)g_gridRows >> 1, g_gridColumns - 1);
}

static ScanStep ScanSurface(void* buffer, int size, int* used, int* result)
{
    const int commandSize = sizeof(SurfaceCommand);

    *result = -1;
    if (size < commandSize && ImportTable.global.state->fe_mode & SCAN_KEEP_OBJECT) {
        *used = commandSize;
        return STEP_RETURN;
    }

    GridCell* cell = g_grid;
    int row = 0;
    int column = 0;
    while (cell->shift == SURFACE_EMITTED) {
        ++cell;
        if (++column >= g_gridColumns) {
            column = 0;
            if (++row >= g_gridRows) {
                g_scanState = SCAN_RELEASE;
                return STEP_CONTINUE;
            }
        }
    }

    EmitBlock(cell, row, column);
    if (size < commandSize) {
        *used = commandSize;
        return STEP_RETURN;
    }
    *used = WriteSurfaceCommand((SurfaceCommand*)buffer);
    *result = 1;
    return STEP_RETURN;
}

// Continues with the next grid level that the file has seeds for. The levels finer
// than the grid are not used.
static ScanStep ScanSeedLevel()
{
    for (;;) {
        ++g_seedLevel;
        g_seedSectionMember += sizeof(int);
        if (g_seedSectionMember > offsetof(SceneryFile, seedSections) + (LAST_SEED_LEVEL - FIRST_SEED_LEVEL) * sizeof(int))
            break;
        int section = g_currentFile->seedSections[g_seedLevel - FIRST_SEED_LEVEL];
        if (!section)
            continue;
        int shift = g_gridBits - g_seedLevel;
        if (shift < 0)
            break;

        g_seedShift = shift;
        SetScanSection(section);
        if (!g_databaseFile)
            OpenSceneryFile();
        BeginSeedScan();
        g_scanState = SCAN_SEEDS;
        return STEP_CONTINUE;
    }
    CloseDatabaseFile();
    return STEP_NEXT_FILE;
}

static ScanStep RunScanStep(void* buffer, int size, int* used, char** path, int* result)
{
    ScanStep step;

    *result = 0;
    switch ((unsigned char)g_scanState) {
    case SCAN_BEGIN:
        if (g_scanState != SCAN_BEGIN)
            break;
        BeginScan();
        return STEP_NEXT_FILE;

    case SCAN_OBJECT_BANDS:
    case SCAN_OBJECTS:
        if (!ResumeScan())
            return STEP_NEXT_FILE;
        g_scanCount = 0;
        step = ScanObjects(buffer, size, used, result);
        if (step == STEP_RETURN && *result == 1)
            *path = g_currentAreaPath;
        return step;

    case SCAN_BORDER:
        StoreBorderSeeds();
        g_scanState = SCAN_SURFACE;
        return STEP_CONTINUE;

    case SCAN_SURFACE:
        return ScanSurface(buffer, size, used, result);

    case SCAN_RELEASE:
        ReleaseGrid();
        break;

    case SCAN_SEED_FILE:
        if (ImportTable.global.state->fe_mode & SCAN_WITHOUT_GROUND) {
            CloseDatabaseFile();
            return STEP_NEXT_FILE;
        }
        g_seedSectionMember = offsetof(SceneryFile, seedSections) - sizeof(int);
        g_seedLevel = FIRST_SEED_LEVEL - 1;
        g_scanState = SCAN_SEED_LEVEL;
        return ScanSeedLevel();

    case SCAN_SEED_LEVEL:
        return ScanSeedLevel();

    case SCAN_SEEDS:
        if (!ResumeScan())
            return STEP_NEXT_FILE;
        switch (ReadSeeds()) {
        case SEEDS_FINISHED:
            g_scanState = SCAN_SEED_LEVEL;
            return STEP_CONTINUE;
        case SEEDS_FOUND:
            StoreSeeds();
            break;
        }
        // The caller gets control after each record although it has no data yet.
        *used = 0;
        *result = 1;
        return STEP_RETURN;
    }

    g_scanState = SCAN_END;
    return STEP_RETURN;
}

// Main entry of the database. Each call returns the next piece of scenery in the
// scan bounds of GLOBAL: first all objects, then the ground. The result is 1 with
// the size of the data in used, which can be 0, or -1 with the required size if the
// buffer is too small, or 0 at the end of the scan. SetGridDetail starts a new one.
//
// The call that publishes the border seeds leaves one register too many on the
// stack in retail, so that EBX, ESI and EDI return shifted by one register.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20733ce5
// FUNCTION: FE 0x20733ce5
int ReadScenery(void* buffer, int size, int* used, char** path)
{
    int result;
    ScanStep step;

    EnterCriticalSection(&g_databaseLock);
    do {
        step = RunScanStep(buffer, size, used, path, &result);
        if (step == STEP_NEXT_FILE)
            step = ScanNextFile();
    } while (step != STEP_RETURN);
    LeaveCriticalSection(&g_databaseLock);
    return result;
}
