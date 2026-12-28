#include "logbook/logbook.h"
#include <ctype.h>
#include <stdio.h>

// GLOBAL: MAIN 0x2094ece8
char g_minLogbookHours[] = "0.0";
// GLOBAL: MAIN 0x2094ecec
char g_maxLogbookHours[] = "99.9";

// GLOBAL: MAIN 0x2094ecf8
LogbookFileTable g_logbooks = { 0, 0, 32, sizeof(LogbookFile) };
// GLOBAL: MAIN 0x2094ed18
LogbookEntryTable g_logEntries = { 0, 0, 32, sizeof(LogbookEntry) };

// GLOBAL: MAIN 0x20952248
char g_logDate[9];
// GLOBAL: MAIN 0x20952258
char g_logAircraft[17];
// GLOBAL: MAIN 0x20952270
char g_logRemarks[25];
// GLOBAL: MAIN 0x20952290
char g_logDay[7];
// GLOBAL: MAIN 0x20952298
char g_logNight[7];
// GLOBAL: MAIN 0x209522a0
char g_logInstrument[7];
// GLOBAL: MAIN 0x209522a8
char g_logTotal[7];
// GLOBAL: MAIN 0x209522b0
char g_newLogbookTitle[31];
// GLOBAL: MAIN 0x209522d0
char g_newLogbookName[257];
// GLOBAL: MAIN 0x209523d0
char g_logDayTotal[7];
// GLOBAL: MAIN 0x209523d8
char g_logNightTotal[7];
// GLOBAL: MAIN 0x209523e0
char g_logInstrumentTotal[7];
// GLOBAL: MAIN 0x209523e8
char g_logGrandTotal[7];
// GLOBAL: MAIN 0x209523f0
char g_defaultLogbook[256];

// GLOBAL: MAIN 0x2094ed38
LogbookDialog g_logbook = {
    0, AcceptDialog, 0, g_newLogbookTitle, sizeof(g_newLogbookTitle),
    0, 0, 0, 0, NULL,
    { 0, { ValidateLogbookName, 0, g_newLogbookName, sizeof(g_newLogbookName) }, 0, 0 },
    0, 0, NULL,
    { 0,
    { ValidateLogbookEntry, 0, g_logDate, sizeof(g_logDate) },
    { NULL, 0, g_logAircraft, sizeof(g_logAircraft) },
    { NULL, 0, g_logRemarks, sizeof(g_logRemarks) },
    0,
    { 0, g_logDay, sizeof(g_logDay), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logNight, sizeof(g_logNight), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logInstrument, sizeof(g_logInstrument), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logTotal, sizeof(g_logTotal) } },
    0, NULL, 0, 0, 0,
    { 0, g_logDayTotal, sizeof(g_logDayTotal), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logNightTotal, sizeof(g_logNightTotal), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logInstrumentTotal, sizeof(g_logInstrumentTotal), g_minLogbookHours, g_maxLogbookHours },
    { 0, g_logGrandTotal, sizeof(g_logGrandTotal) },
    0, HandleLogbookDialog
};

// GLOBAL: MAIN 0x2094ee8c
char g_logPathSeparator[] = "\\";
// GLOBAL: MAIN 0x2094ee90
char g_logDateFormat[] = "%d-%d-%d";
// GLOBAL: MAIN 0x20952218
char g_logbookTitle[31];
// GLOBAL: MAIN 0x209565f0
LogbookHours g_logbookHours;

