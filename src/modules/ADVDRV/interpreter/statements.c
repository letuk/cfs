#include <stdio.h>
#include <string.h>
#include "adventure/adventure.h"
#include "debug/console.h"
#include "input/keys.h"
#include "interpreter/interpreter.h"
#include "module/imports.h"
#include "positions/coordinates.h"
#include "sound/sound.h"
#include "triggers/triggers.h"
#include "weather/weather.h"
#include "module/system_headers.h"

#define IDS_CONSOLE_TITLE 0x2330
#define IDS_PILOT_DIRECTORY 0x9002
#define IDS_SITUATION_DIRECTORY 0x9004
#define IDS_VIDEO_DIRECTORY 0x9007
#define IDS_ADVENTURE_VIDEO_DIRECTORY 0x900f
#define IDS_MISSION_DIRECTORY 0x901b
#define IDS_QUICK_COMBAT_DIRECTORY 0x901c
#define IDS_NO_FLIGHT 0xf438
#define IDS_DAMAGED_ADVENTURE 0xf439
#define IDS_NO_MISSION 0xf43b

#define NOT_FOUND (-1) // Result of file_exist

#define COMMAND_EXIT 0x10037

#define MAX_HANDLER_STATEMENTS 10000

// Kinds of waits in the program.
#define WAIT_FOR_MESSAGE 2
#define WAIT_FOR_SOUND 3

// Parts of a text.
#define TEXT_END 0
#define TEXT_CONTINUE 1
#define TEXT_LITERAL 2
#define TEXT_NUMBER 3
#define TEXT_STRING 4

#define STRING_IN_TABLE '2'

#define LAST_STATEMENT 45

char* ReadText(void);
void Call(int target, unsigned char* next, int isHandler);

// Original: ADVDRV.DLL 0x20611c00
// FUNCTION: ADVDRV 0x20611c00
void EnableKeysStatement(void)
{
    unsigned char mode;
    unsigned char count;
    unsigned key;
    void (*change)(unsigned key);

    mode = ReadByte();
    if (!mode) {
        ReleaseKeys();
        return;
    }
    change = mode == 1 ? EnableKey : DisableKey;
    count = ReadByte();
    while (count--) {
        key = EvaluateInteger();
        if (key && key <= MAX_KEY)
            change(key);
    }
}

// Original: ADVDRV.DLL 0x20611c70
// FUNCTION: ADVDRV 0x20611c70
void EndProgram(void)
{
    StopAdventure();
}

// Original: ADVDRV.DLL 0x20611c80
// FUNCTION: ADVDRV 0x20611c80
void InvalidProgram(void)
{
    EndProgram();
    ImportTable.utility.link->showMessage(1, 4, (char*)IDS_DAMAGED_ADVENTURE, 0, 0, 0, 0, 0);
}

// Original: ADVDRV.DLL 0x20611cb0
// FUNCTION: ADVDRV 0x20611cb0
void IfStatement(void)
{
    int otherwise = ReadInteger();

    if (!EvaluateInteger())
        g_next = g_program + otherwise;
}

// Original: ADVDRV.DLL 0x20611ce0
// FUNCTION: ADVDRV 0x20611ce0
void PlaySoundStatement(void)
{
    if (g_soundEnabled && ImportTable.global.state->sound_master)
        PlaySoundFile((char*)g_next);
    SkipString();
}

// Original: ADVDRV.DLL 0x20611d30
// FUNCTION: ADVDRV 0x20611d30
void DisplayStatement(void)
{
    char* text = ReadText();

    if (text && g_messagesEnabled == TRUE) {
        g_shownMessage = ImportTable.messages.link->show(text, MESSAGE_DISPLAY, g_displayTime, g_appendDisplay);
        g_appendDisplay = !g_lineEnded;
    }
}

