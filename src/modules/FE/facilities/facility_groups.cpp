#include "module/assembler.h"
#include "facilities/facility_groups.h"

// Position of the next group, kept apart from g_recordPosition because the caller
// reads the facilities of a group between two groups.
// GLOBAL: FE 0x20740a63
int g_facilityGroupPosition;

// Returns the next group of facilities from all scenery files. The record starts
// with the values for BeginFacilityGroup. UpdateDatabase restarts the search.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073563f
// FUNCTION: FE 0x2073563f
int NextFacilityGroup(void** record, unsigned long* size)
{
    FS6API* api = ImportTable.api.link;
    int found = 0;

    EnterCriticalSection(&g_databaseLock);
    for (;;) {
        if (!g_searchState) {
            if (!NextSceneryFile()) {
                g_searchState = 99;
                break;
            }
            g_sectionOffset = g_facilityGroupPosition = g_currentFile->facilitySection;
            if (g_sectionOffset) {
                OpenSceneryFile();
                g_searchState = 2;
                continue;
            }
        } else if ((unsigned char)g_searchState != 2) {
            g_searchState = 99;
            break;
        } else if (ReadSceneryRecord(&g_facilityGroupPosition, sizeof(FacilityGroupHeader))) {
            const FacilityGroupHeader header = (const FacilityGroupHeader&)g_record;
            FacilityGroup& group = (FacilityGroup&)g_record;
            const int length = header.size - sizeof(header);

            g_facilityGroupPosition += sizeof(header);
            api->file_position_set_abort(g_databaseFile, g_facilityGroupPosition, POSITION_BEGINNING);
            api->file_read_abort(g_databaseFile, group.data, length, &g_bytesRead);
            group.facilities = g_sectionOffset + header.facilities;
            group.area = g_areaIndex;
            group.file = g_fileIndex;
            g_facilityGroupPosition += length;
            *record = &group;
            *size = g_bytesRead;
            found = 1;
            break;
        }
        CloseDatabaseFile();
        g_searchState = 0;
    }
    LeaveCriticalSection(&g_databaseLock);
    return found;
}

// Selects the group whose facilities NextFacility returns.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207357ca
// FUNCTION: FE 0x207357ca
void BeginFacilityGroup(int position, unsigned area, unsigned file)
{
    EnterCriticalSection(&g_databaseLock);
    g_recordPosition = position;
    BeginSearch();
    g_areaIndex = area;
    g_fileIndex = file;
    LeaveCriticalSection(&g_databaseLock);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073583c
// FUNCTION: FE 0x2073583c
int NextFacility(void** record, unsigned long* size)
{
    FS6API* api = ImportTable.api.link;
    int found = 0;

    EnterCriticalSection(&g_databaseLock);
    if (!g_searchState) {
        OpenSceneryFile();
        g_searchState = 1;
    }
    if ((unsigned char)g_searchState != 1) {
        g_searchState = 99;
    } else if (!ReadSceneryRecord(&g_recordPosition, 0x1b)) {
        CloseDatabaseFile();
        g_searchState = 99;
    } else {
        // Type and size of the record, the caller gets the rest.
        const int header = 3;
        const int length = *(const unsigned short*)g_record.data - header;

        g_recordPosition += header;
        api->file_position_set_abort(g_databaseFile, g_recordPosition, POSITION_BEGINNING);
        api->file_read_abort(g_databaseFile, &g_record, length, &g_bytesRead);
        g_recordPosition += length;
        *record = &g_record;
        *size = g_bytesRead;
        found = 1;
    }
    LeaveCriticalSection(&g_databaseLock);
    return found;
}
