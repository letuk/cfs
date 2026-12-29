#include "adventure/adventure.h"
#include "adventure/progress.h"
#include "adventure/program.h"
#include "debug/console.h"
#include "input/keys.h"
#include "interpreter/interpreter.h"
#include "module/imports.h"
#include "sound/sound.h"
#include "sound/wave_cache.h"
#include "triggers/triggers.h"

#define IDS_CHALLENGE_DIRECTORY 0x900a
#define IDS_LESSON_DIRECTORY 0x900b
#define IDS_ADVENTURE_DIRECTORY 0x9009
#define IDS_WAVE_DIRECTORY 0x900d // ADV\WAV
#define IDS_CACHE_DIRECTORY 0x900e // ADV\WAV\CACHE

#define IDS_NO_MEMORY 0xf430
#define IDS_NAME_TOO_LONG 0xf431
#define IDS_CANNOT_OPEN 0xf432
#define IDS_CANNOT_READ 0xf433
#define IDS_NO_ADVENTURE 0xf434
#define IDS_BAD_CHECKSUM 0xf435

#define DEFAULT_PROGRAM_SIZE 0x20000
#define CRASH_SPLASH 0x10 // GLOBAL::crash_flag

// Event chain that runs the program.
// GLOBAL: ADVDRV 0x2061a094
unsigned g_frameChain = CHAIN_6_HZ;

// GLOBAL: ADVDRV 0x2061b400
unsigned g_checksum = 0;

// GLOBAL: ADVDRV 0x2061b404
unsigned long g_bytesRead = 0;

// Original: ADVDRV.DLL 0x20611020
// FUNCTION: ADVDRV 0x20611020
void ModuleInit(void)
{
    ResetProgram();
    InitializeKeys();
    ImportTable.events.link->add(g_frameChain, RunFrame);
    ImportTable.events.link->add(CHAIN_1_HZ, (EventHandler)RecordPosition);
    ImportTable.events.link->add(CHAIN_COMMAND, (EventHandler)HandleCommand);
    InitializeSound();
    g_userWaveDirectory[0] = '\0';
    ImportTable.api.link->configuration_int_get("APL", "MAX_EVENTS", &g_maxTriggers);
    ImportTable.api.link->configuration_string_get("APL", "WAVE", g_userWaveDirectory, sizeof(g_userWaveDirectory));
    ImportTable.api.link->file_path_make(g_sourceWaveDirectory, 0,
        ImportTable.api.link->application_installed_from_dir_get(), "adv\\wav");
    ImportTable.api.link->resource_string_get(IDS_WAVE_DIRECTORY, g_waveDirectory, sizeof(g_waveDirectory));
    ImportTable.api.link->resource_string_get(IDS_CACHE_DIRECTORY, g_cacheDirectory, sizeof(g_cacheDirectory));
}

// Original: ADVDRV.DLL 0x20611100
// FUNCTION: ADVDRV 0x20611100
void ModuleDeinit(void)
{
    ReleaseKeys();
    ImportTable.events.link->remove(g_frameChain, RunFrame);
    ImportTable.events.link->remove(CHAIN_1_HZ, (EventHandler)RecordPosition);
    ImportTable.events.link->remove(CHAIN_COMMAND, (EventHandler)HandleCommand);
    UnregisterSounds();
}

// Original: ADVDRV.DLL 0x20611140
// FUNCTION: ADVDRV 0x20611140
int IsAdventureRunning(FILETYPE* type)
{
    if (!g_running)
        return FALSE;
    if (type)
        *type = g_type;
    return TRUE;
}

// Original: ADVDRV.DLL 0x20611170
// FUNCTION: ADVDRV 0x20611170
void StopAdventure(void)
{
    if (g_running == TRUE) {
        ShowProgress(FALSE);
        g_running = FALSE;
    }
    ClearMessages();
    StopSounds();
    UpdateWaveCache(FALSE);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleNotification);
    FreeProgram();
    FreeTriggers();
    if (g_console) {
        FreeConsole();
        g_console = NULL;
    }
}

