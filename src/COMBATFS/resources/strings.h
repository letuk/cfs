#ifndef COMBATFS_STRINGS_H
#define COMBATFS_STRINGS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names. The retail wrappers use x86 stdcall, including those
// forwarding to cdecl CRT routines. Return values are retained in EAX.
char* CopyString(char* destination, const char* source);
char* CopyStringBounded(char* destination, const char* source, size_t count);
char* AppendString(char* destination, const char* source);
char* DuplicateString(const char* text);
unsigned long ShrinkString(char* destination, const char* source, unsigned long capacity);
size_t StringLength(const char* text);
int CompareStrings(const char* first, const char* second);
int CompareStringsIgnoreCase(const char* first, const char* second);
char* RemoveStringCharacter(char* text, char character);
char* NextStringCharacter(const char* text);
char* PreviousStringCharacter(const char* start, const char* current);

#ifdef __cplusplus
}
#endif

#endif