// Original: ADVDRV.DLL 0x20611d80
// FUNCTION: ADVDRV 0x20611d80
void ComMessageStatement(void)
{
    char* text = ReadText();

    if (text && g_messagesEnabled == TRUE) {
        g_shownMessage = ImportTable.messages.link->show(text, MESSAGE_COM, g_displayTime, g_appendComMessage);
        g_appendComMessage = !g_lineEnded;
    }
}

// Original: ADVDRV.DLL 0x20611dd0
// FUNCTION: ADVDRV 0x20611dd0
void PrintStatement(void)
{
    char* text = ReadText();

    if (text && g_printEnabled) {
        PrintText(text);
        if (g_lineEnded)
            PrintText("\n");
    }
}

// Original: ADVDRV.DLL 0x20611e00
// FUNCTION: ADVDRV 0x20611e00
void PrecisionStatement(void)
{
    unsigned integerDigits = EvaluateInteger();
    unsigned minDecimals = EvaluateInteger();
    unsigned maxDecimals = EvaluateInteger();

    if (maxDecimals < 9 && minDecimals <= maxDecimals && integerDigits < 9) {
        if (!integerDigits && !minDecimals)
            integerDigits = 1;
        g_integerDigits = integerDigits;
        g_minDecimals = minDecimals;
        g_maxDecimals = maxDecimals;
    } else {
        ReportError(PROGRAM_ERROR_PRECISION);
    }
}

// Original: ADVDRV.DLL 0x20611e50
// FUNCTION: ADVDRV 0x20611e50
void PrintTimeStatement(void)
{
    int seconds = EvaluateInteger();

    if (seconds < 0)
        ReportError(PROGRAM_ERROR_PRINT_TIME);
    else
        g_displayTime = seconds * 18;
}

// Original: ADVDRV.DLL 0x20611e70
// FUNCTION: ADVDRV 0x20611e70
void ConsoleStatement(void)
{
    char title[0x80];

    g_printEnabled = ReadByte();
    if (g_console && !g_printEnabled) {
        FreeConsole();
        g_console = NULL;
    } else if (!g_console && g_printEnabled) {
        AllocConsole();
        title[0] = '\0';
        ImportTable.api.link->resource_string_get(IDS_CONSOLE_TITLE, title, sizeof(title));
        SetConsoleTitleA(title[0] ? title : "APL");
        g_console = GetStdHandle(STD_OUTPUT_HANDLE);
    }
}

// Waits for a time in seconds, for a key, for the end of the last message or
// for the end of all sounds. Zero seconds fetch the last key without a wait.
// Original: ADVDRV.DLL 0x20611f10
// FUNCTION: ADVDRV 0x20611f10
void WaitStatement(void)
{
    double seconds = EvaluateNumber();
    unsigned char kind = ReadByte();

    if (kind == WAIT_FOR_MESSAGE) {
        if (g_shownMessage && g_messagesEnabled == TRUE) {
            g_awaitedMessage = g_shownMessage;
            g_waitState = WAIT_MESSAGE;
        }
    } else if (kind == WAIT_FOR_SOUND) {
        if (IsSoundPlaying())
            g_waitState = WAIT_SOUND;
    } else if (seconds < 0.0 && (!kind || seconds != -1.0)) {
        ReportError(PROGRAM_ERROR_WAIT_TIME);
    } else if (seconds == 0.0) {
        if (g_pressedKey || kind == 1)
            g_lastKey = g_pressedKey;
        g_pressedKey = 0;
    } else if (seconds == -1.0) {
        g_waitState = WAIT_KEY;
    } else if (seconds > 0.0) {
        g_waitEnd = (unsigned)(int)(seconds * 1000.0);
        g_waitEnd += ImportTable.api.link->application_time_get();
        g_waitState = kind == 1 ? WAIT_TIME_OR_KEY : WAIT_TIME;
    }
}

// Original: ADVDRV.DLL 0x20612040
// FUNCTION: ADVDRV 0x20612040
void GotoStatement(void)
{
    g_next = g_program + *(int*)g_next;
}