// Original: ADVDRV.DLL 0x206111d0
// FUNCTION: ADVDRV 0x206111d0
void StartAdventure(void)
{
    InitializeOperators();
    ReleaseKeys();
    StopSounds();
    ResetProgram();
    g_running = TRUE;
}

// Original: ADVDRV.DLL 0x206111f0
// FUNCTION: ADVDRV 0x206111f0
void LoadAdventure(char* path, FILETYPE type)
{
    AFILE* file;
    unsigned long size;
    unsigned i;
    unsigned length;
    char* text;
    unsigned char* code;

    g_type = type;
    switch (type) {
    case TYPE_CHALLENGE:
        ImportTable.api.link->resource_string_get(IDS_CHALLENGE_DIRECTORY, g_directory, sizeof(g_directory));
        break;
    case TYPE_LESSON:
        ImportTable.api.link->resource_string_get(IDS_LESSON_DIRECTORY, g_directory, sizeof(g_directory));
        break;
    case TYPE_ADVENTURE:
        ImportTable.api.link->resource_string_get(IDS_ADVENTURE_DIRECTORY, g_directory, sizeof(g_directory));
        break;
    }
    g_running = FALSE;
    if (ImportTable.api.link->string_length(path) > 0x100) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NAME_TOO_LONG, 0, 0, 0, 0, 0);
        return;
    }
    if (ImportTable.api.link->file_open(&file, path, type, 0)) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_CANNOT_OPEN, 0, 0, 0, 0, 0);
        return;
    }
    FreeProgram();
    if (ImportTable.api.link->file_size_get(file, &size))
        size = DEFAULT_PROGRAM_SIZE;
    if (ImportTable.api.link->memory_alloc(1, size, (void**)&g_program, 1)) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NO_MEMORY, 0, 0, 0, 0, 0);
        ImportTable.api.link->file_close(file);
        return;
    }
    if (ReadHeader(file, (AdventureHeader*)g_program)) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NO_ADVENTURE, 0, 0, 0, 0, 0);
        ImportTable.api.link->file_close(file);
        return;
    }
    ImportTable.api.link->memory_copy(&g_header, g_program, sizeof(g_header));
    if (ImportTable.api.link->file_read(file, g_program, size, &g_bytesRead) || !g_bytesRead) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_CANNOT_READ, 0, 0, 0, 0, 0);
        ImportTable.api.link->file_close(file);
        return;
    }
    ImportTable.api.link->file_close(file);
    if (ImportTable.utility.link->calculateChecksum(g_program, g_bytesRead) != g_checksum) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_BAD_CHECKSUM, 0, 0, 0, 0, 0);
        return;
    }
    if (g_header.majorVersion <= 6 && (g_header.majorVersion != 6 || g_header.minorVersion <= 0)) {
        length = g_bytesRead;
        code = g_program;
        for (i = length; i-- != 0;)
            code[i] = (unsigned char)(i - code[i]);
    } else {
        if (ImportTable.api.link->memory_alloc(1, g_header.stringCount * sizeof(char*), (void**)&g_strings, 1)) {
            ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NO_MEMORY, 0, 0, 0, 0, 0);
            ImportTable.api.link->memory_free((void**)&g_program);
            return;
        }
        text = (char*)g_program + g_header.stringsOffset;
        for (i = 0; i < g_header.stringCount; ++i) {
            length = ImportTable.api.link->string_length(text);
            ImportTable.api.link->memory_alloc(1, length + 1, (void**)&g_strings[i], 0);
            ImportTable.api.link->string_copy(g_strings[i], text);
            text += length + 1;
        }
        ImportTable.api.link->memory_realloc(1, g_header.stringsOffset, (void**)&g_program);
    }
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleNotification);
    ShowProgress(TRUE);
    ImportTable.global.state->pause_request = FALSE;
    SetSoundDirectory();
    UpdateWaveCache(TRUE);
    StartAdventure();
}

// Returns zero if the file is an adventure.
// Original: ADVDRV.DLL 0x206115c0
// FUNCTION: ADVDRV 0x206115c0
int ReadHeader(AFILE* file, AdventureHeader* header)
{
    if (!ImportTable.api.link->file_read(file, header, sizeof(AdventureHeader), &g_bytesRead) &&
        g_bytesRead == sizeof(AdventureHeader) && !CheckHeader(header))
        return 0;
    return -1;
}

