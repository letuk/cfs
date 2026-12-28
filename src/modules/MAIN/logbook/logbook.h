#ifndef MAIN_LOGBOOK_H
#define MAIN_LOGBOOK_H

#include "module/functions.h"
#include "module/dialogs.h"

#ifdef __cplusplus
extern "C" {
#endif

// The FS6 file search result is an opaque API type. Its public layout is
// shared with COMBATFS (FrontUI.pdb type 0x11ce).
typedef struct FINDDATA {
    char filename[MAX_PATH];
    FILETYPE filetype;
    unsigned long filesize;
    int file_writable;
} FINDDATA;

typedef struct LogbookFile {
    char title[31];
    char filename[257];
    int removable;
} LogbookFile;

typedef struct LogbookEntry {
    char date[9];
    char aircraft[17];
    char remarks[25];
    char day[7];
    char night[7];
    char instrument[7];
    char total[7];
} LogbookEntry;

typedef struct LogbookLine {
    char date[8];
    char separator08[3];
    char aircraft[16];
    char separator1b;
    char remarks[24];
    char separator34;
    char day[6];
    char separator3b;
    char night[6];
    char separator42;
    char instrument[6];
    char separator49;
    char total[6];
    char newline[2];
} LogbookLine;

typedef struct LogbookHours {
    unsigned day;
    unsigned night;
    unsigned instrument;
    unsigned total;
} LogbookHours;

// Record arrays of the FS6API table services. The layout is the one of
// COMBATFS.EXE's RecordArray.
typedef struct LogbookFileTable {
    int count;
    int capacity;
    int growth;
    unsigned recordSize;
    int iterationDepth;
    BOOL hasPendingRemovals;
    LogbookFile* records;
} LogbookFileTable;

typedef struct LogbookEntryTable {
    int count;
    int capacity;
    int growth;
    unsigned recordSize;
    int iterationDepth;
    BOOL hasPendingRemovals;
    LogbookEntry* records;
} LogbookEntryTable;

// Edit control with a validation callback in front of the status word.
typedef struct LogbookField {
    int (*validate)(void* fields);
    int status;
    char* text;
    unsigned length;
    int unknown10;
} LogbookField;

typedef struct LogbookAircraft {
    char name[MAX_PATH];
    char unknown104[0xa2c - MAX_PATH];
} LogbookAircraft;

typedef struct LogbookFileFields {
    int accepted;
    LogbookField filename;
    int unknown18;
    int overwrite;
} LogbookFileFields;

typedef struct LogbookEntryFields {
    int accepted;
    LogbookField date;
    LogbookField aircraft;
    LogbookField remarks;
    int unknown40;
    DialogEdit day;
    DialogEdit night;
    DialogEdit instrument;
    DialogEdit total;
} LogbookEntryFields;

struct LogbookDialog {
    int result;
    int (*initialize)(void* dialog);
    int titleStatus;
    char* title;
    unsigned titleLength;
    int unknown14;
    int unknown18;
    unsigned fileCount;
    unsigned fileIndex;
    LogbookFile* files;
    LogbookFileFields file;
    unsigned entryCount;
    unsigned entryIndex;
    LogbookEntry* entries;
    LogbookEntryFields entry;
    int action;
    LogbookAircraft* models;
    unsigned modelCount;
    unsigned modelIndex;
    int fromFlight;
    DialogEdit dayTotal;
    DialogEdit nightTotal;
    DialogEdit instrumentTotal;
    DialogEdit grandTotal;
    int totalStatus;
    int (*dispatch)(int message, unsigned index, LogbookDialog* dialog);
};

typedef char CheckLogbookLayouts[sizeof(LogbookFile) == 0x124 &&
    sizeof(LogbookEntry) == 0x4f && sizeof(LogbookLine) == 0x52 &&
    offsetof(LogbookDialog, entry) == 0x54 &&
    offsetof(LogbookDialog, dayTotal) == 0xfc &&
    offsetof(LogbookDialog, dispatch) == 0x150 ? 1 : -1];

extern LogbookFileTable g_logbooks;
extern LogbookEntryTable g_logEntries;
extern LogbookDialog g_logbook;
extern char g_defaultLogbook[256];
extern LogbookHours g_logbookHours;
extern char g_logbookTitle[31];

int FindLogbooks(void);
int ReadLogbookEntries(void);
int CopyLogbookTitle(char* source, char* title, unsigned limit);
int SaveLogbook(LogbookDialog* dialog, char* filename, FILEMODE mode);
void SortLogbookEntries(LogbookEntry* entries, unsigned count);
int CompareLogbookDates(LogbookEntry* first, LogbookEntry* second);
void FormatLogbook(char* buffer, LogbookDialog* dialog, unsigned titleLength);
int ParseLogbookLine(LogbookEntry* entry, char* text);
int LoadLogbookAircraft(LogbookDialog* dialog);
int ValidateLogbookName(void* data);
int ValidateLogbookEntry(void* data);
int ResetLogbookFileDialog(LogbookDialog* dialog);
int ShowLogbookFileDialog(LogbookDialog* dialog);
void FormatLogbookDate(char* date);
int ShowLogbookEntryDialog(LogbookDialog* dialog);
int ResetLogbookEntryDialog(LogbookDialog* dialog);
int UpdateLogbookTitle(LogbookDialog* dialog);
int CheckLogbookDiskSpace(int action);
void ReadLogbookFile(char* filename, LogbookLine** lines, unsigned* count);
void WriteLogbookFile(char* path, unsigned size, FILEMODE mode, char* buffer);
void ReleaseLogbookFile(void);
void SumLogbookHours(LogbookHours* totals, LogbookLine* lines, unsigned count);
void FormatLogbookHours(unsigned hours, char* text);
void ReadLogbookHours(LogbookHours* hours, LogbookLine* line);
unsigned ParseLogbookHours(char* text);
int ValidateLogbookDate(char* date);
int CheckLogbookDate(short month, short day, short year);
int ValidateLogbookHours(char* text, unsigned* hours);

#ifdef __cplusplus
}
#endif

#endif