// Original: ADVDRV.DLL 0x20612060
// FUNCTION: ADVDRV 0x20612060
void OnGotoStatement(void)
{
    int count = ReadByte();
    int index = EvaluateInteger();

    if (index >= 0 && index < count)
        g_next = g_program + ((int*)g_next)[index];
    else
        g_next += count * sizeof(int);
}

// Original: ADVDRV.DLL 0x206120b0
// FUNCTION: ADVDRV 0x206120b0
void GosubStatement(void)
{
    Call(*(int*)g_next, g_next + sizeof(int), FALSE);
}

// Original: ADVDRV.DLL 0x206120d0
// FUNCTION: ADVDRV 0x206120d0
void OnGosubStatement(void)
{
    int count = ReadByte();
    int index = EvaluateInteger();

    if (index >= 0 && index < count)
        Call(((int*)g_next)[index], g_next + count * sizeof(int), FALSE);
    else
        g_next += count * sizeof(int);
}

// Runs a subroutine to its end between two statements of the program.
// Original: ADVDRV.DLL 0x20612120
// FUNCTION: ADVDRV 0x20612120
void RunHandler(int target)
{
    unsigned depth;

    if (g_inHandler == TRUE)
        return;
    depth = g_callDepth;
    Call(target, g_next, TRUE);
    g_inHandler = TRUE;
    g_savedWaitState = g_waitState;
    g_savedWaitEnd = g_waitEnd;
    g_waitState = WAIT_NONE;
    while (g_callDepth != depth && g_statementCount < MAX_HANDLER_STATEMENTS) {
        if (!g_running || ImportTable.global.state->pause_flag == TRUE ||
            ImportTable.global.state->demo_play_run == TRUE || g_waitState != WAIT_NONE)
            break;
        ExecuteStatement();
    }
    if (g_statementCount == MAX_HANDLER_STATEMENTS) {
        ReportError(PROGRAM_ERROR_ENDLESS_LOOP);
        StopAdventure();
    }
}

// Original: ADVDRV.DLL 0x206121e0
// FUNCTION: ADVDRV 0x206121e0
void Call(int target, unsigned char* next, int isHandler)
{
    if (g_callDepth >= CALL_DEPTH) {
        ReportError(PROGRAM_ERROR_STACK_OVERFLOW);
        return;
    }
    g_calls[g_callDepth].next = next;
    g_calls[g_callDepth].isHandler = isHandler;
    ++g_callDepth;
    g_next = g_program + target;
}

// Original: ADVDRV.DLL 0x20612230
// FUNCTION: ADVDRV 0x20612230
void OnCrashStatement(void)
{
    g_crashHandler = ReadInteger();
}

// Original: ADVDRV.DLL 0x20612250
// FUNCTION: ADVDRV 0x20612250
void OnStallStatement(void)
{
    g_stallHandler = ReadInteger();
}

// Original: ADVDRV.DLL 0x20612270
// FUNCTION: ADVDRV 0x20612270
void OnSplashStatement(void)
{
    g_splashHandler = ReadInteger();
}

// Original: ADVDRV.DLL 0x20612290
// FUNCTION: ADVDRV 0x20612290
void ReturnStatement(void)
{
    if (!g_callDepth) {
        ReportError(PROGRAM_ERROR_STACK_UNDERFLOW);
        return;
    }
    --g_callDepth;
    g_next = g_calls[g_callDepth].next;
    if (g_calls[g_callDepth].isHandler) {
        g_inHandler = FALSE;
        g_waitState = g_savedWaitState;
        g_waitEnd = g_savedWaitEnd;
    }
}

// Stores the end and the step in the operands of the following NEXT statement.
// Original: ADVDRV.DLL 0x206122e0
// FUNCTION: ADVDRV 0x206122e0
void ForStatement(void)
{
    AssignmentTarget target;
    double start;
    double end;
    double step;

    ReadTarget(&target);
    start = EvaluateNumber();
    end = EvaluateNumber();
    step = EvaluateNumber();
    *target.number = start - step;
    *(double*)(g_next + 1) = end;
    *(double*)(g_next + 1 + sizeof(double)) = step;
}