// Original: MAIN.DLL 0x2093daf0
// FUNCTION: MAIN 0x2093daf0
int LoadLogbookList(void)
{
    char directory[256];
    char appDirectory[260];
    char path[520];
    unsigned i;
    int result;
    int maxLength;
    g_logbook.result = 0;
    g_logbook.totalStatus = 0;
    if (ImportTable.api.link->file_app_dir(appDirectory))
        return -1;

    ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
    maxLength = -4 - ImportTable.api.link->string_length(appDirectory);
    maxLength -= ImportTable.api.link->string_length(directory);
    maxLength -= ImportTable.api.link->string_length(g_logPathSeparator);
    g_logbook.file.filename.length += maxLength;

    ImportTable.api.link->resource_string_get(0xf4b0, g_defaultLogbook, sizeof(g_defaultLogbook));
    result = ImportTable.api.link->file_path_make(path, NULL, directory, g_defaultLogbook);
    if (result == 0) {
        result = ImportTable.api.link->file_exist(path, TYPE_LOG);
        if (result == 0) {
            result = ImportTable.api.link->file_attributes_set(0, path, TYPE_LOG);
            if (result != 0)
                return result;
        }
    }

    result = FindLogbooks();
    if (result != 0)
        return result;
    result = ReadLogbookEntries();
    if (result != 0)
        return result;
    for (i = 0; i < g_logbook.fileCount; ++i) {
        if (!ImportTable.api.link->string_compare_ignore_case(
                ImportTable.global.state->logbook_filename, g_logbook.files[i].filename))
            break;
    }
    g_logbook.fileIndex = i == g_logbook.fileCount ? 0 : i;
    return 0;
}

// Original: MAIN.DLL 0x2093dc80
// FUNCTION: MAIN 0x2093dc80
int FindLogbooks(void)
{
    void* buffer;
    AFILE* file;
    void* search;
    FINDDATA found;
    char directory[256];
    int result;

    g_logbook.fileCount = 0;
    g_logbook.fileIndex = 0;
    ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
    if (!ImportTable.api.link->file_find_open(&search, directory, NULL, TYPE_LOG)) {
        while (!ImportTable.api.link->file_find_next(search, &found)) {
            LogbookFile* book;

            ++g_logbook.fileCount;
            book = (LogbookFile*)ImportTable.api.link->table_create_entry(&g_logbooks);
            result = ImportTable.api.link->file_path_make(book->filename, NULL, directory, found.filename);
            if (result != 0)
                return result;
            if (ImportTable.api.link->file_open(&file, book->filename, TYPE_LOG, OPEN_READ))
                return -1;
            if (ImportTable.api.link->memory_alloc(1, found.filesize, &buffer, 0)) {
                ImportTable.api.link->file_close(file);
                return -1;
            }
            if (ImportTable.api.link->file_read(file, buffer, found.filesize, NULL)) {
                ImportTable.api.link->file_close(file);
                ImportTable.api.link->memory_free(&buffer);
                return -1;
            }
            ImportTable.api.link->file_close(file);
            ImportTable.api.link->string_copy(book->filename, found.filename);
            if (!ImportTable.api.link->string_compare_ignore_case(book->filename, g_defaultLogbook))
                book->removable = 0;
            else
                book->removable = 1;
            if (!CopyLogbookTitle((char*)buffer, g_logbookTitle, 30)) {
                ImportTable.api.link->memory_free(&buffer);
                return -1;
            }
            ImportTable.api.link->string_copy(book->title, g_logbookTitle);
            ImportTable.api.link->memory_free(&buffer);
        }
        if (g_logbook.fileCount > 0)
            ImportTable.api.link->file_find_close(&search);
    }
    g_logbook.files = g_logbooks.records;
    return 0;
}

