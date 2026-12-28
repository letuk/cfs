#include "installation_media.h"
#include "application_state.h"
#include <ctype.h>
#include <string.h>

// Original: COMBATFS.EXE 0x00401b20
// FUNCTION: COMBATFS 0x00401b20
BOOL IsInstallationMedia(char driveLetter)
{
    BOOL found = FALSE;
    DWORD maximumComponentLength;
    DWORD fileSystemFlags;
    char path[MAX_PATH];
    char volumeName[MAX_PATH];
    if (!isalpha(driveLetter))
        return FALSE;
    wsprintfA(path, "%c:\\", driveLetter);
    if (GetDriveTypeA(path) == DRIVE_CDROM) {
        UINT errorMode = SetErrorMode(SEM_FAILCRITICALERRORS);
        BOOL volumeRead = GetVolumeInformationA(path, volumeName, MAX_PATH,
            NULL, &maximumComponentLength, &fileSystemFlags, NULL, 0);
        SetErrorMode(errorMode);
        if (volumeRead) {
            LoadStringA(g_instance, 1501, path, MAX_PATH);
            if (strcmp(path, volumeName) == 0) {
                wsprintfA(path, "%c:\\opening.avi", driveLetter);
                HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
                if (file != INVALID_HANDLE_VALUE) {
                    DWORD size = GetFileSize(file, NULL);
                    if (size != INVALID_FILE_SIZE && size > 6000000)
                        found = TRUE;
                    CloseHandle(file);
                }
            }
        }
    }
    return found;
}

// Original: COMBATFS.EXE 0x00409c20
// FUNCTION: COMBATFS 0x00409c20
char* GetInstalledToDirectory()
{
    return g_installedToDirectory;
}

// Original: COMBATFS.EXE 0x00409c30
// FUNCTION: COMBATFS 0x00409c30
char* GetInstalledFromDirectory()
{
    return g_installedFromDirectory;
}
