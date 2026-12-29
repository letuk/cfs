#include "aircraft/aircraft.h"
#include <fs6/mouse_rectangles.h>
#include "aircraft/model_colors.h"
#include "lists/string_list.h"
#include "module/imports.h"

// String resources. The values are those of the English and German versions.
#define IDS_CONFIG 0x2310 // aircraft
#define IDS_SECTION 0x2311 // FltSim
#define IDS_FLIGHT_MODEL 0x2313 // Sim
#define IDS_TEXTURE 0x2314
#define IDS_SOUND 0x2315
#define IDS_PANEL 0x2316
#define IDS_MODEL 0x2317
#define IDS_CHECKLISTS 0x2318
#define IDS_TEXTURE_DIRECTORY 0x2319 // texture
#define IDS_SOUND_DIRECTORY 0x231a // sound
#define IDS_PANEL_DIRECTORY 0x231b // panel
#define IDS_MODEL_DIRECTORY 0x231c // model
#define IDS_ALIAS 0x231d // Alias
#define IDS_TITLE 0x231e // Title
#define IDS_SIM_DIRECTORY 0x9054 // SIM
#define IDS_AIRCRAFT_DIRECTORY 0x9055 // AIRCRAFT
#define IDS_AIRCRAFT_ERROR 0xf540
#define IDS_SIM_ERROR 0xf541
#define IDS_MODEL_ERROR 0xf542
#define IDS_MODEL_FORMAT_ERROR 0xf544

#define MESSAGE_OK 1
#define MESSAGE_ERROR 4

#define CHAIN_NOTIFICATION 20
#define NOTIFY_AIRCRAFT_LOADED 0x60

// Records of .air files
#define AIR_DESCRIPTION 2
#define AIR_DETAILS 3
#define AIR_SIM_MODULE 0x100
#define AIR_CATEGORY 0x105

// MOUSERECT::mouse_flags. MOUSE_KEY passes a virtual key code instead of a position.
#define MOUSE_LEFTSINGLE 0x20000000
#define MOUSE_LEFTDRAG 0x00800000
#define MOUSE_KEY 0x00100000
#define MOUSE_LEFTRELEASE 0x00020000

#define ROTATION_STEP 0x800000 // 360 degrees are 2^32.

typedef struct FINDDATA {
    char filename[MAX_PATH];
    FILETYPE filetype;
    ULONG filesize;
    int file_writable;
} FINDDATA;

// AIRCRAFT_CONTAINER::private_data
typedef struct AircraftData {
    int index; // Number of the section [fltsim.<index>]
    ModelState state;
    ModelLinkage* model;
    int unknown0c;
    char* directory;
} AircraftData;
typedef char CheckAircraftData[sizeof(AircraftData) == 0x14 ? 1 : -1];

typedef struct EntryInfo {
    unsigned key; // Resource with the name of the key
    FILETYPE type; // TYPE_NONE returns the plain value.
    unsigned directory; // Resource with the directory, which the value of the key extends
} EntryInfo;

typedef struct AircraftList {
    unsigned count;
    AircraftInfo* aircraft;
} AircraftList;

// Data of the callbacks for EnumerateAircraft.
typedef struct AircraftSearch {
    AIRCRAFT_CONTAINER* aircraft;
    void* argument; // Title or AircraftList
    unsigned firstCategory;
    unsigned lastCategory;
} AircraftSearch;

// Returns zero to stop.
typedef int (*AircraftCallback)(char* directory, AircraftSearch* search);

void EnumerateAircraft(AircraftCallback callback, AircraftSearch* search, int completeOnly); // 0x206010d0
int IsAircraftComplete(char* directory, int index); // 0x206011f0
void ReadEntry(char* directory, int index, AircraftEntry entry, char* text); // 0x20601320
int OpenMatchingAircraft(char* directory, AircraftSearch* search); // 0x20601700
int AddAircraftToList(char* directory, AircraftSearch* search); // 0x206020d0
int CompareAircraft(void* first, void* second); // 0x206022a0
int ReadAirRecord(char* path, unsigned id, void* buffer, unsigned size); // 0x206022c0
int TouchesBorder(IMAGE* image, unsigned short background); // 0x20602b90
int HandlePreviewMouse(PIXPOINT* point, unsigned long flags); // 0x20602cf0

// GLOBAL: ACONTAIN 0x20605098
EntryInfo g_entries[ENTRY_COUNT] = {
    { IDS_CONFIG, TYPE_CONFIG, 0 },
    { IDS_TITLE, TYPE_NONE, 0 },
    { IDS_FLIGHT_MODEL, TYPE_AIRCRAFT, 0 },
    { IDS_MODEL, TYPE_DIRECTORY, IDS_MODEL_DIRECTORY },
    { IDS_MODEL, TYPE_CONFIG, IDS_MODEL_DIRECTORY },
    { IDS_PANEL, TYPE_DIRECTORY, IDS_PANEL_DIRECTORY },
    { IDS_PANEL, TYPE_CONFIG, IDS_PANEL_DIRECTORY },
    { IDS_SOUND, TYPE_DIRECTORY, IDS_SOUND_DIRECTORY },
    { IDS_SOUND, TYPE_CONFIG, IDS_SOUND_DIRECTORY },
    { IDS_TEXTURE, TYPE_DIRECTORY, IDS_TEXTURE_DIRECTORY },
    { IDS_TEXTURE, TYPE_CONFIG, IDS_TEXTURE_DIRECTORY },
    { IDS_CHECKLISTS, TYPE_CONFIG, 0 },
    { IDS_CONFIG, TYPE_CONFIG, 0 }
};

// GLOBAL: ACONTAIN 0x20605134
int g_rotatePreview = TRUE;

// GLOBAL: ACONTAIN 0x20605138
int g_headingStep = ROTATION_STEP;