// Original: MAIN.DLL 0x2093def0
// FUNCTION: MAIN 0x2093def0
int HandleLogbookDialog(int message, unsigned index, LogbookDialog* dialog)
{
    int result = 0;
    switch (message) {
    case 0:
        break;
    case 1:
        if (!CheckLogbookDiskSpace(1))
            return result;
        result = ShowLogbookFileDialog(dialog);
        if (result != 0)
            break;
        if (dialog->file.accepted == 1) {
            LogbookFile* book;

            dialog->fileIndex = dialog->fileCount;
            book = (LogbookFile*)ImportTable.api.link->table_create_entry(&g_logbooks);
            dialog->files = g_logbooks.records;
            ImportTable.api.link->string_copy(book->filename, dialog->file.filename.text);
            ImportTable.api.link->memory_set(book->title, 0, 30);
            if (dialog->fileCount == 0) {
                dialog->files = g_logbooks.records;
                ReadLogbookEntries();
            }
            dialog->entryCount = 0;
            dialog->entryIndex = 0;
            ++dialog->fileCount;
            ImportTable.api.link->table_delete_all(&g_logEntries);
            result = SaveLogbook(dialog, dialog->file.filename.text, OPEN_WRITE);
            dialog->files[dialog->fileIndex].removable = 1;
        }
        if (result != 0)
            break;
        dialog->dispatch(3, dialog->fileIndex, &g_logbook);
        break;
    case 2:
        if (index >= dialog->fileCount) {
            result = -1;
            break;
        }
        if (ImportTable.utilities.link->message(0xc0, 1, (const char*)0xf470, (const char*)0xf4b1, 0, 0, 0, 0) == 0x40
            && dialog->files[index].removable == 1) {
            DeleteLogbookFile(dialog->files[index].filename);
            ImportTable.api.link->table_delete_entry(&g_logbooks, &dialog->files[index]);
            ImportTable.api.link->table_delete_all(&g_logEntries);
            if (dialog->fileIndex >= --dialog->fileCount) {
                if (dialog->fileCount == 0)
                    dialog->fileIndex = 0;
                else
                    dialog->fileIndex = dialog->fileCount - 1;
            }
            ReadLogbookEntries();
        }
        break;
    case 3:
        if (index >= dialog->fileCount)
            return -1;
        dialog->fileIndex = index;
        ImportTable.api.link->table_delete_all(&g_logEntries);
        dialog->entryIndex = 0;
        ReadLogbookEntries();
        break;
    case 4:
        if (!CheckLogbookDiskSpace(4))
            return result;
        if (index >= dialog->fileCount) {
            result = -1;
            break;
        }
        dialog->action = 4;
        result = ShowLogbookEntryDialog(dialog);
        if (result == 0 && dialog->entry.accepted == 1) {
            LogbookEntry* entry;

            dialog->entryIndex = dialog->entryCount++;
            entry = (LogbookEntry*)ImportTable.api.link->table_create_entry(&g_logEntries);
            ImportTable.api.link->string_copy(entry->date, dialog->entry.date.text);
            ImportTable.api.link->string_copy(entry->aircraft, dialog->entry.aircraft.text);
            entry->aircraft[16] = 0;
            ImportTable.api.link->string_copy(entry->remarks, dialog->entry.remarks.text);
            ImportTable.api.link->string_copy(entry->day, dialog->entry.day.text);
            ImportTable.api.link->string_copy(entry->night, dialog->entry.night.text);
            ImportTable.api.link->string_copy(entry->instrument, dialog->entry.instrument.text);
            ImportTable.api.link->string_copy(entry->total, dialog->entry.total.text);
            dialog->entries = g_logEntries.records;
            result = SaveLogbook(dialog, dialog->files[index].filename, OPEN_READ_WRITE);
        }
        break;
    case 5:
        if (index >= dialog->entryCount) {
            result = -1;
            break;
        }
        dialog->action = 5;
        result = ShowLogbookEntryDialog(dialog);
        if (result == 0 && dialog->entry.accepted == 1) {
            ImportTable.api.link->string_copy(dialog->entries[index].date, dialog->entry.date.text);
            ImportTable.api.link->string_copy(dialog->entries[index].aircraft, dialog->entry.aircraft.text);
            ImportTable.api.link->string_copy(dialog->entries[index].remarks, dialog->entry.remarks.text);
            ImportTable.api.link->string_copy(dialog->entries[index].day, dialog->entry.day.text);
            ImportTable.api.link->string_copy(dialog->entries[index].night, dialog->entry.night.text);
            ImportTable.api.link->string_copy(dialog->entries[index].instrument, dialog->entry.instrument.text);
            ImportTable.api.link->string_copy(dialog->entries[index].total, dialog->entry.total.text);
            result = SaveLogbook(dialog, dialog->files[dialog->fileIndex].filename, OPEN_READ_WRITE);
        }
        break;
    case 6:
        if (index >= dialog->entryCount)
            return -1;
        if (ImportTable.utilities.link->message(0xc0, 1, (const char*)0xf470, (const char*)0xf4b2, 0, 0, 0, 0) == 0x40) {
            ImportTable.api.link->table_delete_entry(&g_logEntries, &dialog->entries[index]);
            if (dialog->entryIndex >= --dialog->entryCount)
                dialog->entryIndex = dialog->entryCount;
        }
        if (SaveLogbook(dialog, dialog->files[dialog->fileIndex].filename, OPEN_WRITE) == 0)
            return -1;
        break;
    case 7:
        if (index >= dialog->entryCount)
            return -1;
        dialog->entryIndex = index;
        break;
    case 8:
        if (index > dialog->fileCount)
            return -1;
        dialog->fileIndex = index;
        result = UpdateLogbookTitle(dialog);
        if (result != 0)
            return -1;
        if (!SaveLogbook(dialog, dialog->files[dialog->fileIndex].filename, OPEN_WRITE))
            return -1;
        break;
    default:
        result = -1;
    }
    return result;
}

