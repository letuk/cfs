#include "file_errors.h"
#include "application/application_state.h"
#include "resources/resources.h"
#include "resources/strings.h"

// Original: COMBATFS.EXE 0x0040c680
// FUNCTION: COMBATFS 0x0040c680
void ReportFatalFileError(UINT message, const char* filename)
{
    char text[1024];
    LoadResourceString(message, text, sizeof(text));
    if (filename) {
        AppendString(text, "\n");
        AppendString(text, filename);
    }
    MessageBoxA(NULL, text, g_applicationTitle, MB_OK);
    ExitProcess(1);
}
