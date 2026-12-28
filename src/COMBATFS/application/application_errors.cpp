#include "application_platform.h"

// Original: COMBATFS.EXE 0x00408cd0 (application errors and module discard)
// Both call sites reach the same empty stdcall entry. Its single DWORD holds
// an error code or a released record address. The original source may have
// used two functions folded by the linker.
// FUNCTION: COMBATFS 0x00408cd0
void ApplicationNotification(DWORD value)
{
}