// Original: MAIN.DLL 0x2093e460
// FUNCTION: MAIN 0x2093e460
int ReadLogbookEntries(void)
{
    LogbookLine* lines;
    unsigned count;
    if (g_logbook.fileCount > 0) {
        LogbookLine* first;
        unsigned i;

        ReadLogbookFile(g_logbook.files[g_logbook.fileIndex].filename, &lines, &count);
        first = lines;
        g_logbook.entryIndex = 0;
        g_logbook.entryCount = count;
        for (i = 0; i < count; ++i) {
            LogbookEntry* entry = (LogbookEntry*)ImportTable.api.link->table_create_entry(&g_logEntries);
            if (!ParseLogbookLine(entry, (char*)lines))
                return -1;
            ++lines;
        }
        g_logbook.entries = g_logEntries.records;
        SumLogbookHours(&g_logbookHours, first, count);
        FormatLogbookHours(g_logbookHours.day, g_logbook.dayTotal.text);
        FormatLogbookHours(g_logbookHours.night, g_logbook.nightTotal.text);
        FormatLogbookHours(g_logbookHours.instrument, g_logbook.instrumentTotal.text);
        FormatLogbookHours(g_logbookHours.total, g_logbook.grandTotal.text);
        ReleaseLogbookFile();
    }
    return 0;
}

// Original: MAIN.DLL 0x2093e560
// FUNCTION: MAIN 0x2093e560
int CopyLogbookTitle(char* source, char* title, unsigned limit)
{
    unsigned i = 0;
    while (i < limit) {
        title[i] = source[i];
        ++i;
        if (source[i] == '\r')
            break;
    }
    title[i] = 0;
    return i <= limit;
}

// Original: MAIN.DLL 0x2093e5a0
// FUNCTION: MAIN 0x2093e5a0
int SaveLogbook(LogbookDialog* dialog, char* filename, FILEMODE mode)
{
    void* buffer;
    char directory[256];
    char path[520];
    unsigned titleLength;
    unsigned size;
    ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
    if (ImportTable.api.link->file_path_make(path, NULL, directory, filename))
        return -1;

    ImportTable.api.link->memory_set(g_logbookTitle, 0, 30);
    if (!ImportTable.api.link->string_compare(dialog->files[dialog->fileIndex].title, "")) {
        unsigned i;

        for (i = 0; i < 30; ++i) {
            g_logbookTitle[i] = dialog->files[dialog->fileIndex].filename[i];
            if (!g_logbookTitle[i])
                break;
        }
        if (g_logbookTitle[30] && (_pctype[(unsigned char)g_logbookTitle[29]] & _LEADBYTE))
            g_logbookTitle[29] = 0;
        ImportTable.api.link->string_copy(dialog->files[dialog->fileIndex].title, g_logbookTitle);
    }

    titleLength = ImportTable.api.link->string_length(dialog->files[dialog->fileIndex].title);
    size = titleLength + dialog->entryCount * sizeof(LogbookLine) + 173;
    if (ImportTable.api.link->memory_alloc(1, size, &buffer, 0))
        return -1;
    SortLogbookEntries(dialog->entries, dialog->entryCount);
    FormatLogbook((char*)buffer, dialog, titleLength);
    WriteLogbookFile(path, size, mode, (char*)buffer);
    ImportTable.api.link->memory_free(&buffer);
    return 0;
}