// Original: ADVDRV.DLL 0x20612340
// FUNCTION: ADVDRV 0x20612340
void NextStatement(void)
{
    AssignmentTarget target;
    double end = ReadDouble();
    double step = ReadDouble();
    int exit = ReadInteger();

    ReadTarget(&target);
    *target.number = *target.number + step;
    if (step > 0.0 ? end < *target.number : end > *target.number)
        g_next = g_program + exit;
}

// Original: ADVDRV.DLL 0x206123f0
// FUNCTION: ADVDRV 0x206123f0
void LetStatement(void)
{
    AssignmentTarget target;
    double value;

    ReadTarget(&target);
    value = EvaluateNumber();
    Assign(&target, value);
}

// Original: ADVDRV.DLL 0x20612420
// FUNCTION: ADVDRV 0x20612420
void NorthStatement(void)
{
    g_southLatitudes = FALSE;
}

// Original: ADVDRV.DLL 0x20612430
// FUNCTION: ADVDRV 0x20612430
void SouthStatement(void)
{
    g_southLatitudes = TRUE;
}

// Original: ADVDRV.DLL 0x20612440
// FUNCTION: ADVDRV 0x20612440
void EastStatement(void)
{
    g_eastLongitudes = TRUE;
}

// Original: ADVDRV.DLL 0x20612450
// FUNCTION: ADVDRV 0x20612450
void WestStatement(void)
{
    g_eastLongitudes = FALSE;
}

// Original: ADVDRV.DLL 0x20612460
// FUNCTION: ADVDRV 0x20612460
void WeatherStatement(void)
{
    SetWeather();
}

// Original: ADVDRV.DLL 0x20612470
// FUNCTION: ADVDRV 0x20612470
void ExitStatement(void)
{
    g_ignoreFlightLoad = TRUE;
    ImportTable.api.link->application_event_immediate(COMMAND_EXIT, 0);
}

// Altitude zero stands for the ground.
// Original: ADVDRV.DLL 0x20612490
// FUNCTION: ADVDRV 0x20612490
void SetPositionStatement(void)
{
    double value;

    value = EvaluateNumber();
    SetLatitude(value, &ImportTable.global.state->plane0time.lat);
    value = EvaluateNumber();
    SetLongitude(value, &ImportTable.global.state->plane0time.lon);
    value = EvaluateNumber();
    SetFixed(value * 0.3048, &ImportTable.global.state->desired_altitude);
    if (!ImportTable.global.state->desired_altitude.i && !ImportTable.global.state->desired_altitude.f)
        ImportTable.global.state->sim_on_ground = TRUE;
    else
        ImportTable.global.state->sim_on_ground = FALSE;
    ImportTable.global.state->fs_clamp = 15;
    ImportTable.global.state->desired_altitude_set = TRUE;
}

// Original: ADVDRV.DLL 0x20612550
// FUNCTION: ADVDRV 0x20612550
void PlayVideoStatement(void)
{
    char path[MAX_PATH];
    char directory[MAX_PATH];
    char* video;

    video = path;
    ImportTable.api.link->resource_string_get(IDS_ADVENTURE_VIDEO_DIRECTORY, path, sizeof(path));
    ImportTable.api.link->string_copy(directory, g_directory);
    ImportTable.api.link->string_concatenate(directory, "\\");
    ImportTable.api.link->string_concatenate(directory, path);
    ImportTable.api.link->file_path_make(path, 0, directory, (char*)g_next);
    if (ImportTable.api.link->file_exist(path, TYPE_VIDEO) == NOT_FOUND) {
        ImportTable.api.link->resource_string_get(IDS_VIDEO_DIRECTORY, directory, sizeof(directory));
        ImportTable.api.link->file_path_make(path, 0, directory, (char*)g_next);
        if (ImportTable.api.link->file_exist(path, TYPE_VIDEO) == NOT_FOUND) {
            video = (char*)g_next;
            if (ImportTable.api.link->file_exist(video, TYPE_VIDEO) == NOT_FOUND) {
                SkipString();
                return;
            }
        }
    }
    ImportTable.demos.link->play(video, 0);
    SkipString();
}