// GLOBAL: ACONTAIN 0x20605140
MOUSERECT g_previewMouse[] = {
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x400 }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 0x400 }, CURSOR_CROSSHAIR, 0, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG | MOUSE_LEFTRELEASE, 0, HandlePreviewMouse },
    { MOUSE_RECT_END_PARENT, { 0, 0, 0, 0 }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0x7ffe, 0xff, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 1 }, CURSOR_NONE, 0, MOUSE_KEY, 0, HandlePreviewMouse },
    { MOUSE_RECT_END_PARENT, { 0, 0, 0, 0 }, CURSOR_NONE },
    { MOUSE_RECT_END_PARENT, { 0, 0, 0, 0 }, CURSOR_NONE },
    { MOUSE_RECT_EOL, { 0, 0, 0, 0 }, CURSOR_NONE }
};

// GLOBAL: ACONTAIN 0x20605560
AIRCRAFT_CONTAINER g_preview = { 0 };

// GLOBAL: ACONTAIN 0x20605570
AWIND g_previewWindow = { 0 };

// GLOBAL: ACONTAIN 0x20605630
unsigned long g_previewBackground = 0;

// Restored after the preview. The retail code loads it before the pointer to GLOBAL,
// which needs volatile, as in the preview dialogs of MAIN.DLL.
// GLOBAL: ACONTAIN 0x20605634
volatile unsigned short g_savedBrightness = 0;

// GLOBAL: ACONTAIN 0x20605638
StringNode* g_textureDirectories = NULL;

// GLOBAL: ACONTAIN 0x2060563c
StringNode* g_aircraftDirectories = NULL;

// GLOBAL: ACONTAIN 0x20605640
char* g_previewTitle = NULL;

// GLOBAL: ACONTAIN 0x20605644
int g_approachPreview = 0;

// GLOBAL: ACONTAIN 0x20605648
int g_pitchStep = 0;

// GLOBAL: ACONTAIN 0x2060564c
int g_bankStep = 0;

// Original: ACONTAIN.DLL 0x20601020
// FUNCTION: ACONTAIN 0x20601020
void ModuleInit(void)
{
    CreateStringList(&g_textureDirectories);
    CreateStringList(&g_aircraftDirectories);
}

// Original: ACONTAIN.DLL 0x20601040
// FUNCTION: ACONTAIN 0x20601040
void ModuleDeinit(void)
{
    DestroyStringList(&g_aircraftDirectories);
    DestroyStringList(&g_textureDirectories);
}

// Finds an aircraft by the name of its directory or by its title. Without a title
// it only clears the container.
// Original: ACONTAIN.DLL 0x20601060
// FUNCTION: ACONTAIN 0x20601060
int OpenAircraft(AIRCRAFT_CONTAINER* aircraft, char* title)
{
    AircraftSearch search;

    if (aircraft && !aircraft->private_data) {
        if (title && *title) {
            search.aircraft = aircraft;
            search.argument = title;
            EnumerateAircraft(OpenMatchingAircraft, &search, FALSE);
            return aircraft->private_data != NULL;
        }
        aircraft->visual_model_hdr = NULL;
        aircraft->visual_model_params = NULL;
        aircraft->private_data = NULL;
    }
    return FALSE;
}

// Original: ACONTAIN.DLL 0x206010d0
// FUNCTION: ACONTAIN 0x206010d0
void EnumerateAircraft(AircraftCallback callback, AircraftSearch* search, int completeOnly)
{
    void* find;
    char path[0x100];
    FINDDATA data;
    char directory[0x100];

    path[0] = '\0';
    ImportTable.api.link->resource_string_get(IDS_AIRCRAFT_DIRECTORY, directory, sizeof(directory));
    if (ImportTable.api.link->file_find_open(&find, directory, NULL, TYPE_ALL) == 0) {
        while (ImportTable.api.link->file_find_next(find, &data) == 0) {
            if (data.filetype == TYPE_DIRECTORY) {
                ImportTable.api.link->file_path_make(path, NULL, directory, data.filename);
                if (!completeOnly || IsAircraftComplete(path, 0)) {
                    if (!callback(path, search))
                        break;
                }
            }
        }
        ImportTable.api.link->file_find_close(&find);
    }
}

// Original: ACONTAIN.DLL 0x206011f0
// FUNCTION: ACONTAIN 0x206011f0
int IsAircraftComplete(char* directory, int index)
{
    int found;
    char path[0x100];

    ReadEntry(directory, index, ENTRY_FLIGHT_MODEL, path);
    found = ImportTable.api.link->file_exist(path, g_entries[ENTRY_FLIGHT_MODEL].type) == 0;
    if (found) {
        ReadEntry(directory, index, ENTRY_MODEL_DIRECTORY, path);
        found = ImportTable.api.link->file_exist(path, g_entries[ENTRY_MODEL_DIRECTORY].type) == 0;
        if (found) {
            ReadEntry(directory, index, ENTRY_SOUND_DIRECTORY, path);
            found = ImportTable.api.link->file_exist(path, g_entries[ENTRY_SOUND_DIRECTORY].type) == 0;
            if (found) {
                ReadEntry(directory, index, ENTRY_TEXTURE_DIRECTORY, path);
                found = ImportTable.api.link->file_exist(path, g_entries[ENTRY_TEXTURE_DIRECTORY].type) == 0;
                if (found) {
                    ReadEntry(directory, index, ENTRY_PANEL_DIRECTORY, path);
                    found = ImportTable.api.link->file_exist(path, g_entries[ENTRY_PANEL_DIRECTORY].type) == 0;
                    if (found)
                        return TRUE;
                }
            }
        }
    }
    return FALSE;
}

