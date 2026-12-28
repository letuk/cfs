#include "logbook/logbook.h"

// Original: MAIN.DLL 0x2093f160
// FUNCTION: MAIN 0x2093f160
int LoadLogbookAircraft(LogbookDialog* dialog)
{
    ImportTable.aircraft.link->listAircraft(&dialog->modelCount, &dialog->models, 0, 1);
    dialog->modelIndex = 0;
    return 0;
}

// Original: MAIN.DLL 0x2093f190
// FUNCTION: MAIN 0x2093f190
int ValidateLogbookName(void* data)
{
    LogbookFileFields* fields = (LogbookFileFields*)data;
    unsigned long length;
    char directory[256];
    char path[520];
    int result = ImportTable.api.link->file_name_valid(fields->filename.text);
    if (result != 0) {
        if (result == 0x1003)
            fields->filename.status = result;
        else
            fields->filename.status = DIALOG_ERROR_FILENAME;
    } else {
        ImportTable.api.link->resource_string_get(0x9002, directory, sizeof(directory));
        result = ImportTable.api.link->file_path_make(path, NULL, directory, fields->filename.text);
        if (result == 0) {
            if (!ImportTable.api.link->file_name_length(path, TYPE_LOG, &length) && length < MAX_PATH) {
                if (!ImportTable.api.link->file_exist(path, TYPE_LOG)) {
                    fields->filename.status = DIALOG_ERROR_FILE_EXISTS;
                    result = -1;
                } else {
                    fields->filename.status = 0;
                    result = 0;
                }
            } else {
                fields->filename.status = DIALOG_ERROR_FILENAME;
                result = -1;
            }
        } else {
            fields->filename.status = DIALOG_ERROR_PATH;
        }
    }
    if (fields->filename.status == DIALOG_ERROR_FILE_EXISTS &&
        ImportTable.utilities.link->message(0xc0, 1, (const char*)0xf4b5, (const char*)0xf4b6,
            (const char*)0xf4b7, NULL, NULL, (const char*)1) == 0x40)
        fields->overwrite = 1;
    return result;
}