// Original: MAIN.DLL 0x2093e750
// FUNCTION: MAIN 0x2093e750
void SortLogbookEntries(LogbookEntry* entries, unsigned count)
{
    LogbookEntry temp;
    int sorted;
    unsigned last = count - 1;
    if (count == 0)
        return;
    do {
        unsigned i;

        sorted = 1;
        for (i = 0; i < last; ++i) {
            if (CompareLogbookDates(&entries[i], &entries[i + 1]) > 0) {
                ImportTable.api.link->memory_copy(&temp, &entries[i], sizeof(temp));
                ImportTable.api.link->memory_copy(&entries[i], &entries[i + 1], sizeof(temp));
                ImportTable.api.link->memory_copy(&entries[i + 1], &temp, sizeof(temp));
                sorted = 0;
            }
        }
        --last;
    } while (!sorted);
}

// Original: MAIN.DLL 0x2093e7e0
// FUNCTION: MAIN 0x2093e7e0
int CompareLogbookDates(LogbookEntry* first, LogbookEntry* second)
{
    int month1, month2, day1, day2, year1, year2;
    int difference;
    sscanf(first->date, g_logDateFormat, &month1, &day1, &year1);
    sscanf(second->date, g_logDateFormat, &month2, &day2, &year2);
    year1 += 1900;
    year2 += 1900;
    if (year1 == 1900 || year1 == 1901 || year1 == 1902)
        year1 += 1000;
    if (year2 == 1900 || year2 == 1901 || year2 == 1902)
        year2 += 1000;
    difference = year1 - year2;
    if (difference == 0) {
        difference = month1 - month2;
        if (difference == 0)
            difference = day1 - day2;
    }
    return difference;
}

// Original: MAIN.DLL 0x2093e8a0
// FUNCTION: MAIN 0x2093e8a0
int DeleteLogbookFile(char* filename)
{
    char directory[256];
    char path[520];
    int result;
    ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
    result = ImportTable.api.link->file_path_make(path, NULL, directory, filename);
    if (!result)
        result = ImportTable.api.link->file_delete(path, TYPE_LOG) ? -1 : 0;
    return result;
}

// GLOBAL: MAIN 0x2094a108
const char g_logbookHeader[] = "  DATE     AIRCRAFT MODEL   TO/FROM/REMARKS             DAY  NIGHT  INST.  TOTAL";
// GLOBAL: MAIN 0x2094a160
const char g_logbookFooter[] = "TOTALS                                              ";
// GLOBAL: MAIN 0x20952240
char g_logHourText[7];