// Original: ADVDRV.DLL 0x20611610
// FUNCTION: ADVDRV 0x20611610
int CheckHeader(AdventureHeader* header)
{
    // STRING: ADVDRV 0x2061a0d8
    if ((!ImportTable.api.link->string_compare(header->signature, "FS6 Adventure\x1a") &&
            header->majorVersion == 1 && header->minorVersion == 0) ||
        // STRING: ADVDRV 0x2061a0c8
        (!ImportTable.api.link->string_compare(header->signature, "FS6X Adventure\x1a") &&
            header->majorVersion == 6 && header->minorVersion == 1) ||
        // STRING: ADVDRV 0x2061a0b8
        (!ImportTable.api.link->string_compare(header->signature, "WWII Adventure\x1a") &&
            header->majorVersion == 6 && header->minorVersion == 2)) {
        g_checksum = header->checksum;
        return 0;
    }
    return -1;
}

// Original: ADVDRV.DLL 0x206116b0
// FUNCTION: ADVDRV 0x206116b0
void ResetProgram(void)
{
    g_running = FALSE;
    g_next = g_program;
    g_crashHandler = NO_TARGET;
    g_stallHandler = NO_TARGET;
    g_splashHandler = NO_TARGET;
    g_pendingHandler = NO_TARGET;
    g_inHandler = FALSE;
    g_southLatitudes = FALSE;
    g_eastLongitudes = FALSE;
    g_pressedKey = 0;
    g_lastKey = 0;
    ImportTable.api.link->memory_set(g_keyHandlers, 0, sizeof(g_keyHandlers));
    g_startTime = ImportTable.api.link->application_time_get();
    g_statementsPerFrame = 3;
    g_printEnabled = FALSE;
    g_callDepth = 0;
    g_waitState = WAIT_NONE;
    g_awaitedMessage = NULL;
    g_shownMessage = NULL;
    g_appendDisplay = FALSE;
    g_appendComMessage = FALSE;
    g_unused830 = 0;
    g_integerDigits = 1;
    g_minDecimals = 1;
    g_maxDecimals = 4;
    g_ignoreFlightLoad = FALSE;
    g_soundEnabled = TRUE;
    g_messagesEnabled = TRUE;
    g_axisKeyPressed = FALSE;
    g_frameChain = CHAIN_6_HZ;
    FreeTriggers();
}

// Original: ADVDRV.DLL 0x206117b0
// FUNCTION: ADVDRV 0x206117b0
void FreeProgram(void)
{
    unsigned i;

    if (g_program)
        ImportTable.api.link->memory_free((void**)&g_program);
    if (g_strings) {
        for (i = g_header.stringCount; i-- != 0;) {
            if (g_strings[i])
                ImportTable.api.link->memory_free((void**)&g_strings[i]);
        }
        ImportTable.api.link->memory_free((void**)&g_strings);
    }
}

// Original: ADVDRV.DLL 0x20611820
// FUNCTION: ADVDRV 0x20611820
void ClearMessages(void)
{
    g_awaitedMessage = NULL;
    g_shownMessage = NULL;
    ImportTable.messages.link->clear();
}

// Loading a flight ends the adventure, unless the adventure itself does it.
// Original: ADVDRV.DLL 0x20611840
// FUNCTION: ADVDRV 0x20611840
void IgnoreFlightLoad(int ignore)
{
    g_ignoreFlightLoad = ignore;
}

// Original: ADVDRV.DLL 0x20611850
// FUNCTION: ADVDRV 0x20611850
int HandleNotification(unsigned notification, unsigned data)
{
    switch (notification) {
    case NOTIFY_FLIGHT_LOADED:
        if (g_ignoreFlightLoad)
            g_ignoreFlightLoad = FALSE;
        else
            StopAdventure();
        break;
    case NOTIFY_MESSAGE_END:
        if (g_awaitedMessage == (void*)data) {
            g_waitState = WAIT_NONE;
            g_awaitedMessage = NULL;
            g_shownMessage = NULL;
        }
        break;
    case NOTIFY_SHUTDOWN:
        g_progressDisabled = TRUE;
        StopAdventure();
        break;
    case NOTIFY_END_FLIGHT:
        g_progressDisabled = TRUE;
        StopAdventure();
        break;
    }
    return 0;
}