// Original: ADVDRV.DLL 0x206126d0
// FUNCTION: ADVDRV 0x206126d0
void LoadFlightStatement(void)
{
    FILETYPE type;
    FlightReference flight;
    char directory[0x100];
    char name[0x100];
    char sourceDirectory[0x100];
    int loadAircraft;
    int loadScenery;
    int loadWeather;
    int loadWindows;

    ImportTable.api.link->file_path_split((char*)g_next, sourceDirectory, 0, name, &type);
    flight.type = TYPE_FLIGHT;
    ImportTable.api.link->file_path_make(flight.path, 0, g_directory, name);
    if (ImportTable.api.link->file_exist(flight.path, flight.type) == NOT_FOUND) {
        ImportTable.api.link->resource_string_get(IDS_SITUATION_DIRECTORY, directory, sizeof(directory));
        ImportTable.api.link->file_path_make(flight.path, 0, directory, name);
        if (ImportTable.api.link->file_exist(flight.path, flight.type) == NOT_FOUND) {
            ImportTable.api.link->resource_string_get(IDS_PILOT_DIRECTORY, directory, sizeof(directory));
            ImportTable.api.link->file_path_make(flight.path, 0, directory, name);
            if (ImportTable.api.link->file_exist(flight.path, flight.type) == NOT_FOUND) {
                ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NO_FLIGHT, (char*)g_next, 0, 0, 0, 1);
                StopAdventure();
                return;
            }
        }
    }
    loadAircraft = ImportTable.global.state->stn_load_aircraft_flag;
    loadScenery = ImportTable.global.state->stn_load_dynamic_scenery_flag;
    loadWeather = ImportTable.global.state->stn_load_weather_flag;
    loadWindows = ImportTable.global.state->stn_load_window_positions_flag;
    ImportTable.global.state->stn_load_aircraft_flag = TRUE;
    ImportTable.global.state->stn_load_dynamic_scenery_flag = TRUE;
    ImportTable.global.state->stn_load_weather_flag = TRUE;
    ImportTable.global.state->stn_load_window_positions_flag = TRUE;
    g_ignoreFlightLoad = TRUE;
    ImportTable.flights.link->loadFlight(&flight);
    ImportTable.global.state->stn_load_aircraft_flag = loadAircraft;
    ImportTable.global.state->stn_load_dynamic_scenery_flag = loadScenery;
    ImportTable.global.state->stn_load_weather_flag = loadWeather;
    ImportTable.global.state->stn_load_window_positions_flag = loadWindows;
    SkipString();
}

// Original: ADVDRV.DLL 0x206128f0
// FUNCTION: ADVDRV 0x206128f0
void RestartStatement(void)
{
    memset(g_program + g_header.variablesOffset, 0, g_header.stringsOffset - g_header.variablesOffset);
    StartAdventure();
}

// Original: ADVDRV.DLL 0x20612930
// FUNCTION: ADVDRV 0x20612930
void OnKeyStatement(void)
{
    unsigned short key = EvaluateInteger();
    int target = ReadInteger();
    unsigned i;

    if (target == NO_TARGET) {
        for (i = 0; i < KEY_HANDLER_COUNT; ++i) {
            if (g_keyHandlers[i].key == key) {
                g_keyHandlers[i].key = 0;
                g_keyHandlers[i].target = 0;
                return;
            }
        }
        return;
    }
    for (i = 0; i < KEY_HANDLER_COUNT; ++i) {
        if (g_keyHandlers[i].key == key) {
            g_keyHandlers[i].key = key;
            g_keyHandlers[i].target = target;
            return;
        }
    }
    for (i = 0; i < KEY_HANDLER_COUNT; ++i) {
        if (!g_keyHandlers[i].key) {
            g_keyHandlers[i].key = key;
            g_keyHandlers[i].target = target;
            return;
        }
    }
    ReportError(PROGRAM_ERROR_NO_KEY_SLOT);
}