// Reads an entry of an aircraft. The value of a key such as "model" extends the name
// of the directory, "model=x" selects "model.x". If the configuration file in this
// directory has an alias, the directory of another aircraft takes its place.
// Original: ACONTAIN.DLL 0x20601320
// FUNCTION: ACONTAIN 0x20601320
void ReadEntry(char* directory, int index, AircraftEntry entry, char* text)
{
    char section[0x10];
    char key[0x10];
    char file[0x100];
    char value[0x100];
    char path[0x100];
    EntryInfo* info;

    value[0] = '\0';
    text[0] = '\0';
    if (entry >= ENTRY_COUNT)
        return;
    ImportTable.api.link->resource_string_get(IDS_CONFIG, file, sizeof(file));
    ImportTable.api.link->file_path_make(file, NULL, directory, file);
    if (entry == ENTRY_CONFIG) {
        if (ImportTable.api.link->file_exist(file, TYPE_CONFIG) == 0)
            ImportTable.api.link->string_copy(text, file);
        return;
    }
    info = &g_entries[entry];
    ImportTable.api.link->resource_string_get(IDS_SECTION, section, sizeof(section));
    wsprintf(section, "%s.%d", section, index);
    if (entry == ENTRY_SECTION) {
        ImportTable.api.link->string_copy(text, section);
        return;
    }
    ImportTable.api.link->resource_string_get(info->key, key, sizeof(key));
    ImportTable.api.link->configuration_string_get_private(section, key, value, sizeof(value), file, TYPE_CONFIG);
    if (!info->directory) {
        if (value[0]) {
            if (info->type != TYPE_NONE)
                ImportTable.api.link->file_path_make(text, NULL, directory, value);
            else
                ImportTable.api.link->string_copy(text, value);
        }
        return;
    }
    ImportTable.api.link->resource_string_get(IDS_ALIAS, key, sizeof(key));
    ImportTable.api.link->resource_string_get(info->directory, file, sizeof(file));
    ImportTable.api.link->file_path_make(path, NULL, directory, file);
    if (value[0]) {
        ImportTable.api.link->string_concatenate(path, ".");
        ImportTable.api.link->string_concatenate(path, value);
    }
    ImportTable.api.link->file_path_make(file, NULL, path, file);
    ImportTable.api.link->resource_string_get(IDS_SECTION, section, sizeof(section));
    value[0] = '\0';
    ImportTable.api.link->configuration_string_get_private(section, key, value, sizeof(value), file, TYPE_CONFIG);
    if (value[0]) {
        ImportTable.api.link->resource_string_get(IDS_AIRCRAFT_DIRECTORY, path, sizeof(path));
        ImportTable.api.link->resource_string_get(info->directory, file, sizeof(file));
        ImportTable.api.link->file_path_make(path, NULL, path, value);
        ImportTable.api.link->file_path_make(file, NULL, path, file);
        if (ImportTable.api.link->file_exist(file, TYPE_CONFIG) != 0) {
            ImportTable.api.link->resource_string_get(info->directory, file, sizeof(file));
            ImportTable.api.link->file_path_make(path, NULL, value, NULL);
            ImportTable.api.link->file_path_make(file, NULL, path, file);
            if (ImportTable.api.link->file_exist(file, TYPE_CONFIG) != 0)
                return;
        }
    }
    if (info->type == TYPE_CONFIG)
        ImportTable.api.link->string_copy(text, file);
    else if (info->type == TYPE_DIRECTORY)
        ImportTable.api.link->string_copy(text, path);
}

// Original: ACONTAIN.DLL 0x20601700
// FUNCTION: ACONTAIN 0x20601700
int OpenMatchingAircraft(char* directory, AircraftSearch* search)
{
    char* title = (char*)search->argument;
    char section[0x10];
    char key[0x10];
    char prefix[0x10];
    char file[0x100];
    char value[0x100];
    char name[0x104];
    AircraftData* data;
    int index;

    ImportTable.api.link->resource_string_get(IDS_CONFIG, file, sizeof(file));
    ImportTable.api.link->file_path_make(file, NULL, directory, file);
    if (ImportTable.api.link->file_exist(file, TYPE_CONFIG) != 0)
        return TRUE;
    index = 0;
    ImportTable.api.link->file_path_split(directory, NULL, NULL, name, NULL);
    if (ImportTable.api.link->string_compare_ignore_case(name, title) != 0) {
        ImportTable.api.link->resource_string_get(IDS_SECTION, prefix, sizeof(prefix));
        ImportTable.api.link->resource_string_get(IDS_TITLE, key, sizeof(key));
        for (;; ++index) {
            value[0] = '\0';
            wsprintf(section, "%s.%d", prefix, index);
            if (!ImportTable.api.link->configuration_string_get_private(section, key, value, sizeof(value), file, TYPE_CONFIG))
                return TRUE;
            if (ImportTable.api.link->string_compare_ignore_case(value, title) == 0)
                break;
        }
    }
    if (!IsAircraftComplete(directory, index))
        return TRUE;
    search->aircraft->visual_model_hdr = NULL;
    search->aircraft->visual_model_params = NULL;
    ImportTable.api.link->memory_alloc(1, sizeof(AircraftData), &search->aircraft->private_data, 1);
    data = (AircraftData*)search->aircraft->private_data;
    data->index = index;
    data->state = MODEL_NONE;
    data->model = NULL;
    data->directory = AddString(g_aircraftDirectories, directory);
    return FALSE;
}

// Original: ACONTAIN.DLL 0x20601930
// FUNCTION: ACONTAIN 0x20601930
int CloseAircraft(AIRCRAFT_CONTAINER* aircraft)
{
    AircraftData* data = (AircraftData*)aircraft->private_data;

    if (data) {
        if (data->state != MODEL_NONE)
            UnloadModel(aircraft);
        RemoveString(g_aircraftDirectories, data->directory);
        ImportTable.api.link->memory_free(&aircraft->private_data);
    }
    return TRUE;
}

