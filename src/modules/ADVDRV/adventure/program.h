#ifndef ADVDRV_PROGRAM_H
#define ADVDRV_PROGRAM_H

#include <windows.h>
#include <fs6/file_types.h>
#include "adventure/adventure.h"

// State of the running program, which all parts of the interpreter share.

// Values of g_waitState.
#define WAIT_NONE 0
#define WAIT_TIME 1
#define WAIT_KEY 2
#define WAIT_TIME_OR_KEY 3
#define WAIT_MESSAGE 4
#define WAIT_SOUND 5

#define CALL_DEPTH 50
#define KEY_HANDLER_COUNT 20
#define NO_TARGET (-1) // Offset in the program that stands for none.

typedef struct ProgramCall {
    unsigned char* next; // Statement after the return.
    int isHandler; // Called by RunHandler, which interrupts the program.
} ProgramCall;

typedef struct KeyHandler {
    unsigned key;
    int target;
} KeyHandler;

// Latitude and longitude at the start of LATLONALT.
typedef struct GroundPosition {
    SIF48 latitude;
    ANGL48 longitude;
} GroundPosition;

extern unsigned g_statementsPerFrame;
extern unsigned g_displayTime; // Ticks of 1/18 second
extern GroundPosition* g_oldPosition;

extern unsigned g_statementCount; // In the current frame
extern unsigned g_integerDigits;
extern char g_text[0x400];
extern void* g_shownMessage;
extern int g_lineEnded;
extern unsigned g_maxDecimals;
extern unsigned g_minDecimals;
extern int g_savedWaitState;
extern unsigned g_waitEnd; // Milliseconds
extern int g_appendComMessage;
extern void* g_awaitedMessage;
extern int g_unused830;
extern ProgramCall g_calls[CALL_DEPTH];
extern int g_appendDisplay;
extern unsigned g_callDepth;
extern char g_printEnabled;
extern unsigned g_savedWaitEnd;
extern GroundPosition g_positions[3]; // Of the last seconds, the newest first.
extern int g_running;
extern unsigned char* g_program;
extern unsigned char* g_next; // Next byte of the program
extern int g_southLatitudes;
extern int g_eastLongitudes;
extern char** g_strings;
extern int g_ignoreFlightLoad;

extern double g_startTime; // Milliseconds
extern int g_soundEnabled;
extern int g_stallHandler;
extern unsigned g_pressedKey;
extern KeyHandler g_keyHandlers[KEY_HANDLER_COUNT];
extern int g_waitState;
extern int g_splashHandler;
extern int g_inHandler;
extern int g_crashHandler;
extern int g_axisKeyPressed;
extern unsigned g_lastKey;
extern int g_messagesEnabled;
extern int g_selectedLesson;
extern int g_pendingHandler;
extern FILETYPE g_type;
extern AdventureHeader g_header;
extern char g_directory[0x100];

#endif
