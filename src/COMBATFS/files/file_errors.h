#ifndef COMBATFS_FILE_ERRORS_H
#define COMBATFS_FILE_ERRORS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for verified resource IDs in the aborting file services.
typedef enum FileErrorMessage
{
    FileErrorClose = 0xf520,
    FileErrorOpen = 0xf521,
    FileErrorSeek = 0xf522,
    FileErrorRead = 0xf523
} FileErrorMessage;

void ReportFatalFileError(UINT message, const char* filename);

#ifdef __cplusplus
}
#endif

#endif