// Original: ADVDRV.DLL 0x206129e0
// FUNCTION: ADVDRV 0x206129e0
void RateStatement(void)
{
    int rate;

    ImportTable.events.link->remove(g_frameChain, RunFrame);
    rate = ReadByte();
    switch (rate) {
    case 1:
        g_frameChain = CHAIN_1_HZ;
        break;
    case 3:
        g_frameChain = CHAIN_18_HZ;
        break;
    case 4:
        g_frameChain = CHAIN_FRAME;
        break;
    case 2:
        g_frameChain = CHAIN_6_HZ;
        break;
    case 100:
        g_frameChain = CHAIN_6_HZ;
        break;
    default:
        g_frameChain = CHAIN_6_HZ;
        break;
    }
    ImportTable.events.link->add(g_frameChain, RunFrame);
    if (rate == 100)
        g_statementsPerFrame = 3;
    else
        g_statementsPerFrame = EvaluateInteger();
}

// The operands of the three trigger statements stay in the program. Without a
// target they are meant to remove the trigger.
// Original: ADVDRV.DLL 0x20612af0
// FUNCTION: ADVDRV 0x20612af0
void WhenStatement(void)
{
    unsigned char* condition = g_next;
    int target;

    g_next = SkipExpression(g_next);
    target = *(int*)g_next;
    g_next += 2 * sizeof(int);
    if (target != NO_TARGET)
        AddConditionTrigger(condition);
    else
        RemoveConditionTrigger(condition);
}

// Original: ADVDRV.DLL 0x20612b30
// FUNCTION: ADVDRV 0x20612b30
void OnEdgeStatement(void)
{
    unsigned char* condition = g_next;
    double value = EvaluateNumber();
    int target;

    target = *(int*)g_next;
    g_next += 2 * sizeof(int) + sizeof(double);
    if (target != NO_TARGET) {
        *(double*)(g_next - sizeof(double)) = value;
        AddEdgeTrigger(condition);
    } else {
        RemoveEdgeTrigger(condition);
    }
}

// Original: ADVDRV.DLL 0x20612b70
// FUNCTION: ADVDRV 0x20612b70
void OnChangeStatement(void)
{
    unsigned char* condition = g_next;
    double value = EvaluateNumber();
    int target;

    target = *(int*)g_next;
    g_next += sizeof(int) + sizeof(double);
    if (target != NO_TARGET) {
        *(double*)(g_next - sizeof(double)) = value;
        AddChangeTrigger(condition);
    } else {
        RemoveChangeTrigger(condition);
    }
}

// Original: ADVDRV.DLL 0x20612bb0
// FUNCTION: ADVDRV 0x20612bb0
void RemoveTriggerStatement(void)
{
    int target = ReadInteger();

    if (target == NO_TARGET)
        FreeTriggers();
    else
        RemoveTrigger(target);
}

