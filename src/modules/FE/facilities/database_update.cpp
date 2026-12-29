#include "module/assembler.h"
#include "database/database.h"

// Retail is hand-written assembly.
// Original: FE.DLL 0x207355eb
// FUNCTION: FE 0x207355eb
void UpdateDatabase()
{
    EnterCriticalSection(&g_databaseLock);
    BeginSearch();
    LeaveCriticalSection(&g_databaseLock);
}