// Original: MAIN.DLL 0x2093e910
// FUNCTION: MAIN 0x2093e910
void FormatLogbook(char* buffer, LogbookDialog* dialog, unsigned titleLength)
{
    unsigned offset = 0;
    unsigned i;
    LogbookLine* lines;
    for (i = 0; i < titleLength; ++i)
        buffer[offset++] = dialog->files[dialog->fileIndex].title[i];
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';
    for (i = 0; i < 80; ++i)
        buffer[offset++] = g_logbookHeader[i];
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';

    lines = (LogbookLine*)&buffer[offset];
    for (i = 0; i < dialog->entryCount; ++i) {
        unsigned j;
        for (j = 0; j < 8; ++j)
            buffer[offset++] = dialog->entries[i].date[j];
        buffer[offset++] = ' ';
        buffer[offset++] = ' ';
        buffer[offset++] = ' ';
        for (j = 0; j < 16; ++j)
            buffer[offset++] = dialog->entries[i].aircraft[j];
        buffer[offset++] = ' ';
        for (j = 0; j < 24; ++j)
            buffer[offset++] = dialog->entries[i].remarks[j];
        buffer[offset++] = ' ';
        for (j = 0; j < 6; ++j)
            buffer[offset++] = dialog->entries[i].day[j];
        buffer[offset++] = ' ';
        for (j = 0; j < 6; ++j)
            buffer[offset++] = dialog->entries[i].night[j];
        buffer[offset++] = ' ';
        for (j = 0; j < 6; ++j)
            buffer[offset++] = dialog->entries[i].instrument[j];
        buffer[offset++] = ' ';
        for (j = 0; j < 6; ++j)
            buffer[offset++] = dialog->entries[i].total[j];
        buffer[offset++] = '\r';
        buffer[offset++] = '\n';
    }
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';
    for (i = 0; i < 52; ++i)
        buffer[offset++] = g_logbookFooter[i];

    if (dialog->entryCount == 0) {
        g_logbookHours.day = 0;
        g_logbookHours.night = 0;
        g_logbookHours.instrument = 0;
        g_logbookHours.total = 0;
    } else {
        SumLogbookHours(&g_logbookHours, lines, dialog->entryCount);
    }
    buffer[offset++] = ' ';
    FormatLogbookHours(g_logbookHours.day, g_logHourText);
    for (i = 0; i < 6; ++i)
        buffer[offset++] = g_logHourText[i];
    buffer[offset++] = ' ';
    FormatLogbookHours(g_logbookHours.night, g_logHourText);
    for (i = 0; i < 6; ++i)
        buffer[offset++] = g_logHourText[i];
    buffer[offset++] = ' ';
    FormatLogbookHours(g_logbookHours.instrument, g_logHourText);
    for (i = 0; i < 6; ++i)
        buffer[offset++] = g_logHourText[i];
    buffer[offset++] = ' ';
    FormatLogbookHours(g_logbookHours.total, g_logHourText);
    for (i = 0; i < 6; ++i)
        buffer[offset++] = g_logHourText[i];
    buffer[offset++] = '\r';
    buffer[offset++] = '\n';
    buffer[offset] = 0x1a;
}

// Original: MAIN.DLL 0x2093eb90
// FUNCTION: MAIN 0x2093eb90
int ParseLogbookLine(LogbookEntry* entry, char* text)
{
    unsigned i;
    LogbookLine* line = (LogbookLine*)text;
    for (i = 0; i < 8; ++i)
        entry->date[i] = *text++;
    entry->date[i] = 0;
    text = line->aircraft;
    for (i = 0; i < 16; ++i)
        entry->aircraft[i] = *text++;
    entry->aircraft[i] = 0;
    text = line->remarks;
    for (i = 0; i < 24; ++i)
        entry->remarks[i] = *text++;
    entry->remarks[i] = 0;
    ReadLogbookHours(&g_logbookHours, line);
    text = line->day;
    for (i = 0; i < 6; ++i)
        entry->day[i] = *text++;
    entry->day[i] = 0;
    text = line->night;
    for (i = 0; i < 6; ++i)
        entry->night[i] = *text++;
    entry->night[i] = 0;
    text = line->instrument;
    for (i = 0; i < 6; ++i)
        entry->instrument[i] = *text++;
    entry->instrument[i] = 0;
    text = line->total;
    for (i = 0; i < 6; ++i)
        entry->total[i] = *text++;
    entry->total[i] = 0;
    return *text == '\r';
}

