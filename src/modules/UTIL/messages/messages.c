#include "module/functions.h"

// Dialog 2 writes the selected button to result.
typedef struct MessageDialog {
    int unknown00;
    int (*initialize)(void* dialog);
    int buttons;
    int result;
    int icon;
    char* text;
} MessageDialog;

static int InitializeMessage(void* dialog);
static char* BuildMessage(const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate);

// GLOBAL: UTIL 0x20aa8260
static char g_space[] = " ";

// GLOBAL: UTIL 0x20aa8264
static char g_newline[] = "\n";

// Original: UTIL.DLL 0x20aa37c0
// FUNCTION: UTIL 0x20aa37c0
int ShowMessage(int buttons, int icon, const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate)
{
    MessageDialog message;

    message.unknown00 = 0;
    message.initialize = InitializeMessage;
    message.buttons = buttons;
    message.icon = icon;
    message.text = BuildMessage(first, second, third, fourth, fifth, separate);
    ImportTable.api.link->dialog_show(2, &message);
    ImportTable.api.link->memory_free((void**)&message.text);
    if ((buttons & 8) && message.result == 8)
        ImportTable.api.link->application_abort();
    return message.result;
}

// Original: UTIL.DLL 0x20aa3850
// FUNCTION: UTIL 0x20aa3850
int ShowProgress(ProgressMessage** progress, int icon, const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate)
{
    ProgressMessage* message;

    ImportTable.api.link->memory_alloc(1, sizeof(*message), (void**)&message, 1);
    *progress = message;
    message->unknown00 = 0;
    message->open = 1;
    message->unknown10[0] = 0;
    message->initialize = InitializeMessage;
    message->icon = icon;
    message->text = BuildMessage(first, second, third, fourth, fifth, separate);
    return ImportTable.api.link->dialog_show_modeless(3, message);
}

// Original: UTIL.DLL 0x20aa38f0
// FUNCTION: UTIL 0x20aa38f0
int CloseProgress(ProgressMessage** progress)
{
    ProgressMessage* message = *progress;

    message->open = 0;
    ImportTable.api.link->dialog_update_modeless();
    ImportTable.api.link->memory_free((void**)&message->text);
    return ImportTable.api.link->memory_free((void**)progress);
}

// Original: UTIL.DLL 0x20aa3930
// FUNCTION: UTIL 0x20aa3930
static int InitializeMessage(void* dialog)
{
    return 0;
}

// Original: UTIL.DLL 0x20aa3940
// FUNCTION: UTIL 0x20aa3940
static char* BuildMessage(const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate)
{
    char* text;
    char buffer[256];

    // Values below 64K are resource IDs. Retail leaves text uninitialized if first is null.
    if (first) {
        if ((unsigned long)first < 0x10000) {
            ImportTable.api.link->resource_string_get((unsigned long)first, buffer, 255);
            ImportTable.api.link->memory_alloc(1,
                ImportTable.api.link->string_length(buffer) + 4, (void**)&text, 0);
            ImportTable.api.link->string_copy(text, buffer);
        } else {
            ImportTable.api.link->memory_alloc(1,
                ImportTable.api.link->string_length((char*)first) + 4, (void**)&text, 0);
            ImportTable.api.link->string_copy(text, (char*)first);
        }
    }

    // Retail adds the separator in the spare space before resizing for each fragment.
    if (second) {
        if (separate)
            ImportTable.api.link->string_concatenate(text, g_newline);
        else
            ImportTable.api.link->string_concatenate(text, g_space);

        if ((unsigned long)second < 0x10000) {
            ImportTable.api.link->resource_string_get((unsigned long)second, buffer, 255);
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length(buffer) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, buffer);
        } else {
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length((char*)second) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, (char*)second);
        }
    }

    if (third) {
        if (separate)
            ImportTable.api.link->string_concatenate(text, g_newline);
        else
            ImportTable.api.link->string_concatenate(text, g_space);

        if ((unsigned long)third < 0x10000) {
            ImportTable.api.link->resource_string_get((unsigned long)third, buffer, 255);
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length(buffer) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, buffer);
        } else {
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length((char*)third) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, (char*)third);
        }
    }

    if (fourth) {
        if (separate)
            ImportTable.api.link->string_concatenate(text, g_newline);
        else
            ImportTable.api.link->string_concatenate(text, g_space);

        if ((unsigned long)fourth < 0x10000) {
            ImportTable.api.link->resource_string_get((unsigned long)fourth, buffer, 255);
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length(buffer) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, buffer);
        } else {
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length((char*)fourth) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, (char*)fourth);
        }
    }

    if (fifth) {
        if (separate)
            ImportTable.api.link->string_concatenate(text, g_newline);
        else
            ImportTable.api.link->string_concatenate(text, g_space);

        if ((unsigned long)fifth < 0x10000) {
            ImportTable.api.link->resource_string_get((unsigned long)fifth, buffer, 255);
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length(buffer) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, buffer);
        } else {
            ImportTable.api.link->memory_realloc(1,
                ImportTable.api.link->string_length((char*)fifth) + ImportTable.api.link->string_length(text) + 4, (void**)&text);
            ImportTable.api.link->string_concatenate(text, (char*)fifth);
        }
    }
    return text;
}
