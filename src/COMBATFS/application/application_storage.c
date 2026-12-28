#include "application_state.h"
#include "files/files.h"
#include "memory/memory.h"
#include "application_platform.h"
#include "installation_media.h"
#include "application_language.h"
#include "input/keyboard_state.h"
#include "modules/modules.h"

// GLOBAL: COMBATFS 0x0041ff68
FS6LINK** g_moduleInitializationOrder;

// Shared application heap handle and file status.
// GLOBAL: COMBATFS 0x0041fe90
DWORD g_fileError;
// GLOBAL: COMBATFS 0x0041ffa0
HANDLE g_memoryHeap;

// Application paths, shared text buffers and localized keyboard labels.
// GLOBAL: COMBATFS 0x00420440
char g_applicationHelpPath[MAX_PATH];

// GLOBAL: COMBATFS 0x004208c0
char g_sharedText[MAX_PATH];

// GLOBAL: COMBATFS 0x00420560
char g_profilePath[MAX_PATH];

// GLOBAL: COMBATFS 0x004200e0
char g_executableDirectory[MAX_PATH];

// GLOBAL: COMBATFS 0x004207c0
char g_applicationTitle[256];

// GLOBAL: COMBATFS 0x00420680
char g_installedToDirectory[256];
// GLOBAL: COMBATFS 0x0041ffc0
char g_installedFromDirectory[256];

// GLOBAL: COMBATFS 0x00420320
char g_defaultLanguageFile[MAX_PATH];
// GLOBAL: COMBATFS 0x00420200
char g_languageErrorText[256];

// Reconstructed names. Resource IDs 0x9520..0x9529 and the language resource
// text identify these allocated labels/prefixes; their addresses are verified.
// GLOBAL: COMBATFS 0x00420300
char* g_controlKeyPrefix;
// GLOBAL: COMBATFS 0x004200c0
char* g_shiftKeyPrefix;
// GLOBAL: COMBATFS 0x0041ffa8
char* g_altKeyPrefix;
// GLOBAL: COMBATFS 0x00420428
char* g_numLockKeyName;
// GLOBAL: COMBATFS 0x0041ffac
char* g_numEnterKeyName;
// GLOBAL: COMBATFS 0x004201ec
char* g_numDivideKeyName;
// GLOBAL: COMBATFS 0x004201e4
char* g_pauseKeyName;
// GLOBAL: COMBATFS 0x004207a0
char* g_contextMenuKeyName;
// GLOBAL: COMBATFS 0x004200c4
char* g_rightWindowsKeyName;
// GLOBAL: COMBATFS 0x00420544
char* g_leftWindowsKeyName;