// Original: MAIN.DLL 0x2093ec70
// FUNCTION: MAIN 0x2093ec70
void RecordFlightTime(void)
{
    char aircraft[48] = "";
    char suffix[32];
    char directory[256];
    char message[336] = "";
    char title[MAX_PATH];
    char path[520];
    int result;
    unsigned index;
    unsigned model;

    if (!ImportTable.global.state->logflag || !CheckLogbookDiskSpace(4))
        return;
    if (!ImportTable.api.link->string_compare(ImportTable.global.state->logbook_filename, "")) {
        if (!g_defaultLogbook[0])
            ImportTable.api.link->resource_string_get(0xf4b0, g_defaultLogbook, sizeof(g_defaultLogbook));
        ImportTable.api.link->string_copy(ImportTable.global.state->logbook_filename, g_defaultLogbook);
    }
    ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
    result = ImportTable.api.link->file_path_make(path, NULL, directory, ImportTable.global.state->logbook_filename);
    if (result == 0)
        result = ImportTable.api.link->file_exist(path, TYPE_LOG);
    if (result != 0) {
        ImportTable.api.link->resource_string_get(0xf4b3, message, 256);
        ImportTable.api.link->string_concatenate(message, ImportTable.global.state->logbook_filename);
        ImportTable.api.link->resource_string_get(0xf4b4, suffix, sizeof(suffix));
        ImportTable.api.link->string_concatenate(message, suffix);
        ImportTable.utilities.link->message(1, 1, (const char*)0xf490, message,
            (const char*)0xf492, (const char*)0xf493, (const char*)0xf494, NULL);
        return;
    }
    if (!ImportTable.api.link->string_compare_ignore_case(ImportTable.global.state->logbook_filename, g_defaultLogbook)) {
        ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
        if (ImportTable.api.link->file_path_make(path, NULL, directory, g_defaultLogbook))
            return;
        ImportTable.api.link->file_attributes_set(0, path, TYPE_LOG);
    }

    GLOBAL* state = ImportTable.global.state;
    state->logbook_time_total = state->logbook_time_day + state->logbook_time_night;
    if (!ImportTable.global.state->logbook_time_total)
        return;
    if (!g_logbook.files)
        LoadLogbookList();
    for (index = 0; index < g_logbook.fileCount; ++index) {
        if (!ImportTable.api.link->string_compare_ignore_case(g_logbook.files[index].filename,
                ImportTable.global.state->logbook_filename))
            break;
    }
    LoadLogbookAircraft(&g_logbook);
    HandleLogbookDialog(3, index, &g_logbook);
    g_logbook.fromFlight = 1;
    ImportTable.api.link->memory_set(g_logbook.entry.remarks.text, ' ', 24);

    if (ImportTable.global.state->logbook_time_day > 999)
        ImportTable.global.state->logbook_time_day = 999;
    if (ImportTable.global.state->logbook_time_night > 999)
        ImportTable.global.state->logbook_time_night = 999;
    if (ImportTable.global.state->logbook_time_instrument > 999)
        ImportTable.global.state->logbook_time_instrument = 999;
    if (ImportTable.global.state->logbook_time_total > 1999)
        ImportTable.global.state->logbook_time_total = 1999;
    FormatLogbookHours(ImportTable.global.state->logbook_time_day, g_logbook.entry.day.text);
    FormatLogbookHours(ImportTable.global.state->logbook_time_night, g_logbook.entry.night.text);
    FormatLogbookHours(ImportTable.global.state->logbook_time_instrument, g_logbook.entry.instrument.text);
    FormatLogbookHours(ImportTable.global.state->logbook_time_total, g_logbook.entry.total.text);

    ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 1, title, sizeof(title));
    for (model = 0; model < g_logbook.modelCount; ++model) {
        if (!ImportTable.api.link->string_compare_ignore_case(title, g_logbook.models[model].name))
            break;
    }
    g_logbook.modelIndex = model;
    ImportTable.api.link->string_copy(aircraft, g_logbook.models[model].name);
    aircraft[16] = 0;
    ImportTable.api.link->string_copy(g_logbook.entry.aircraft.text, aircraft);
    g_logbook.entry.accepted = 0;
    g_logbook.action = 4;
    HandleLogbookDialog(4, index, &g_logbook);
    if (!ImportTable.api.link->string_compare_ignore_case(ImportTable.global.state->logbook_filename, g_defaultLogbook))
        ImportTable.api.link->file_attributes_set(2, directory, TYPE_LOG);
    ImportTable.api.link->memory_free((void**)&g_logbook.models);
}
