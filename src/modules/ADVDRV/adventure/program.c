#include "adventure/program.h"

// GLOBAL: ADVDRV 0x2061a0e8
unsigned g_statementsPerFrame = 3;

// GLOBAL: ADVDRV 0x2061a0ec
unsigned g_displayTime = 5 * 18;

// GLOBAL: ADVDRV 0x2061b408
unsigned g_statementCount = 0;

// GLOBAL: ADVDRV 0x2061b40c
unsigned g_integerDigits = 0;

// GLOBAL: ADVDRV 0x2061b410
char g_text[0x400] = { 0 };

// GLOBAL: ADVDRV 0x2061b810
void* g_shownMessage = NULL;

// GLOBAL: ADVDRV 0x2061b814
int g_lineEnded = FALSE;

// GLOBAL: ADVDRV 0x2061b818
unsigned g_maxDecimals = 0;

// GLOBAL: ADVDRV 0x2061b81c
unsigned g_minDecimals = 0;

// GLOBAL: ADVDRV 0x2061b820
int g_savedWaitState = 0;

// GLOBAL: ADVDRV 0x2061b824
unsigned g_waitEnd = 0;

// GLOBAL: ADVDRV 0x2061b828
int g_appendComMessage = FALSE;

// GLOBAL: ADVDRV 0x2061b82c
void* g_awaitedMessage = NULL;

// Only reset, never read.
// GLOBAL: ADVDRV 0x2061b830
int g_unused830 = 0;

// GLOBAL: ADVDRV 0x2061b838
ProgramCall g_calls[CALL_DEPTH] = { 0 };

// GLOBAL: ADVDRV 0x2061b9c8
int g_appendDisplay = FALSE;

// GLOBAL: ADVDRV 0x2061b9cc
unsigned g_callDepth = 0;

// GLOBAL: ADVDRV 0x2061b9d0
char g_printEnabled = FALSE;

// GLOBAL: ADVDRV 0x2061b9d4
unsigned g_savedWaitEnd = 0;

// GLOBAL: ADVDRV 0x2061b9d8
GroundPosition g_positions[3] = { 0 };

// GLOBAL: ADVDRV 0x2061a0f0
GroundPosition* g_oldPosition = &g_positions[2];

// GLOBAL: ADVDRV 0x2061ba08
int g_running = FALSE;

// GLOBAL: ADVDRV 0x2061ba0c
unsigned char* g_program = NULL;

// GLOBAL: ADVDRV 0x2061ba10
unsigned char* g_next = NULL;

// GLOBAL: ADVDRV 0x2061ba14
int g_southLatitudes = FALSE;

// GLOBAL: ADVDRV 0x2061ba18
int g_eastLongitudes = FALSE;

// GLOBAL: ADVDRV 0x2061ba1c
char** g_strings = NULL;

// GLOBAL: ADVDRV 0x2061ba20
int g_ignoreFlightLoad = FALSE;