// Loads the aircraft of the user with its flight model, its visual model and its
// panels. An aircraft that is not found leaves the previous one in use.
// Original: ACONTAIN.DLL 0x20601980
// FUNCTION: ACONTAIN 0x20601980
int LoadUserAircraft(char* requestedTitle)
{
    char title[0x100];
    char previousTitle[0x104];
    char flightModel[0x100];
    char simModule[0x104];
    char simDirectory[0x100];
    AIRCRAFT_CONTAINER* aircraft = &ImportTable.global.state->acc_plane0;

    flightModel[0] = '\0';
    title[0] = '\0';
    previousTitle[0] = '\0';
    simDirectory[0] = '\0';
    simModule[0] = '\0';
    if (aircraft && aircraft->private_data) {
        GetAircraftEntry(aircraft, ENTRY_TITLE, previousTitle, sizeof(previousTitle));
        UnloadUserAircraft();
    }
    ImportTable.api.link->string_copy(title, requestedTitle);
    if (!OpenAircraft(aircraft, title)) {
        title[0] = '\0';
        ImportTable.api.link->configuration_string_get("AIRtoCONTAINER", requestedTitle, title, sizeof(title));
        if (!title[0]) {
            ImportTable.api.link->file_path_split(requestedTitle, NULL, NULL, flightModel, NULL);
            ImportTable.api.link->configuration_string_get("AIRtoCONTAINER", flightModel, title, sizeof(title));
        }
        if (!OpenAircraft(aircraft, title)) {
            ImportTable.utility.link->showMessage(MESSAGE_OK, MESSAGE_ERROR, (char*)IDS_AIRCRAFT_ERROR, requestedTitle, NULL, NULL, NULL, 1);
            if (OpenAircraft(aircraft, previousTitle)) {
                ImportTable.api.link->string_copy(title, previousTitle);
            } else {
                if (previousTitle[0])
                    ImportTable.utility.link->showMessage(MESSAGE_OK, MESSAGE_ERROR, (char*)IDS_AIRCRAFT_ERROR, previousTitle, NULL, NULL, NULL, 1);
                return FALSE;
            }
        }
    }
    GetAircraftEntry(aircraft, ENTRY_FLIGHT_MODEL, flightModel, sizeof(flightModel));
    ReadAirRecord(flightModel, AIR_SIM_MODULE, simModule, sizeof(simModule));
    ImportTable.api.link->resource_string_get(IDS_SIM_DIRECTORY, simDirectory, MAX_PATH);
    ImportTable.api.link->file_path_make(simModule, NULL, simDirectory, simModule);
    if (ImportTable.api.link->module_load((FS6LINK**)&ImportTable.global.state->sim_module_ptr, simModule, TYPE_SIM) != 0) {
        ImportTable.utility.link->showMessage(MESSAGE_OK, MESSAGE_ERROR, (char*)IDS_SIM_ERROR, title, NULL, NULL, NULL, 1);
        return FALSE;
    }
    if (!LoadModel(aircraft, MODEL_NORMAL)) {
        ImportTable.utility.link->showMessage(MESSAGE_OK, MESSAGE_ERROR, (char*)IDS_MODEL_ERROR, title, NULL, NULL, NULL, 1);
        return FALSE;
    }
    ImportTable.panels.link->loadPanels(aircraft);
    ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_AIRCRAFT_LOADED, 0);
    return TRUE;
}

// Original: ACONTAIN.DLL 0x20601c20
// FUNCTION: ACONTAIN 0x20601c20
int UnloadUserAircraft(void)
{
    ImportTable.panels.link->unloadPanels();
    if (ImportTable.global.state->sim_module_ptr) {
        UnloadModel(&ImportTable.global.state->acc_plane0);
        ImportTable.api.link->module_unload((FS6LINK**)&ImportTable.global.state->sim_module_ptr);
    }
    CloseAircraft(&ImportTable.global.state->acc_plane0);
    return TRUE;
}