// Original: ADVDRV.DLL 0x20611930
// FUNCTION: ADVDRV 0x20611930
int RunFrame(unsigned value, unsigned data)
{
    int handler;
    unsigned crash;
    unsigned i;

    if (!g_running || ImportTable.global.state->pause_flag == TRUE || ImportTable.global.state->demo_play_run == TRUE)
        return 0;
    g_statementCount = 0;
    CheckSoundSetting();
    if ((g_crashHandler != NO_TARGET || g_splashHandler != NO_TARGET) && ImportTable.global.state->crash_protector <= 1)
        ImportTable.global.state->crash_protector = 2;
    if (!g_inHandler) {
        crash = ImportTable.global.state->crash_flag;
        if (crash) {
            if (crash == CRASH_SPLASH && g_splashHandler != NO_TARGET) {
                RunHandler(g_splashHandler);
                ImportTable.global.state->crash_flag = 0;
            } else if (g_crashHandler != NO_TARGET) {
                RunHandler(g_crashHandler);
                ImportTable.global.state->crash_flag = 0;
            } else {
                g_progressDisabled = TRUE;
                StopAdventure();
            }
        }
        if (g_stallHandler != NO_TARGET && ImportTable.global.state->stall_warning == TRUE)
            RunHandler(g_stallHandler);
        if (g_pendingHandler != NO_TARGET) {
            RunHandler(g_pendingHandler);
            g_pendingHandler = NO_TARGET;
        }
    }
    if (g_waitState != WAIT_NONE) {
        if (g_waitState == WAIT_MESSAGE || g_waitState == WAIT_SOUND) {
            if (g_pressedKey) {
                g_lastKey = g_pressedKey;
                g_pressedKey = 0;
            }
            return 0;
        }
        if (g_waitState == WAIT_TIME) {
            if (g_pressedKey) {
                g_lastKey = g_pressedKey;
                g_pressedKey = 0;
            }
            if (ImportTable.api.link->application_time_get() < g_waitEnd)
                return 0;
            g_waitState = WAIT_NONE;
        } else if (g_waitState == WAIT_KEY) {
            if (!g_pressedKey)
                return 0;
            g_lastKey = g_pressedKey;
            g_pressedKey = 0;
            g_waitState = WAIT_NONE;
        } else if (g_waitState == WAIT_TIME_OR_KEY) {
            if (g_pressedKey) {
                g_lastKey = g_pressedKey;
                g_pressedKey = 0;
            } else if (ImportTable.api.link->application_time_get() < g_waitEnd) {
                return 0;
            }
            g_waitState = WAIT_NONE;
        }
    }
    if (!g_program)
        return 0;
    if (!g_inHandler) {
        while (CheckNextTrigger(&handler)) {
            if (handler != NO_TARGET)
                RunHandler(handler);
        }
    }
    for (i = 0; i < g_statementsPerFrame; ++i) {
        if (!g_running || ImportTable.global.state->pause_flag == TRUE ||
            ImportTable.global.state->demo_play_run == TRUE || g_waitState != WAIT_NONE)
            break;
        ExecuteStatement();
    }
    return 0;
}

// Keeps the positions of the last seconds for the ground track.
// Original: ADVDRV.DLL 0x20611ba0
// FUNCTION: ADVDRV 0x20611ba0
void RecordPosition(unsigned value, unsigned data)
{
    ImportTable.api.link->memory_copy(&g_positions[1], &g_positions[0], 2 * sizeof(GroundPosition));
    g_positions[0].latitude.f = ImportTable.global.state->plane0time.lat.f;
    g_positions[0].latitude.i = ImportTable.global.state->plane0time.lat.i;
    g_positions[0].longitude.lo = ImportTable.global.state->plane0time.lon.lo;
    g_positions[0].longitude.hi = ImportTable.global.state->plane0time.lon.hi;
}
