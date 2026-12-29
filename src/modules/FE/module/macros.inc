; Macros of FE.DLL on top of the shared call macros. Names are reconstructions.

INCLUDE fs6\module_calls.inc

CALL_UTILITY MACRO member, arguments:VARARG
    CALL_MODULE utilities, UtilityLinkage, member, arguments
ENDM

LOCK_DATABASE MACRO
    pushad
    CALL_ALIGNED EnterCriticalSection, OFFSET g_databaseLock
    popad
ENDM

UNLOCK_DATABASE MACRO
    pushad
    CALL_ALIGNED LeaveCriticalSection, OFFSET g_databaseLock
    popad
ENDM