// Original: ACONTAIN.DLL 0x20601c80
// FUNCTION: ACONTAIN 0x20601c80
int GetAircraftEntry(AIRCRAFT_CONTAINER* aircraft, AircraftEntry entry, char* text, unsigned size)
{
    char value[0x104];
    AircraftData* data;

    if (aircraft) {
        data = (AircraftData*)aircraft->private_data;
        if (data) {
            value[0] = '\0';
            ReadEntry(data->directory, data->index, entry, value);
            if (value[0]) {
                ImportTable.api.link->string_copy_n(text, value, size);
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Original: ACONTAIN.DLL 0x20601d00
// FUNCTION: ACONTAIN 0x20601d00
int LoadModel(AIRCRAFT_CONTAINER* aircraft, ModelState state)
{
    char path[0x100];
    char name[0x100];
    char config[0x104];
    AircraftData* data;
    AIRCRAFT_VISUAL_MODEL_HDR* header;
    char* key;

    if (aircraft) {
        data = (AircraftData*)aircraft->private_data;
        if (data) {
            if (data->state == state)
                return TRUE;
            UnloadModel(aircraft);
            if (GetAircraftEntry(aircraft, ENTRY_MODEL_DIRECTORY, path, 0x100) &&
                GetAircraftEntry(aircraft, ENTRY_MODEL_CONFIG, config, 0x100)) {
                switch (state) {
                case MODEL_NORMAL:
                    key = "NORMAL";
                    break;
                case MODEL_CRASH:
                    key = "CRASH";
                    break;
                default:
                    return FALSE;
                }
                name[0] = '\0';
                ImportTable.api.link->configuration_string_get_private("models", key, name, sizeof(name), config, TYPE_CONFIG);
                ImportTable.api.link->file_path_make(path, NULL, path, name);
                ImportTable.api.link->module_load((FS6LINK**)&data->model, path, TYPE_MODEL);
                if (data->model) {
                    data->model->load(aircraft);
                    header = aircraft->visual_model_hdr;
                    if (header->size == sizeof(AIRCRAFT_VISUAL_MODEL_HDR) &&
                        ((header->id[0] == 'F' && header->id[1] == 'S' && header->id[2] == 'I' && header->id[3] == 'M') ||
                        (header->id[0] == 'A' && header->id[1] == 'A' && header->id[2] == 'F' && header->id[3] == '5') ||
                        (header->id[0] == 'C' && header->id[1] == 'B' && header->id[2] == 'F' && header->id[3] == 'S'))) {
                        if (header->parameterSize) {
                            ImportTable.api.link->memory_alloc(1, header->parameterSize, (void**)&aircraft->visual_model_params, 1);
                            aircraft->visual_model_params->size = aircraft->visual_model_hdr->parameterSize;
                            LoadColors(aircraft);
                            if (GetAircraftEntry(aircraft, ENTRY_TEXTURE_DIRECTORY, path, 0x100))
                                aircraft->visual_model_params->textureDirectory = AddString(g_textureDirectories, path);
                            aircraft->visual_model_params->texture = ImportTable.global.state->aircraft_texture;
                        }
                        data->model->initialize(aircraft->visual_model_params);
                        data->state = state;
                        return TRUE;
                    }
                    ImportTable.utility.link->showMessage(MESSAGE_OK, MESSAGE_ERROR, (char*)IDS_MODEL_FORMAT_ERROR, path, NULL, NULL, NULL, 0);
                    aircraft->visual_model_hdr = NULL;
                    ImportTable.api.link->module_unload((FS6LINK**)&data->model);
                }
            }
        }
    }
    return FALSE;
}

// Original: ACONTAIN.DLL 0x20601f40
// FUNCTION: ACONTAIN 0x20601f40
int UnloadModel(AIRCRAFT_CONTAINER* aircraft)
{
    AircraftData* data;

    if (aircraft) {
        data = (AircraftData*)aircraft->private_data;
        if (data && data->model) {
            ImportTable.graphics3d.link->releaseTextures();
            data->model->unload();
            ImportTable.api.link->module_unload((FS6LINK**)&data->model);
            if (aircraft->visual_model_params) {
                RemoveString(g_textureDirectories, aircraft->visual_model_params->textureDirectory);
                ImportTable.api.link->memory_free((void**)&aircraft->visual_model_params);
            }
            aircraft->visual_model_hdr = NULL;
            data->state = MODEL_NONE;
            return TRUE;
        }
    }
    return FALSE;
}

// Original: ACONTAIN.DLL 0x20601fc0
// FUNCTION: ACONTAIN 0x20601fc0
ModelState GetModelState(AIRCRAFT_CONTAINER* aircraft)
{
    if (aircraft && aircraft->private_data)
        return ((AircraftData*)aircraft->private_data)->state;
    return MODEL_NONE;
}

// Original: ACONTAIN.DLL 0x20601fe0
// FUNCTION: ACONTAIN 0x20601fe0
void* GetModelDrawing(AIRCRAFT_CONTAINER* aircraft)
{
    if (aircraft && aircraft->private_data && aircraft->visual_model_hdr)
        return aircraft->visual_model_hdr->drawing;
    return NULL;
}

// Allocates a list of the aircraft within a range of categories, sorted by title.
// Original: ACONTAIN.DLL 0x20602000
// FUNCTION: ACONTAIN 0x20602000
int ListAircraft(unsigned* count, AircraftInfo** aircraft, unsigned firstCategory, unsigned lastCategory)
{
    AircraftList list;
    AircraftSearch search;

    list.count = 0;
    ImportTable.api.link->memory_alloc(1, 0, (void**)&list.aircraft, 0);
    search.aircraft = NULL;
    search.argument = &list;
    search.firstCategory = firstCategory;
    search.lastCategory = lastCategory;
    EnumerateAircraft(AddAircraftToList, &search, TRUE);
    if (!list.count) {
        *count = 0;
        *aircraft = NULL;
        ImportTable.api.link->memory_free((void**)&list.aircraft);
        return FALSE;
    }
    ImportTable.api.link->memory_sort(list.aircraft, list.count, sizeof(AircraftInfo), CompareAircraft);
    *count = list.count;
    *aircraft = list.aircraft;
    return TRUE;
}

// Adds the variations of an aircraft whose category is wanted.
// Original: ACONTAIN.DLL 0x206020d0
// FUNCTION: ACONTAIN 0x206020d0
int AddAircraftToList(char* directory, AircraftSearch* search)
{
    AircraftList* list = (AircraftList*)search->argument;
    int index = 0;
    int accepted;
    char title[0x104];
    char flightModel[0x100];
    AircraftInfo* info;

    ReadEntry(directory, 0, ENTRY_TITLE, title);
    while (title[0]) {
        ++list->count;
        ImportTable.api.link->memory_realloc(1, list->count * sizeof(AircraftInfo), (void**)&list->aircraft);
        info = &list->aircraft[list->count - 1];
        info->title[0] = '\0';
        info->description[0] = '\0';
        info->details[0] = '\0';
        info->flightModel[0] = '\0';
        info->category = 0;
        info->unknowna04 = 0;
        accepted = FALSE;
        while (!accepted && title[0]) {
            ImportTable.api.link->string_copy(info->title, title);
            ReadEntry(directory, index, ENTRY_FLIGHT_MODEL, flightModel);
            ReadAirRecord(flightModel, AIR_DESCRIPTION, info->description, sizeof(info->description));
            ReadAirRecord(flightModel, AIR_DETAILS, info->details, sizeof(info->details));
            ReadAirRecord(flightModel, AIR_CATEGORY, &info->category, sizeof(info->category));
            ImportTable.api.link->string_copy(info->flightModel, flightModel);
            if (info->category >= search->firstCategory && info->category <= search->lastCategory)
                accepted = TRUE;
            ++index;
            ReadEntry(directory, index, ENTRY_TITLE, title);
        }
        if (!accepted)
            --list->count;
    }
    return TRUE;
}

// Original: ACONTAIN.DLL 0x206022a0
// FUNCTION: ACONTAIN 0x206022a0
int CompareAircraft(void* first, void* second)
{
    return ImportTable.api.link->string_compare(((AircraftInfo*)first)->title, ((AircraftInfo*)second)->title);
}

// Reads a record of an .air file. Each record starts with its ID and its size. A
// longer record is cut one byte below the size of the buffer.
// Original: ACONTAIN.DLL 0x206022c0
// FUNCTION: ACONTAIN 0x206022c0
int ReadAirRecord(char* path, unsigned id, void* buffer, unsigned size)
{
    AFILE* file;
    unsigned long recordSize;
    unsigned long recordId;
    unsigned long bytesRead;
    int result = FALSE;

    if (ImportTable.api.link->file_open(&file, path, TYPE_AIRCRAFT, OPEN_READ) != 0)
        return FALSE;
    ImportTable.api.link->file_read(file, &recordId, sizeof(recordId), &bytesRead);
    while (bytesRead == sizeof(recordId)) {
        ImportTable.api.link->file_read(file, &recordSize, sizeof(recordSize), &bytesRead);
        if (bytesRead != sizeof(recordSize))
            break;
        if (recordId == id) {
            if (recordSize < size) {
                ImportTable.api.link->file_read(file, buffer, recordSize, &bytesRead);
                if (bytesRead == recordSize)
                    result = TRUE;
                else
                    ImportTable.api.link->memory_set(buffer, 0, recordSize);
            } else {
                ImportTable.api.link->memory_set(buffer, 0, size);
                ImportTable.api.link->file_read(file, buffer, size - 1, &bytesRead);
                if (bytesRead == size - 1)
                    result = TRUE;
                else
                    ImportTable.api.link->memory_set(buffer, 0, size);
            }
            break;
        }
        if (ImportTable.api.link->file_position_set(file, recordSize, POSITION_CURRENT) != 0)
            break;
        ImportTable.api.link->file_read(file, &recordId, sizeof(recordId), &bytesRead);
    }
    ImportTable.api.link->file_close(file);
    return result;
}

// Shows an aircraft in a control of a dialog. PREVIEW_UPDATE draws one frame and
// moves the aircraft away until it fits into the window.
// Original: ACONTAIN.DLL 0x20602450
// FUNCTION: ACONTAIN 0x20602450
int ControlPreview(PreviewAction action, char* title, HWND window)
{
    ROTMTRX matrix;
    unsigned short background;

    switch (action) {
    case PREVIEW_UPDATE:
        ImportTable.global.state->pcurrent_awind = &g_previewWindow;
        ImportTable.global.state->pcurrent_viewblock = g_previewWindow.viewblock;
        ImportTable.global.state->gear_smoke = 0;
        ImportTable.global.state->light_source_x = 0x24540000;
        ImportTable.global.state->light_source_y = 0xb1e00000;
        ImportTable.global.state->light_source_z = 0x24540000;
        ImportTable.api.link->memory_copy(&ImportTable.global.state->visual_time.lla, &g_previewWindow.viewblock->eye_location, sizeof(LATLONALT));
        ImportTable.api.link->memory_copy(&ImportTable.global.state->visual_time.pbh, &g_previewWindow.viewblock->eye_direction, sizeof(PBH32));
        ImportTable.windows.link->createRotation(0, 0, 0, &matrix);
        ImportTable.global.state->zoom_view = 0x80;
        ImportTable.global.state->xfrm_zoom_f = 0x7fff;
        ImportTable.global.state->xfrm_zoom_c = 3;
        ImportTable.global.state->shadow_draw_enable = 0;
        ImportTable.windows.link->scaleRotation(&matrix);
        ImportTable.graphics3d.link->setViewMatrix(&matrix);
        if (title != g_previewTitle) {
            UnloadModel(&g_preview);
            g_previewTitle = title;
            CloseAircraft(&g_preview);
            OpenAircraft(&g_preview, title);
            if (!LoadModel(&g_preview, MODEL_NORMAL))
                break;
            if (g_preview.visual_model_hdr->updateParameters) {
                // The model takes its parameters from the state of the user's aircraft.
                unsigned long spoilers = ImportTable.global.state->spoilers_left_pos;
                unsigned long leftFlaps = ImportTable.global.state->flaps_left_pos;
                unsigned long rightFlaps = ImportTable.global.state->flaps_right_pos;
                unsigned long gear1 = ImportTable.global.state->gear_pos1;
                unsigned long gear2 = ImportTable.global.state->gear_pos2;
                unsigned long gear3 = ImportTable.global.state->gear_pos3;
                short elevator = ImportTable.global.state->elev_pos;
                short aileron = ImportTable.global.state->ailer_pos;
                short rudder = ImportTable.global.state->rudder_pos;
                unsigned short engineSpeed = ImportTable.global.state->eng1.n2_rpm;
                unsigned long options = ImportTable.global.state->gen_model;
                LATLONALTPBH position = ImportTable.global.state->plane0time.llapbh;
                LATLONALT visualPosition = ImportTable.global.state->visual_time.lla;

                ImportTable.global.state->spoilers_left_pos = 0;
                ImportTable.global.state->flaps_left_pos = 0;
                ImportTable.global.state->flaps_right_pos = 0;
                ImportTable.global.state->gear_pos1 = 0x3fff;
                ImportTable.global.state->gear_pos2 = 0x3fff;
                ImportTable.global.state->gear_pos3 = 0x3fff;
                ImportTable.global.state->elev_pos = 0;
                ImportTable.global.state->ailer_pos = 0;
                ImportTable.global.state->rudder_pos = 0;
                ImportTable.global.state->eng1.n2_rpm = 0;
                ImportTable.global.state->gen_model = 0x8002;
                ImportTable.api.link->memory_set(&ImportTable.global.state->plane0time.llapbh, 0, sizeof(LATLONALTPBH));
                ImportTable.api.link->memory_set(&ImportTable.global.state->visual_time.lla, 0, sizeof(LATLONALT));
                g_preview.visual_model_hdr->updateParameters(g_preview.visual_model_params);
                ImportTable.global.state->spoilers_left_pos = spoilers;
                ImportTable.global.state->flaps_left_pos = leftFlaps;
                ImportTable.global.state->flaps_right_pos = rightFlaps;
                ImportTable.global.state->gear_pos1 = gear1;
                ImportTable.global.state->gear_pos2 = gear2;
                ImportTable.global.state->gear_pos3 = gear3;
                ImportTable.global.state->elev_pos = elevator;
                ImportTable.global.state->ailer_pos = aileron;
                ImportTable.global.state->rudder_pos = rudder;
                ImportTable.global.state->eng1.n2_rpm = engineSpeed;
                ImportTable.global.state->gen_model = options;
                ImportTable.global.state->plane0time.llapbh = position;
                ImportTable.global.state->visual_time.lla = visualPosition;
            }
            g_preview.visual_model_params->position.lat.i = 32;
            g_preview.visual_model_params->options = 0x8002;
        }
        if (GetModelState(&g_preview) != MODEL_NORMAL)
            break;
        if (g_rotatePreview) {
            g_preview.visual_model_params->direction.heading += g_headingStep;
            g_preview.visual_model_params->direction.pitch += g_pitchStep;
            g_preview.visual_model_params->direction.bank += g_bankStep;
        }
        ImportTable.graphics2d.link->beginDrawing(&g_previewWindow);
        ImportTable.global.state->scolor_var = g_previewBackground;
        ImportTable.graphics2d.link->fillRectangle(&g_previewWindow.offscreen, 0, 0,
            g_previewWindow.offscreen.dim.x, g_previewWindow.offscreen.dim.y);
        background = *(unsigned short*)g_previewWindow.offscreen.image;
        ImportTable.graphics3d.link->drawObject(g_preview.visual_model_hdr->drawing, g_preview.visual_model_params);
        if (TouchesBorder(&g_previewWindow.offscreen, background)) {
            if (g_preview.visual_model_hdr->radius < 10)
                g_preview.visual_model_params->position.lat.i += 3;
            else
                g_preview.visual_model_params->position.lat.i += 30;
        } else if (g_approachPreview) {
            if (g_preview.visual_model_hdr->radius < 10)
                g_preview.visual_model_params->position.lat.i -= 3;
            else
                g_preview.visual_model_params->position.lat.i -= 30;
        }
        ImportTable.graphics2d.link->endDrawing(&g_previewWindow);
        ImportTable.api.link->app_window_update(&g_previewWindow);
        return 0;

    case PREVIEW_CLOSE:
        ImportTable.api.link->mouse_sense_unregister(&g_previewWindow, g_previewMouse);
        ImportTable.api.link->app_window_dialog_close(&g_previewWindow);
        ImportTable.api.link->memory_free((void**)&g_previewWindow.viewblock);
        g_previewTitle = NULL;
        CloseAircraft(&g_preview);
        ImportTable.global.state->brightness = g_savedBrightness;
        ImportTable.graphics2d.link->updateBrightness();
        return 0;

    case PREVIEW_OPEN:
        {
            HDC dc;
            HBRUSH brush;
            LOGBRUSH brushInfo;

            g_savedBrightness = ImportTable.global.state->brightness;
            ImportTable.global.state->brightness = 0xffff;
            ImportTable.graphics2d.link->updateBrightness();
            ImportTable.graphics2d.link->updatePalette();
            g_rotatePreview = TRUE;
            g_pitchStep = 0;
            g_headingStep = ROTATION_STEP;
            g_bankStep = 0;
            ImportTable.api.link->memory_set(&g_previewWindow, 0, sizeof(g_previewWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_previewWindow.viewblock, 1);
            g_previewWindow.window_type = WINDOW_TYPE_VIEW;
            if (ImportTable.api.link->app_window_dialog_open(window, &g_previewWindow) != 0)
                return -1;
            g_previewWindow.viewblock->size_x = g_previewWindow.offscreen.dim.x / 2;
            g_previewWindow.viewblock->size_y = 1 - g_previewWindow.offscreen.dim.y / 2;
            g_previewWindow.viewblock->bias_x = g_previewWindow.offscreen.dim.x / 2;
            g_previewWindow.viewblock->bias_y = g_previewWindow.offscreen.dim.y / 2;
            g_previewTitle = NULL;
            OpenAircraft(&g_preview, NULL);
            ImportTable.graphics2d.link->selectImage(&g_previewWindow, &g_previewWindow.offscreen);
            ImportTable.api.link->mouse_sense_register(&g_previewWindow, g_previewMouse, 0, 0);
            dc = GetDC(window);
            brush = (HBRUSH)SendMessage(GetParent(window), WM_CTLCOLORSTATIC, (WPARAM)dc, (LPARAM)window);
            ReleaseDC(window, dc);
            GetObject(brush, sizeof(brushInfo), &brushInfo);
            // Color code of the scenery language: red, 0xbf, green and blue.
            g_previewBackground = (GetBValue(brushInfo.lbColor) << 24) | (GetGValue(brushInfo.lbColor) << 16) |
                0xbf00 | GetRValue(brushInfo.lbColor);
        }
        break;
    }
    return 0;
}

// Tells whether the drawing reaches the border, two pixels away from the edge.
// Original: ACONTAIN.DLL 0x20602b90
// FUNCTION: ACONTAIN 0x20602b90
int TouchesBorder(IMAGE* image, unsigned short background)
{
    int right = image->dim.x - 2;
    int bottom = image->dim.y - 2;
    int x, y;

    if (image->format == IMG_8_BIT_INDEXED) {
        for (x = 2; x < right; ++x) {
            if (image->image[2 * image->pitch + x] != (unsigned char)background)
                return TRUE;
            if (image->image[(bottom - 1) * image->pitch + x] != (unsigned char)background)
                return TRUE;
        }
        for (y = 2; y < bottom; ++y) {
            if (image->image[y * image->pitch + 2] != (unsigned char)background)
                return TRUE;
            if (image->image[y * image->pitch + right - 1] != (unsigned char)background)
                return TRUE;
        }
    } else {
        unsigned short* pixels = (unsigned short*)image->image;

        for (x = 2; x < right; ++x) {
            if (pixels[2 * image->pitch / 2 + x] != background)
                return TRUE;
            if (pixels[(bottom - 1) * image->pitch / 2 + x] != background)
                return TRUE;
        }
        for (y = 2; y < bottom; ++y) {
            if (pixels[y * image->pitch / 2 + 2] != background)
                return TRUE;
            if (pixels[y * image->pitch / 2 + right - 1] != background)
                return TRUE;
        }
    }
    return FALSE;
}

// Turns the aircraft of the preview with the mouse or changes its rotation by keys.
// Original: ACONTAIN.DLL 0x20602cf0
// FUNCTION: ACONTAIN 0x20602cf0
int HandlePreviewMouse(PIXPOINT* point, unsigned long flags)
{
    switch (flags) {
    case MOUSE_LEFTSINGLE:
        g_rotatePreview = FALSE;
        break;
    case MOUSE_LEFTRELEASE:
        g_rotatePreview = TRUE;
        break;
    case MOUSE_LEFTDRAG:
        g_preview.visual_model_params->direction.heading =
            (unsigned long)((double)point->x / g_previewWindow.blit_size.x * 4294967295.0);
        g_preview.visual_model_params->direction.pitch = 0x80000000 -
            (unsigned long)((double)point->y / g_previewWindow.blit_size.y * -4294967295.0);
        break;
    case MOUSE_KEY:
        switch (*(int*)point) {
        case VK_LEFT:
        case VK_END:
        case VK_NUMPAD1:
        case VK_NUMPAD4:
            g_headingStep -= ROTATION_STEP;
            break;
        case VK_RIGHT:
        case VK_NEXT:
        case VK_NUMPAD3:
        case VK_NUMPAD6:
            g_headingStep += ROTATION_STEP;
            break;
        case VK_UP:
        case VK_NUMPAD8:
        case VK_F5:
            g_pitchStep += ROTATION_STEP;
            break;
        case VK_DOWN:
        case VK_NUMPAD2:
        case VK_F8:
            g_pitchStep -= ROTATION_STEP;
            break;
        case VK_PRIOR:
        case VK_NUMPAD9:
            g_bankStep -= ROTATION_STEP;
            break;
        case VK_HOME:
        case VK_NUMPAD7:
            g_bankStep += ROTATION_STEP;
            break;
        case VK_CLEAR:
        case VK_NUMPAD5:
            g_bankStep = g_pitchStep = g_headingStep = 0;
            break;
        case VK_SPACE:
        case VK_INSERT:
        case VK_NUMPAD0:
            g_preview.visual_model_params->direction.heading = 0;
            g_preview.visual_model_params->direction.pitch = 0;
            g_preview.visual_model_params->direction.bank = 0;
            break;
        case VK_DELETE:
        case VK_DECIMAL:
            g_approachPreview = !g_approachPreview;
            break;
        }
        break;
    }
    return 1;
}

// Original: ACONTAIN.DLL 0x20602f70
// FUNCTION: ACONTAIN 0x20602f70
int QueueAircraft(AIRCRAFT_CONTAINER* aircraft)
{
    if (aircraft && aircraft->private_data && ((AircraftData*)aircraft->private_data)->state)
        return ImportTable.graphics3d.link->queueObject(aircraft->visual_model_hdr->drawing, aircraft->visual_model_params);
    return 0;
}

// Original: ACONTAIN.DLL 0x20602fa0
// FUNCTION: ACONTAIN 0x20602fa0
int DrawAircraft(AIRCRAFT_CONTAINER* aircraft)
{
    if (aircraft && aircraft->private_data && ((AircraftData*)aircraft->private_data)->state) {
        ImportTable.graphics3d.link->drawObject(aircraft->visual_model_hdr->drawing, aircraft->visual_model_params);
        return TRUE;
    }
    return FALSE;
}

// Original: ACONTAIN.DLL 0x20602fe0
// FUNCTION: ACONTAIN 0x20602fe0
int CopyAircraft(AIRCRAFT_CONTAINER* source, AIRCRAFT_CONTAINER* target)
{
    AircraftData* sourceData;
    AircraftData* data;

    target->visual_model_hdr = source->visual_model_hdr;
    ImportTable.api.link->memory_alloc(1, sizeof(AircraftData), &target->private_data, 1);
    data = (AircraftData*)target->private_data;
    sourceData = (AircraftData*)source->private_data;
    if (data) {
        *data = *sourceData;
        data->directory = AddString(g_aircraftDirectories, sourceData->directory);
        ImportTable.api.link->memory_alloc(1, source->visual_model_hdr->parameterSize, (void**)&target->visual_model_params, 1);
        if (target->visual_model_params) {
            *target->visual_model_params = *source->visual_model_params;
            target->visual_model_params->textureDirectory = AddString(g_textureDirectories, source->visual_model_params->textureDirectory);
            ImportTable.api.link->module_ref_count_increment((FS6LINK**)&data->model);
            return 0;
        }
    }
    return -1;
}
