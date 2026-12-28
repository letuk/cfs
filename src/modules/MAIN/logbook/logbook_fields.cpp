#include "logbook/logbook.h"

extern unsigned char g_logbookLoaded;
extern AFILE* g_logbookHandle;
extern void* g_logbookBuffer;
extern char g_logbookDirectory[MAX_PATH];
extern char g_logbookFilename[MAX_PATH];
extern char g_logbookPath[MAX_PATH];
extern unsigned long g_logbookBytes;
extern unsigned g_logbookModule;

// Original: MAIN.DLL 0x2093fda5
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093fda5
void WriteLogbookFile(char* path, unsigned size, FILEMODE mode, char* buffer)
{
    g_logbookModule = 3;
    ImportTable.api.link->resource_string_get(0x9002, g_logbookDirectory, MAX_PATH - 1);
    ImportTable.api.link->file_path_make(g_logbookPath, NULL, g_logbookDirectory, g_logbookFilename);
    if (mode == OPEN_WRITE)
        ImportTable.api.link->file_create(&g_logbookHandle, path, TYPE_LOG);
    else
        ImportTable.api.link->file_open(&g_logbookHandle, path, TYPE_LOG, mode);
    ImportTable.api.link->file_write(g_logbookHandle, buffer, size, &g_logbookBytes);
    ImportTable.api.link->file_close(g_logbookHandle);
}

// Original: MAIN.DLL 0x2093fef3
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093fef3
void ReleaseLogbookFile(void)
{
    if (g_logbookLoaded) {
        ImportTable.api.link->memory_free(&g_logbookBuffer);
        g_logbookLoaded = 0;
    }
}

// Original: MAIN.DLL 0x2093ff34
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093ff34
void SumLogbookHours(LogbookHours* totals, LogbookLine* lines, unsigned count)
{
    unsigned i;

    g_logbookModule = 3;
    totals->day = 0;
    totals->night = 0;
    totals->instrument = 0;
    totals->total = 0;
    for (i = 0; i < count; ++i) {
        LogbookHours hours;
        ReadLogbookHours(&hours, &lines[i]);
        totals->day += hours.day;
        totals->night += hours.night;
        totals->instrument += hours.instrument;
        totals->total += hours.total;
    }
}

// Original: MAIN.DLL 0x2093ff94
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093ff94
void FormatLogbookHours(unsigned hours, char* text)
{
    char digits[5];
    int i;
    int first;
    int j;

    g_logbookModule = 3;
    for (i = 4; i >= 0; --i) {
        digits[i] = '0' + hours % 10;
        hours /= 10;
    }
    first = 0;
    while (first < 4 && digits[first] == '0')
        text[first++] = ' ';
    if (first == 4)
        text[3] = '0';
    for (j = first; j < 4; ++j)
        text[j] = digits[j];
    text[4] = '.';
    text[5] = digits[4];
}

// Original: MAIN.DLL 0x2093fff2
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093fff2
void ReadLogbookHours(LogbookHours* hours, LogbookLine* line)
{
    g_logbookModule = 3;
    hours->day = ParseLogbookHours(line->day);
    hours->night = ParseLogbookHours(line->night);
    hours->instrument = ParseLogbookHours(line->instrument);
    hours->total = ParseLogbookHours(line->total);
}

// Original: MAIN.DLL 0x2094004c
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094004c
unsigned ParseLogbookHours(char* text)
{
    int point = 0;
    unsigned whole;
    int pos;
    unsigned fraction;
    while (point < 6 && text[point] != '.')
        ++point;

    // Convert whole hours and a trailing decimal point in place.
    if (point == 6) {
        int i;

        for (i = 0; i < 4; ++i)
            text[i] = text[i + 2];
        text[4] = '.';
        text[5] = '0';
    } else if (point == 5) {
        int i;

        for (i = 0; i < 5; ++i)
            text[i] = text[i + 1];
        text[5] = '0';
    }

    whole = 0;
    pos = 0;
    while (pos < 6 && text[pos] != '.') {
        unsigned char digit = text[pos++];
        if (digit != ' ') {
            digit -= '0';
            whole = whole * 10 + (digit <= 9 ? digit : 0);
        }
    }
    fraction = 0;
    for (++pos; pos < 6 && text[pos] != ' '; ++pos) {
        unsigned char digit = text[pos] - '0';
        fraction = fraction * 10 + (digit <= 9 ? digit : 0);
    }
    return whole * 10 + (fraction <= 9 ? fraction : 0);
}

// Original: MAIN.DLL 0x20940101
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20940101
int ValidateLogbookDate(char* date)
{
    short month;
    short day;
    short year;

    if (date[0] < '0' || date[0] > '1' || date[1] < '0' || date[1] > '9' ||
        date[2] != '-')
        return -1;
    month = (date[0] - '0') * 10 + date[1] - '0';
    if (date[3] < '0' || date[3] > '3' || date[4] < '0' || date[4] > '9' ||
        date[5] != '-')
        return -1;
    day = (date[3] - '0') * 10 + date[4] - '0';
    if (date[6] < '0' || date[6] > '9' || date[7] < '0' || date[7] > '9')
        return -1;
    year = (date[6] - '0') * 10 + date[7] - '0';
    return CheckLogbookDate(month, day, year);
}

// Original: MAIN.DLL 0x2094020f
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094020f
int CheckLogbookDate(short month, short day, short year)
{
    if (day == 0 || day > 31 || month == 0 || month > 12)
        return -1;
    if (month == 2) {
        if (day > ((year & 3) ? 28 : 29))
            return -1;
    } else if (month == 4 || month == 6 || month == 9 || month == 11) {
        if (day > 30)
            return -1;
    }
    return 0;
}

// Original: MAIN.DLL 0x20940291
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20940291
int ValidateLogbookHours(char* text, unsigned* hours)
{
    int point = -1;
    int length = 0;
    int first;
    int value;
    while (length < 6 && text[length]) {
        char ch = text[length];
        if (ch == '.' && point < 0)
            point = length;
        else if (ch != ' ' && (ch < '0' || ch > '9')) {
            *hours = 0;
            return -1;
        }
        ++length;
    }
    if (text[length]) {
        *hours = 0;
        return -1;
    }

    if (point >= 0 && point <= 3)
        text[point + 2] = 0;
    length = 0;
    while (text[length])
        ++length;
    if (length > 6) {
        *hours = 0;
        return -1;
    }
    if (length == 0) {
        text[0] = ' ';
        text[1] = 0;
        length = 1;
    }
    if (length < 6) {
        int i;
        int j;

        for (i = length; i >= 0; --i)
            text[i + 6 - length] = text[i];
        for (j = 5 - length; j >= 0; --j)
            text[j] = ' ';
        text[0] = ' ';
    }

    first = 0;
    while (first < 6) {
        if (text[first] == '0' && text[first + 1] != '.')
            text[first] = ' ';
        if (text[first] != ' ')
            break;
        ++first;
    }
    if (first == 6) {
        text[3] = '0';
        text[4] = '.';
        text[5] = '0';
        text[6] = 0;
        first = 0;
    }
    if (text[first] == '.')
        text[first - 1] = '0';

    value = ParseLogbookHours(text);
    *hours = value;
    return value > 999 || value < 0 ? -1 : 0;
}
