#include <ctype.h>
#include <string.h>
#include "checklist/checklist.h"

// Original: MAIN.DLL 0x209315c0
// FUNCTION: MAIN 0x209315c0
static void CopyCharacter(char** source, char** destination)
{
    **destination = **source;
    // Retail expands the C macro isleadbyte, which ctype.h hides from C++.
    if (_pctype[(unsigned char)**destination] & _LEADBYTE) {
        ++*destination;
        ++*source;
        **destination = **source;
    }
    ++*destination;
    ++*source;
}

// Original: MAIN.DLL 0x20931610
// FUNCTION: MAIN 0x20931610
static void TrimBlanks(char* text)
{
    char* source;
    char* destination;

    if (!text)
        return;
    source = text;
    while (*source == ' ' || *source == '\t')
        source = CharNext(source);
    if (!source) {
        *text = '\0';
        return;
    }
    destination = text;
    while (*source)
        CopyCharacter(&source, &destination);
    *destination = '\0';
    destination = CharPrev(text, destination);
    while (*destination == ' ' || *destination == '\t') {
        *destination = '\0';
        destination = CharPrev(text, destination);
    }
}

// Original: MAIN.DLL 0x209316a0
// FUNCTION: MAIN 0x209316a0
char* NextToken(char* text, char* token, unsigned char separator)
{
    char* source;
    char* destination;
    char* end;

    if (!text)
        return 0;
    end = strchr(text, separator);
    if (!end) {
        ImportTable.api.link->string_copy(token, text);
        TrimBlanks(token);
        return 0;
    }
    if (token) {
        source = text;
        destination = token;
        while (source != end)
            CopyCharacter(&source, &destination);
        *destination = '\0';
        TrimBlanks(token);
    }
    return end + 1;
}