// Original: MAIN.DLL 0x2093f2d0
// FUNCTION: MAIN 0x2093f2d0
int ValidateLogbookEntry(void* data)
{
    LogbookEntryFields* fields = (LogbookEntryFields*)data;
    unsigned night, instrument;
    int result;
    unsigned day;
    unsigned total;
    if (!fields->date.text[0]) {
        fields->date.status = DIALOG_ERROR_EMPTY;
        return -1;
    }
    result = ValidateLogbookDate(fields->date.text);
    if (result != 0) {
        fields->date.status = DIALOG_ERROR_LOGBOOK_DATE;
        return result;
    }
    fields->date.status = 0;
    if (!fields->day.text[0]) {
        fields->day.status = DIALOG_ERROR_NOT_A_NUMBER;
        return 0;
    }

    result = ValidateLogbookHours(fields->day.text, &day);
    if (result != 0) {
        if (day > 999)
            fields->day.status = DIALOG_ERROR_MAXIMUM;
        else
            fields->day.status = DIALOG_ERROR_CHARACTER;
        return result;
    }
    fields->day.status = 0;
    if (!fields->night.text[0]) {
        fields->night.status = DIALOG_ERROR_NOT_A_NUMBER;
        return 0;
    }
    result = ValidateLogbookHours(fields->night.text, &night);
    if (result != 0) {
        if (night > 999)
            fields->night.status = DIALOG_ERROR_MAXIMUM;
        else
            fields->night.status = DIALOG_ERROR_CHARACTER;
        return result;
    }
    fields->night.status = 0;
    if (!fields->instrument.text[0]) {
        fields->instrument.status = DIALOG_ERROR_NOT_A_NUMBER;
        return 0;
    }
    result = ValidateLogbookHours(fields->instrument.text, &instrument);
    if (result != 0) {
        if (instrument > 999)
            fields->instrument.status = DIALOG_ERROR_MAXIMUM;
        else
            fields->instrument.status = DIALOG_ERROR_CHARACTER;
        return result;
    }
    total = day + night;
    fields->instrument.status = 0;
    if (instrument > total) {
        fields->instrument.status = DIALOG_ERROR_INSTRUMENT_TIME;
        return -1;
    }
    if (total > 1999) {
        FormatLogbookHours(1999, fields->total.text);
        fields->total.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    FormatLogbookHours(total, fields->total.text);
    fields->total.status = 0;
    return 0;
}

// Original: MAIN.DLL 0x2093f480
// FUNCTION: MAIN 0x2093f480
int ResetLogbookFileDialog(LogbookDialog* dialog)
{
    dialog->file.accepted = 0;
    return 0;
}

// Original: MAIN.DLL 0x2093f490
// FUNCTION: MAIN 0x2093f490
int ShowLogbookFileDialog(LogbookDialog* dialog)
{
    int result;

    ResetLogbookFileDialog(dialog);
    result = ImportTable.api.link->dialog_show(0x14070001, dialog);
    if (dialog->file.accepted == 1 && result == 0 && dialog->file.filename.status == DIALOG_ERROR_FILE_EXISTS) {
        dialog->file.filename.status = 0;
        dialog->file.overwrite = 0;
        DeleteLogbookFile(dialog->file.filename.text);
        ImportTable.api.link->table_delete_all(&g_logbooks);
        ImportTable.api.link->table_delete_all(&g_logEntries);
        result = LoadLogbookList();
    }
    return result;
}

// GLOBAL: MAIN 0x20952200
unsigned short g_logYear;
// GLOBAL: MAIN 0x20952204
char g_logDayText[8];
// GLOBAL: MAIN 0x2095220c
unsigned short g_logDayOfYear;
// GLOBAL: MAIN 0x20952210
char g_logYearText[8];
// GLOBAL: MAIN 0x20952238
char g_logMonthText[8];

// Original: MAIN.DLL 0x2093f500
// FUNCTION: MAIN 0x2093f500
void FormatLogbookDate(char* date)
{
    unsigned char month;
    unsigned short day;
    g_logYear = ImportTable.global.state->zulu_year;
    g_logDayOfYear = ImportTable.global.state->zulu_day;
    ConvertDayOfYear(&g_logDayOfYear, &g_logYear, &month, &day);
    ImportTable.numeric.link->formatValue(&g_logYear, 0, g_logYearText);
    ImportTable.numeric.link->formatValue(&month, 7, g_logMonthText);
    ImportTable.numeric.link->formatValue(&day, 0, g_logDayText);
    date[0] = g_logMonthText[1];
    date[1] = g_logMonthText[2];
    date[2] = '-';
    date[3] = g_logDayText[3];
    date[4] = g_logDayText[4];
    date[5] = '-';
    date[6] = g_logYearText[3];
    date[7] = g_logYearText[4];
    date[8] = 0;
}

// Original: MAIN.DLL 0x2093f5d0
// FUNCTION: MAIN 0x2093f5d0
int ShowLogbookEntryDialog(LogbookDialog* dialog)
{
    char date[9] = "";
    char model[32];
    char aircraft[32];
    char title[MAX_PATH];
    int result = ResetLogbookEntryDialog(dialog);
    unsigned i;
    if (result != 0)
        return result;

    if (dialog->action == 5) {
        ImportTable.api.link->string_copy(dialog->entry.date.text, dialog->entries[dialog->entryIndex].date);
        ImportTable.api.link->string_copy(dialog->entry.remarks.text, dialog->entries[dialog->entryIndex].remarks);
        ImportTable.api.link->string_copy(dialog->entry.day.text, dialog->entries[dialog->entryIndex].day);
        ImportTable.api.link->string_copy(dialog->entry.night.text, dialog->entries[dialog->entryIndex].night);
        ImportTable.api.link->string_copy(dialog->entry.instrument.text, dialog->entries[dialog->entryIndex].instrument);
        ImportTable.api.link->string_copy(dialog->entry.total.text, dialog->entries[dialog->entryIndex].total);
        ImportTable.api.link->memory_set(aircraft, 0, sizeof(aircraft));
        ImportTable.api.link->string_copy(aircraft, dialog->entry.aircraft.text);
        for (i = 0; i < dialog->modelCount; ++i) {
            ImportTable.api.link->memory_set(model, 0, sizeof(model));
            ImportTable.api.link->string_copy(model, dialog->models[i].name);
            model[16] = 0;
            if (!ImportTable.api.link->string_compare_ignore_case(model, aircraft))
                break;
        }
    } else if (dialog->action == 4) {
        FormatLogbookDate(date);
        ImportTable.api.link->string_copy(dialog->entry.date.text, date);
        if (dialog->fromFlight)
            goto show;
        ImportTable.api.link->memory_set(dialog->entry.remarks.text, ' ', 24);
        FormatLogbookHours(0, dialog->entry.day.text);
        FormatLogbookHours(0, dialog->entry.night.text);
        FormatLogbookHours(0, dialog->entry.instrument.text);
        FormatLogbookHours(0, dialog->entry.total.text);
        ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 1, title, sizeof(title));
        for (i = 0; i < dialog->modelCount; ++i) {
            if (!ImportTable.api.link->string_compare_ignore_case(title, dialog->models[i].name))
                break;
        }
    } else {
        return -1;
    }
    dialog->modelIndex = i;
show:
    // The automatic flight entry skips model selection at 0x2093f872.
    result = ImportTable.api.link->dialog_show(0x14070002, dialog);
    ImportTable.api.link->memory_free((void**)&dialog->models);
    return result;
}

// Original: MAIN.DLL 0x2093f8c0
// FUNCTION: MAIN 0x2093f8c0
int ResetLogbookEntryDialog(LogbookDialog* dialog)
{
    int result = 0;
    dialog->entry.accepted = result;
    if (!dialog->models)
        result = LoadLogbookAircraft(dialog);
    return result;
}

// Original: MAIN.DLL 0x2093f8e0
// FUNCTION: MAIN 0x2093f8e0
int UpdateLogbookTitle(LogbookDialog* dialog)
{
    unsigned i;

    ImportTable.api.link->memory_set(dialog->files[dialog->fileIndex].title, 0, 30);
    for (i = 0; i <= 30; ++i) {
        dialog->files[dialog->fileIndex].title[i] = dialog->title[i];
        if (!dialog->title[i])
            break;
    }
    dialog->titleStatus = 0;
    return 0;
}

// Original: MAIN.DLL 0x2093f940
// FUNCTION: MAIN 0x2093f940
int CheckLogbookDiskSpace(int action)
{
    UINT64 freeSpace;
    char drive[256];
    char directory[MAX_PATH];
    if (ImportTable.api.link->file_app_dir(directory))
        return 0;
    if (ImportTable.api.link->file_path_split(directory, drive, NULL, NULL, NULL))
        return 0;
    if (ImportTable.api.link->file_disk_space_free(drive, &freeSpace))
        return 0;

    if (!freeSpace.hi && freeSpace.lo < 5000) {
        if (action == 1)
            ImportTable.utilities.link->message(2, 1, (const char*)0xf4b8, (const char*)0xf4a1, NULL, NULL, NULL, NULL);
        else
            ImportTable.utilities.link->message(2, 1, (const char*)0xf4b9, (const char*)0xf4a1, NULL, NULL, NULL, NULL);
        return 0;
    }
    return 1;
}
