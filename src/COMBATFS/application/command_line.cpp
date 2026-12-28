#include "command_line.h"
#include "memory/memory.h"
#include "resources/strings.h"
#include <stdlib.h>

// Original: COMBATFS.EXE 0x0040a9f0
// FUNCTION: COMBATFS 0x0040a9f0
LONG ReadCommandLineString(const char* name, char* destination, ULONG capacity)
{
    const char* commandLine = GetCommandLineA();
    if (*commandLine) {
        const char* value = FindCommandLineOption(commandLine, name);
        if (value && value[-1] == ':')
            return CopyCommandLineValue(value, destination, capacity);
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040aa30
// FUNCTION: COMBATFS 0x0040aa30
LONG ReadCommandLineInteger(const char* name, int* value)
{
    char text[64];
    LONG result = ReadCommandLineString(name, text, sizeof(text));
    if (result == 0)
        *value = atoi(text);
    return result;
}

// Original: COMBATFS.EXE 0x0040aa70
// FUNCTION: COMBATFS 0x0040aa70
LONG ReadCommandLineDouble(const char* name, double* value)
{
    char text[64];
    LONG result = ReadCommandLineString(name, text, sizeof(text));
    if (result == 0)
        *value = atof(text);
    return result;
}

// Original: COMBATFS.EXE 0x0040aab0
// FUNCTION: COMBATFS 0x0040aab0
ULONG GetCommandLineOptionState(const char* name)
{
    const char* commandLine = GetCommandLineA();
    const char* value = FindCommandLineOption(commandLine, name);
    if (!value)
        return 0;
    if (value[-1] == ' ' || *value == '\0')
        return 1;
    return 2;
}

// Original: COMBATFS.EXE 0x0040aaf0
// FUNCTION: COMBATFS 0x0040aaf0
const char* FindCommandLineOption(const char* commandLine, const char* name)
{
    for (const char* p = commandLine; *p; p = CharNextA(p)) {
        if ((*p == '/' || *p == '-') && p[-1] == ' ') {
            size_t length = StringLength(name);
            if (CompareMemoryBlocks(p + 1, name, length) == 0) {
                char delimiter = p[length + 1];
                if (delimiter == ':' || delimiter == ' ' || delimiter == '\0')
                    return p + length + 2;
            }
        }
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x0040ab70
// FUNCTION: COMBATFS 0x0040ab70
LONG CopyCommandLineValue(const char* value, char* destination, ULONG capacity)
{
    const char* end = value;
    while (*end && ((*end != '/' && *end != '-') || end[-1] != ' '))
        end = CharNextA(end);
    ULONG length = end - value;
    if (length >= capacity)
        return -1;

    FillMemoryBlock(destination, 0, capacity);
    MoveMemoryBlock(destination, value, length);
    const char* text = destination;
    while (*text && *text == ' ')
        text = CharNextA(text);
    CopyString(destination, text);

    // Retail also forms this pointer for an empty value. Callers must provide
    // readable surrounding storage; empty-value behavior is tested with guards.
    char* last = destination + StringLength(destination) - 1;
    while (*last == ' ' && last != destination) {
        *last = '\0';
        last = CharPrevA(destination, last);
    }
    return 0;
}