// Original: ADVDRV.DLL 0x20612be0
// FUNCTION: ADVDRV 0x20612be0
void StartMissionStatement(void)
{
    FILETYPE type;
    FlightReference mission;
    char directory[0x100];
    char name[0x100];
    char sourceDirectory[0x100];

    ImportTable.api.link->file_path_split((char*)g_next, sourceDirectory, 0, name, &type);
    mission.type = TYPE_MISSION;
    ImportTable.api.link->file_path_make(mission.path, 0, g_directory, name);
    if (ImportTable.api.link->file_exist(mission.path, mission.type) == NOT_FOUND) {
        ImportTable.api.link->resource_string_get(IDS_MISSION_DIRECTORY, directory, sizeof(directory));
        ImportTable.api.link->file_path_make(mission.path, 0, directory, name);
        if (ImportTable.api.link->file_exist(mission.path, mission.type) == NOT_FOUND) {
            ImportTable.api.link->resource_string_get(IDS_QUICK_COMBAT_DIRECTORY, directory, sizeof(directory));
            ImportTable.api.link->file_path_make(mission.path, 0, directory, name);
            if (ImportTable.api.link->file_exist(mission.path, mission.type) == NOT_FOUND) {
                ImportTable.utility.link->showMessage(1, 1, (char*)IDS_NO_MISSION, (char*)g_next, 0, 0, 0, 1);
                StopAdventure();
                return;
            }
        }
    }
    ImportTable.missions.link->endMission();
    g_ignoreFlightLoad = TRUE;
    ImportTable.missions.link->startMission(mission.path, 5, 1);
    SkipString();
}

// Builds a text from its parts in g_text. Returns null if the program is damaged.
// Original: ADVDRV.DLL 0x20612d90
// FUNCTION: ADVDRV 0x20612d90
char* ReadText(void)
{
    char* end = g_text;
    char* string;
    unsigned width;
    int i;

    g_text[0] = '\0';
    for (;;) {
        switch (ReadByte()) {
        case TEXT_CONTINUE:
            g_lineEnded = TRUE;
            break;
        case TEXT_LITERAL:
            g_lineEnded = FALSE;
            while ((*end++ = ReadByte()) != '\0')
                ;
            --end;
            break;
        case TEXT_NUMBER:
            g_lineEnded = FALSE;
            if (g_maxDecimals > 0)
                width = g_integerDigits + g_minDecimals + 1;
            else
                width = g_minDecimals + g_integerDigits;
            end += sprintf(end, "%0*.*f", width, g_maxDecimals, EvaluateNumber());
            if (g_maxDecimals > 0) {
                for (i = 0; i < (int)(g_maxDecimals - g_minDecimals) && end[-1] == '0'; ++i)
                    --end;
                if (end[-1] == '.')
                    --end;
                *end = '\0';
            }
            break;
        case TEXT_STRING:
            g_lineEnded = FALSE;
            if (ReadByte() != STRING_IN_TABLE)
                InvalidProgram();
            string = g_strings[ReadInteger()];
            while ((*end++ = *string++) != '\0')
                ;
            --end;
            break;
        case TEXT_END:
            return g_text;
        default:
            return NULL;
        }
    }
}

// GLOBAL: ADVDRV 0x2061a0f8
void (*g_statements[])(void) = {
    EndProgram, GotoStatement, IfStatement, ForStatement, NextStatement, GosubStatement, ReturnStatement,
    OnGotoStatement, OnGosubStatement, LetStatement, OnCrashStatement, OnStallStatement, OnKeyStatement,
    DisplayStatement, PlaySoundStatement, InvalidProgram, ComMessageStatement, WaitStatement, NorthStatement,
    SouthStatement, EastStatement, WestStatement, SetPositionStatement, ExitStatement, LoadFlightStatement,
    RestartStatement, WeatherStatement, WeatherStatement, WeatherStatement, WeatherStatement, WeatherStatement,
    WeatherStatement, WeatherStatement, ConsoleStatement, PrintStatement, PrecisionStatement, PrintTimeStatement,
    EnableKeysStatement, PlayVideoStatement, RateStatement, WhenStatement, OnEdgeStatement, OnChangeStatement,
    RemoveTriggerStatement, StartMissionStatement, OnSplashStatement
};

// Original: ADVDRV.DLL 0x20612f30
// FUNCTION: ADVDRV 0x20612f30
void ExecuteStatement(void)
{
    unsigned statement = ReadByte();

    if (statement > LAST_STATEMENT) {
        InvalidProgram();
        return;
    }
    g_statements[statement]();
    ++g_statementCount;
}
