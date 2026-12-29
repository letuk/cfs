#include "dialogs/adventure_dialogs.h"
#include "adventure/adventure.h"
#include "adventure/program.h"
#include "module/imports.h"

#define IDS_ADVENTURE_DIRECTORY 0x9009
#define IDS_LESSON_DIRECTORY 0x900b

// Dialogs with a list of adventures
#define IDD_LESSON 0x1106
#define IDD_ADVENTURE 0x1108
#define IDD_ADVENTURE_AT_START 0x1119

typedef struct AdventureSelection {
    int accepted;
    int unknown04;
    unsigned count;
    int selected; // -1 without a selection
    FoundFlight* adventures;
} AdventureSelection;

typedef struct LessonSelection {
    int accepted;
    int unknown04;
    unsigned count;
    int selected; // -1 without a selection
    FoundFlight* lessons;
    int remembered;
    int unknown18;
} LessonSelection;

int ShowAdventureDialog(int dialog, FILETYPE type);
int ReadDescription(char* path, char* description);
int ReadTitle(char* path, char* title);

// GLOBAL: ADVDRV 0x2061ba2c
FILETYPE g_listedType = TYPE_NONE;

// Original: ADVDRV.DLL 0x20615bf0
// FUNCTION: ADVDRV 0x20615bf0
int ListAdventures(FILETYPE type, unsigned* count, FoundFlight** adventures)
{
    g_listedType = type;
    return ImportTable.utility.link->findFlights(type == TYPE_LESSON ? IDS_LESSON_DIRECTORY : IDS_ADVENTURE_DIRECTORY,
        0, type, count, adventures, ReadTitle, ReadDescription, 0, 2);
}

// Original: ADVDRV.DLL 0x20615c40
// FUNCTION: ADVDRV 0x20615c40
int SelectAdventure(void)
{
    return ShowAdventureDialog(IDD_ADVENTURE, TYPE_ADVENTURE);
}

// Original: ADVDRV.DLL 0x20615c50
// FUNCTION: ADVDRV 0x20615c50
int SelectAdventureAtStart(void)
{
    return ShowAdventureDialog(IDD_ADVENTURE_AT_START, TYPE_ADVENTURE);
}

// Original: ADVDRV.DLL 0x20615c60
// FUNCTION: ADVDRV 0x20615c60
int SelectLesson(void)
{
    LessonSelection selection;

    ListAdventures(TYPE_LESSON, &selection.count, &selection.lessons);
    selection.remembered = g_selectedLesson;
    ImportTable.api.link->dialog_show(IDD_LESSON, &selection);
    if (selection.accepted && selection.selected != -1) {
        StopAdventure();
        g_selectedLesson = selection.remembered;
        LoadAdventure(selection.lessons[selection.selected].path, g_listedType);
    }
    ImportTable.api.link->memory_free((void**)&selection.lessons);
    return selection.accepted;
}

// Original: ADVDRV.DLL 0x20615d00
// FUNCTION: ADVDRV 0x20615d00
int ShowAdventureDialog(int dialog, FILETYPE type)
{
    AdventureSelection selection;

    ListAdventures(type, &selection.count, &selection.adventures);
    selection.selected = 0;
    ImportTable.api.link->dialog_show(dialog, &selection);
    if (selection.accepted && selection.selected != -1) {
        StopAdventure();
        g_selectedLesson = 0;
        LoadAdventure(selection.adventures[selection.selected].path, type);
    }
    ImportTable.api.link->memory_free((void**)&selection.adventures);
    return selection.accepted;
}

// Original: ADVDRV.DLL 0x20615da0
// FUNCTION: ADVDRV 0x20615da0
int ReadDescription(char* path, char* description)
{
    AFILE* file;
    AdventureHeader header;

    *description = '\0';
    if (ImportTable.api.link->file_open(&file, path, g_listedType, 0) != -1) {
        if (!ReadHeader(file, &header))
            ImportTable.api.link->string_copy(description, header.description);
        ImportTable.api.link->file_close(file);
        return TRUE;
    }
    return FALSE;
}

// Original: ADVDRV.DLL 0x20615e30
// FUNCTION: ADVDRV 0x20615e30
int ReadTitle(char* path, char* title)
{
    AFILE* file;
    AdventureHeader header;

    *title = '\0';
    if (ImportTable.api.link->file_open(&file, path, g_listedType, 0) != -1) {
        if (!ReadHeader(file, &header))
            ImportTable.api.link->string_copy(title, header.title);
        ImportTable.api.link->file_close(file);
        return TRUE;
    }
    return FALSE;
}
