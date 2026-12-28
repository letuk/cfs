#ifndef COMBATFS_ARITHMETIC_EXCEPTIONS_H
#define COMBATFS_ARITHMETIC_EXCEPTIONS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

DWORD DecodeExceptionSib(BYTE mode, BYTE scale, BYTE index, BYTE base,
                         EXCEPTION_POINTERS* exception);
LONG RecoverIntegerDivision(EXCEPTION_POINTERS* exception);
LONG MaskFloatingPointException(EXCEPTION_POINTERS* exception);
LONG FilterArithmeticException(EXCEPTION_POINTERS* exception);
typedef int (*GuardedApplicationCallback)();
int RunWithArithmeticRecovery(GuardedApplicationCallback callback);

#ifdef __cplusplus
}
#endif

#endif
