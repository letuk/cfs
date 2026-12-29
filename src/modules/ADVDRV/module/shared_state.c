#include "adventure/adventure.h"
#include "adventure/program.h"
#include "adventure/progress.h"
#include "input/keys.h"
#include "interpreter/interpreter.h"
#include "sound/sound.h"

// Variables without an initial value. VC5 LINK places them behind the other variables, in the
// order of ADVDRV.common. The headers that declare them belong to the parts that use them.

// GLOBAL: ADVDRV 0x2061baa0
char g_sourceWaveDirectory[0x100];

// GLOBAL: ADVDRV 0x2061bba0
unsigned g_progressSeconds;

// GLOBAL: ADVDRV 0x2061bbc0
char g_waveDirectory[0x100];

// GLOBAL: ADVDRV 0x2061bcc0
char g_userWaveDirectory[0x100];

// GLOBAL: ADVDRV 0x2061bdc0
char g_cacheDirectory[0x100];

// GLOBAL: ADVDRV 0x2061bec0
char g_soundDirectory[0x100];

// GLOBAL: ADVDRV 0x2061bfc0
char g_enabledKeys[KEY_COUNT];

// GLOBAL: ADVDRV 0x2061c7c0
OperatorFunction g_operators[OPERATOR_COUNT];

// GLOBAL: ADVDRV 0x2061c8c0
unsigned g_stackSize;

// GLOBAL: ADVDRV 0x2061c8e0
double g_stack[STACK_SIZE];

// GLOBAL: ADVDRV 0x2061cc00
double g_startTime;

// GLOBAL: ADVDRV 0x2061cc08
int g_soundEnabled;

// GLOBAL: ADVDRV 0x2061cc0c
int g_stallHandler;

// GLOBAL: ADVDRV 0x2061cc10
unsigned g_pressedKey;

// GLOBAL: ADVDRV 0x2061cc20
KeyHandler g_keyHandlers[KEY_HANDLER_COUNT];

// GLOBAL: ADVDRV 0x2061ccc0
int g_waitState;

// GLOBAL: ADVDRV 0x2061ccc4
int g_splashHandler;

// GLOBAL: ADVDRV 0x2061ccc8
int g_inHandler;

// GLOBAL: ADVDRV 0x2061cccc
int g_crashHandler;

// GLOBAL: ADVDRV 0x2061ccd0
int g_axisKeyPressed;

// GLOBAL: ADVDRV 0x2061ccd4
unsigned g_lastKey;

// GLOBAL: ADVDRV 0x2061ccd8
int g_messagesEnabled;

// GLOBAL: ADVDRV 0x2061ccdc
int g_selectedLesson;

// GLOBAL: ADVDRV 0x2061cce0
int g_pendingHandler;

// GLOBAL: ADVDRV 0x2061cce4
FILETYPE g_type;

// GLOBAL: ADVDRV 0x2061cd00
AdventureHeader g_header;

// GLOBAL: ADVDRV 0x2061cf00
char g_directory[0x100];
