#ifndef ADVDRV_CONSOLE_H
#define ADVDRV_CONSOLE_H

#include <windows.h>

// Errors of ReportError.
#define PROGRAM_ERROR_STACK_OVERFLOW 0
#define PROGRAM_ERROR_STACK_UNDERFLOW 1
#define PROGRAM_ERROR_PRECISION 2
#define PROGRAM_ERROR_PRINT_TIME 3
#define PROGRAM_ERROR_WAIT_TIME 4
#define PROGRAM_ERROR_NO_KEY_SLOT 5
#define PROGRAM_ERROR_VALUE 6
#define PROGRAM_ERROR_ENDLESS_LOOP 7

extern HANDLE g_console; // Window for PRINT and for errors

void PrintText(char* text); // 0x20615b60
void ReportError(unsigned error); // 0x20615b90

#endif
