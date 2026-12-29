#include "tool/layout_tool.h"
#include "dialogs/layout_dialogs.h"
#include "export/scenery_source.h"
#include "module/constants.h"
#include "scenery/object_templates.h"

#include <math.h>

enum {
    CHAIN_COMMAND = 11,
    CHAIN_DISPLAY = 14,
    CHAIN_DRAW_OBJECT = 16,
    CHAIN_NOTIFICATION = 20,
    NOTIFY_STARTUP = 0x36,
    MENU_WORLD = 0x1003,
    MENU_LAYOUT_TOOL = 0x130b,
    EVENT_SLEW_OFF = 0x100c2,
    EVENT_SLEW_ON = 0x100c3,
    WINDOW_UNDOCKED = 0x40000000
};

// GLOBAL: BGL_EDIT 0x206ab0c8
unsigned g_selectedObject = NO_OBJECT;
// GLOBAL: BGL_EDIT 0x206ab0cc
int g_runwayLength = 5000;
// GLOBAL: BGL_EDIT 0x206ab0d0
int g_runwayWidth = 100;
// GLOBAL: BGL_EDIT 0x206ab0d4
int g_runwayType = 1;
// GLOBAL: BGL_EDIT 0x206ab0d8
unsigned short g_buildingType = 1;
// GLOBAL: BGL_EDIT 0x206ab0dc
int g_buildingLength = 20;
// GLOBAL: BGL_EDIT 0x206ab0e0
int g_buildingWidth = 10;
// GLOBAL: BGL_EDIT 0x206ab0e4
int g_lowerHeight = 10;
// GLOBAL: BGL_EDIT 0x206ab0e8
int g_middleHeight = 30;
// GLOBAL: BGL_EDIT 0x206ab0ec
int g_topHeight = 5;
// GLOBAL: BGL_EDIT 0x206ab0f0
int g_bottomWidthRepeat = 0x100;
// GLOBAL: BGL_EDIT 0x206ab0f4
int g_bottomLengthRepeat = 0x200;
// GLOBAL: BGL_EDIT 0x206ab0f8
int g_middleWidthRepeat = 0x100;
// GLOBAL: BGL_EDIT 0x206ab0fc
int g_middleHeightRepeat = 0x300;
// GLOBAL: BGL_EDIT 0x206ab100
int g_middleLengthRepeat = 0x200;
// GLOBAL: BGL_EDIT 0x206ab104
int g_topWidthRepeat = 0x100;
// GLOBAL: BGL_EDIT 0x206ab108
int g_topLengthRepeat = 0x200;
// GLOBAL: BGL_EDIT 0x206ab10c
int g_confirmAdd = 1;
// GLOBAL: BGL_EDIT 0x206ab110
int g_confirmDelete = 1;
// GLOBAL: BGL_EDIT 0x206ab118
char g_configurationSection[] = "LAYOUT_TOOL";
// GLOBAL: BGL_EDIT 0x206ae340
int g_initialized = 0;
// GLOBAL: BGL_EDIT 0x206ae344
int g_editing = 0;
// GLOBAL: BGL_EDIT 0x206ae348
char g_groupFile[0x104] = { 0 };
// GLOBAL: BGL_EDIT 0x206ae450
char g_sceneryFile[0x104] = { 0 };
// GLOBAL: BGL_EDIT 0x206ae554
int g_density = 0;
// GLOBAL: BGL_EDIT 0x206ae558
GUID g_objectId = { 0 };
// GLOBAL: BGL_EDIT 0x206ae568
int g_objectKind = 0;
// GLOBAL: BGL_EDIT 0x206ae56c
int g_tripleSize = 0;
// GLOBAL: BGL_EDIT 0x206ae570
unsigned short g_bottomTexture = 0;
// GLOBAL: BGL_EDIT 0x206ae574
unsigned short g_windowTexture = 0;
// GLOBAL: BGL_EDIT 0x206ae578
unsigned short g_topTexture = 0;
// GLOBAL: BGL_EDIT 0x206ae57c
unsigned short g_roofTexture = 0;
// GLOBAL: BGL_EDIT 0x206ae580
int g_sceneryChanged = 0;
// GLOBAL: BGL_EDIT 0x206ae584
int g_waitForMove = 0;
// GLOBAL: BGL_EDIT 0x206ae588
int g_startWithLastFile = 0;
// GLOBAL: BGL_EDIT 0x206ae590
int g_categories[30] = { 0 };
// GLOBAL: BGL_EDIT 0x206ae608
HINSTANCE g_module = NULL;
// GLOBAL: BGL_EDIT 0x206ae60c
HWND g_addDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae610
HWND g_runwayDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae614
HWND g_buildingDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae618
HWND g_placedObjectsDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae61c
HWND g_editObjectDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae620
HWND g_groupDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae624
HWND g_optionsDialog = NULL;
// GLOBAL: BGL_EDIT 0x206ae628
int g_categoryCount = 0;
// GLOBAL: BGL_EDIT 0x206ae62c
HWND g_headingDialog = NULL;

// Original: BGL_EDIT.DLL 0x206a1020
// FUNCTION: BGL_EDIT 0x206a1020
void ModuleInit(void)
{
    ImportTable.api.link->resource_file_register_self(&Linkage.header, (void**)&g_module);
    InitLayoutTool();
}

// Original: BGL_EDIT.DLL 0x206a1040
// FUNCTION: BGL_EDIT 0x206a1040
void ModuleDeinit(void)
{
    if (g_module)
        ImportTable.api.link->resource_file_unregister(g_module);
    CloseLayoutTool();
}

// Original: BGL_EDIT.DLL 0x206a1060
// FUNCTION: BGL_EDIT 0x206a1060
void InitLayoutTool(void)
{
    char directory[MAX_PATH] = { 0 };
    char path[MAX_PATH] = { 0 };
    char name[256];
    char extension[256];
    char folder[256];
    unsigned long enabled = 0;
    unsigned long length;

    g_libraryDrawing.header = SCENERY_BGL;
    g_libraryDrawing.scaleAgl = SCENERY_SCALE_AGL;
    g_libraryDrawing.scaleOffset = 0x2a;
    g_libraryDrawing.unknown06 = 0;
    g_libraryDrawing.radius = 0;
    g_libraryDrawing.unknown0a = 0;
    g_libraryDrawing.scale = SCENERY_UNIT_SCALE;
    g_libraryDrawing.position.altitudeFraction = 0;
    g_libraryDrawing.position.altitude = 0;
    g_libraryDrawing.instanceCall = SCENERY_INSTANCE_CALL;
    g_libraryDrawing.instanceOffset = SCENERY_INSTANCE_OFFSET;
    g_libraryDrawing.pitch = 0;
    g_libraryDrawing.bank = 0;
    g_libraryDrawing.instanceReturn = SCENERY_RETURN;
    g_libraryDrawing.libraryCall = SCENERY_LIBRARY_CALL;
    g_libraryDrawing.end = SCENERY_RETURN;

    ImportTable.api.link->configuration_int_get(g_configurationSection, "Scenery_Edit_Enable", &enabled);
    ImportTable.api.link->file_app_dir(directory);
    ImportTable.api.link->file_path_make(g_groupFile, directory, "SCENERY", "Layout_Tool_Group.CFG");
    if (enabled) {
        g_initialized = 1;
        ImportTable.events.link->add(CHAIN_NOTIFICATION, AddLayoutMenu);
        ImportTable.events.link->add(CHAIN_COMMAND, HandleLayoutCommand);
        ImportTable.api.link->configuration_int_get(g_configurationSection,
            "Scenery_Edit_Add", (unsigned long*)&g_confirmAdd);
        ImportTable.api.link->configuration_int_get(g_configurationSection,
            "Scenery_Edit_Delete", (unsigned long*)&g_confirmDelete);
        ImportTable.api.link->configuration_int_array_get(g_configurationSection, "Scenery_Categories",
                                                          (unsigned long*)g_categories, CATEGORY_LIMIT);
        if (!g_categories[0])
            g_categories[0] = CATEGORY_ALL;
        length = ImportTable.api.link->configuration_string_get(g_configurationSection,
            "Scenery_Edit_File", path, sizeof(path));
        if (length > 0 && path[0]) {
            g_startWithLastFile = 1;
            ImportTable.api.link->file_path_split(path, folder, name, extension, NULL);
            ImportTable.api.link->file_path_make(path, folder, name, extension);
            if (!ImportTable.api.link->file_exist(path, TYPE_BGL))
                ImportTable.api.link->string_copy(g_sceneryFile, path);
        }
    }
}

// Original: BGL_EDIT.DLL 0x206a12d0
// FUNCTION: BGL_EDIT 0x206a12d0
void CloseLayoutTool(void)
{
    // Retail sets the initialized flag even during shutdown.
    g_initialized = 1;
    StopEditing();
    FreePlacedObjects();
    ImportTable.events.link->remove(CHAIN_COMMAND, HandleLayoutCommand);
}

// Original: BGL_EDIT.DLL 0x206a1300
// FUNCTION: BGL_EDIT 0x206a1300
void Unused18(void)
{
}

// Original: BGL_EDIT.DLL 0x206a1310
// FUNCTION: BGL_EDIT 0x206a1310
void AddLayoutMenu(unsigned value, unsigned data)
{
    if (value == NOTIFY_STARTUP) {
        ImportTable.api.link->menu_append(MENU_WORLD, 1, 0, 0);
        ImportTable.api.link->menu_append(MENU_WORLD, MENU_LAYOUT_TOOL, MENU_LAYOUT_TOOL, 0);
        ImportTable.events.link->remove(CHAIN_NOTIFICATION, AddLayoutMenu);
    }
}

// Original: BGL_EDIT.DLL 0x206a1360
// FUNCTION: BGL_EDIT 0x206a1360
void HandleLayoutCommand(unsigned value, unsigned data)
{
    if (value == MENU_LAYOUT_TOOL)
        StartEditing();
}

// Original: BGL_EDIT.DLL 0x206a1380
// FUNCTION: BGL_EDIT 0x206a1380
void DrawEditedObject(unsigned value, unsigned data)
{
    unsigned scale;

    if (g_objectKind == OBJECT_RUNWAY) {
        g_runwayCommands.position.latitudeFraction = ImportTable.global.state->plane0time.lla.lat.f;
        g_runwayCommands.position.latitude = ImportTable.global.state->plane0time.lla.lat.i;
        g_runwayCommands.position.longitudeFraction = ImportTable.global.state->plane0time.lla.lon.lo;
        g_runwayCommands.position.longitude = ImportTable.global.state->plane0time.lla.lon.hi;
        g_runwayCommands.position.altitudeFraction = g_runwayAltitude.f;
        g_runwayCommands.position.altitude = g_runwayAltitude.i;
        g_runwayCommands.heading = (unsigned short)(ImportTable.global.state->plane0time.pbh.heading >> 16);
        g_runwayCommands.length = g_runwayLength;
        g_runwayCommands.width = g_runwayWidth;
        g_runwayCommands.surface = g_runwayType;
        ImportTable.graphics3D.link->drawScenery(&g_runwayCommands.runway);
        return;
    }
    if (g_objectKind == OBJECT_BUILDING) {
        StorePosition(&g_rotatedBuilding.commands.position);
        g_rotatedBuilding.commands.object.rotated.heading =
            (unsigned short)(ImportTable.global.state->plane0time.pbh.heading >> 16);
        StoreBuildingParameters(&g_rotatedBuilding.commands.object.rotated.building);
        g_rotatedBuilding.commands.radius = 30000;
        ImportTable.graphics3D.link->queueObject(&g_rotatedBuilding.commands.scaleAgl, NULL);
        return;
    }
    if (g_objectKind == OBJECT_LIBRARY && g_selectedObject != NO_OBJECT && g_objectId.Data1) {
        g_libraryDrawing.position.latitudeFraction = ImportTable.global.state->plane0time.lla.lat.f;
        g_libraryDrawing.position.latitude = ImportTable.global.state->plane0time.lla.lat.i;
        g_libraryDrawing.position.longitudeFraction = ImportTable.global.state->plane0time.lla.lon.lo;
        g_libraryDrawing.position.longitude = ImportTable.global.state->plane0time.lla.lon.hi;
        scale = g_libraryObjects[g_selectedObject].scale;
        g_libraryDrawing.radius = 30000;
        g_libraryDrawing.scale = scale;
        g_libraryDrawing.heading = (unsigned short)(ImportTable.global.state->plane0time.pbh.heading >> 16);
        g_libraryDrawing.id = g_objectId;
        if (g_tripleSize)
            g_libraryDrawing.scale = scale / 3;
        ImportTable.graphics3D.link->queueObject(&g_libraryDrawing, NULL);
    }
}

// Original: BGL_EDIT.DLL 0x206a1560
// FUNCTION: BGL_EDIT 0x206a1560
void ShowPosition(unsigned value, unsigned data)
{
    // STRING: BGL_EDIT 0x206ab1d8
    char text[256] = "LAT: \0";
    unsigned heading;

    ImportTable.numeric.link->formatValue(&ImportTable.global.state->plane0time.lla.lat,
        FORMAT_LATITUDE, text + ImportTable.api.link->string_length(text));
    // STRING: BGL_EDIT 0x206ab1cc
    ImportTable.api.link->string_concatenate(text, "  LON: \0");
    ImportTable.numeric.link->formatValue(&ImportTable.global.state->plane0time.lla.lon,
        FORMAT_LONGITUDE, text + ImportTable.api.link->string_length(text));
    // STRING: BGL_EDIT 0x206ab1c0
    ImportTable.api.link->string_concatenate(text, "  ALT: \0");
    ImportTable.numeric.link->formatValue(&ImportTable.global.state->plane0time.lla.alt.i,
        FORMAT_ALTITUDE, text + ImportTable.api.link->string_length(text));
    // STRING: BGL_EDIT 0x206ab1b4
    ImportTable.api.link->string_concatenate(text, "  MAG: \0");
    heading = (unsigned short)(ImportTable.global.state->plane0time.pbh.heading >> 16);
    ImportTable.numeric.link->formatValue(&heading, FORMAT_SHORT, text + ImportTable.api.link->string_length(text));
    ImportTable.api.link->string_concatenate(text, "  TRUE: ");
    ImportTable.numeric.link->formatValue(&heading, FORMAT_DEGREES, text + ImportTable.api.link->string_length(text));
    ImportTable.api.link->app_window_print(ImportTable.global.state->pcurrent_awind, UPPER_LEFT_CORNER, 0x6a, text, 0);
}

// Original: BGL_EDIT.DLL 0x206a1700
// FUNCTION: BGL_EDIT 0x206a1700
void StartEditing(void)
{
    unsigned width, height;
    VIEWBLOCK* view;

    if (!g_editing) {
        g_editing = 1;
        g_sceneryChanged = 0;
        ImportTable.global.state->slew_scenery_edit = 1;
        ImportTable.global.state->plane0time.pbh.pitch = 0;
        ImportTable.global.state->plane0time.pbh.bank = 0;
        ImportTable.events.link->add(CHAIN_DRAW_OBJECT, DrawEditedObject);
        ImportTable.events.link->add(CHAIN_DISPLAY, ShowPosition);
        LoadLibraryObjects();

        g_savedCurrentWindow = ImportTable.global.state->pcurrent_awind;
        g_savedActiveWindow = ImportTable.global.state->pactive_awind;
        width = GetSystemMetrics(SM_CXSCREEN);
        height = GetSystemMetrics(SM_CYSCREEN);
        g_sideView = ImportTable.window.link->createView(VIEW_TYPE_MAP, 0);
        g_sideView->window_flags |= WINDOW_UNDOCKED;
        g_sideView->undoc_pix.x = 5;
        g_sideView->undoc_pix.y = height / 8;
        g_sideView->undoc_pix.size_x = width / 3 - 10;
        g_sideView->undoc_pix.size_y = height / 3 * 2;
        ImportTable.api.link->app_window_set(g_sideView);

        g_topView = ImportTable.window.link->createView(VIEW_TYPE_NORMAL, VIEW_MODE_SPOT);
        g_topView->window_flags |= WINDOW_UNDOCKED;
        g_topView->undoc_pix.x = width / 3 + 5;
        g_topView->undoc_pix.y = height / 8;
        g_topView->undoc_pix.size_x = width / 3 * 2 - 10;
        g_topView->undoc_pix.size_y = height / 3 * 2;
        ImportTable.api.link->app_window_set(g_topView);
        view = g_topView->viewblock;
        view->spot_dist = 0x4c38;
        view->spot_alt = 0x79f;
        view->spot_trans = 1;
        ImportTable.api.link->dialog_show_modeless(DIALOG_ADD_OBJECT, NULL);

        g_savedImageComplexity = ImportTable.global.state->image_complexity;
        ImportTable.global.state->image_complexity = 4;
        g_savedDrawUserAircraft = ImportTable.global.state->draw_user_aircraft;
        ImportTable.global.state->draw_user_aircraft = 0;
        g_savedSlewDigGen = ImportTable.global.state->slew_dig_gen;
        ImportTable.global.state->slew_dig_gen = 0;
        g_savedSlewActive = ImportTable.global.state->slew_active;
        if (!ImportTable.global.state->slew_active)
            ImportTable.api.link->application_event(EVENT_SLEW_ON, 0);
    }
}

// Original: BGL_EDIT.DLL 0x206a1910
// FUNCTION: BGL_EDIT 0x206a1910
void StopEditing(void)
{
    if (g_editing) {
        g_editing = 0;
        ImportTable.global.state->slew_scenery_edit = 0;
        ImportTable.global.state->image_complexity = g_savedImageComplexity;
        ImportTable.global.state->draw_user_aircraft = g_savedDrawUserAircraft;
        ImportTable.global.state->slew_dig_gen = g_savedSlewDigGen;
        FreeLibraryObjects();
        ImportTable.events.link->remove(CHAIN_DRAW_OBJECT, DrawEditedObject);
        ImportTable.events.link->remove(CHAIN_DISPLAY, ShowPosition);
        if (!g_savedSlewActive)
            ImportTable.api.link->application_event(EVENT_SLEW_OFF, 0);
        if (g_sceneryChanged) {
            ImportTable.global.state->database_reinterrogate |= 8;
            g_sceneryChanged = 0;
        }
        if (g_sideView)
            ImportTable.window.link->closeView(g_sideView, 0);
        if (g_topView)
            ImportTable.window.link->closeView(g_topView, 0);
    }
}

// Original: BGL_EDIT.DLL 0x206a1a00
// FUNCTION: BGL_EDIT 0x206a1a00
void LoadLibraryObjects(void)
{
    LibraryObjectHeader header;

    FreeLibraryObjects();
    if (ImportTable.scenery.link->nextLibraryObject(&header, 1) == 1) {
        do {
            if (header.category != CATEGORY_HIDDEN) {
                if (!g_libraryObjects)
                    ImportTable.api.link->memory_alloc(1, sizeof(LibraryObject), (void**)&g_libraryObjects, 1);
                else
                    ImportTable.api.link->memory_realloc(1, (g_libraryObjectCount + 1) * sizeof(LibraryObject),
                                                         (void**)&g_libraryObjects);
                ImportTable.api.link->string_copy(g_libraryObjects[g_libraryObjectCount].name, header.name);
                COPY_ID(g_libraryObjects[g_libraryObjectCount].id, header.id);
                g_libraryObjects[g_libraryObjectCount].scale = header.scale;
                g_libraryObjects[g_libraryObjectCount].radius = header.radius;
                g_libraryObjects[g_libraryObjectCount].category = header.category;
                ++g_libraryObjectCount;
            }
        } while (ImportTable.scenery.link->nextLibraryObject(&header, 0) == 1);
    }
}

// Original: BGL_EDIT.DLL 0x206a1b70
// FUNCTION: BGL_EDIT 0x206a1b70
unsigned FindObjectByName(const char* name, GUID* id)
{
    unsigned index;

    for (index = 0; index < g_libraryObjectCount; ++index) {
        if (!ImportTable.api.link->string_compare((char*)name, g_libraryObjects[index].name)) {
            if (id)
                COPY_ID(*id, g_libraryObjects[index].id);
            return index;
        }
    }
    return NO_OBJECT;
}

// Original: BGL_EDIT.DLL 0x206a1c10
// FUNCTION: BGL_EDIT 0x206a1c10
unsigned FindObjectById(const GUID* id)
{
    unsigned index;

    for (index = 0; index < g_libraryObjectCount; ++index) {
        if (EQUAL_ID(g_libraryObjects[index].id, *id))
            return index;
    }
    return NO_OBJECT;
}

// Original: BGL_EDIT.DLL 0x206a1c70
// FUNCTION: BGL_EDIT 0x206a1c70
void FreeLibraryObjects(void)
{
    if (g_libraryObjects) {
        ImportTable.api.link->memory_free((void**)&g_libraryObjects);
        g_libraryObjectCount = 0;
    }
}

// Original: BGL_EDIT.DLL 0x206a1ca0
// FUNCTION: BGL_EDIT 0x206a1ca0
AFILE* ReadSceneryFile(FILEMODE mode, unsigned long* size)
{
    AFILE* file;
    unsigned long length, capacity;

    if (ImportTable.api.link->file_open(&file, g_sceneryFile, TYPE_BGL, mode)) {
        // STRING: BGL_EDIT 0x206ab1e0
        char message[] = "Unable to open scenery file to edit!\0";
        ImportTable.utility.link->showMessage(BUTTON_OK, ICON_WARNING, message, NULL, NULL, NULL, NULL, 0);
        return NULL;
    }
    ImportTable.api.link->file_size_get(file, &length);
    if (size)
        *size = length;
    capacity = length;
    if (mode == OPEN_READ_WRITE)
        capacity += 200;
    if (!g_scenery)
        ImportTable.api.link->memory_alloc(1, capacity, (void**)&g_scenery, 1);
    else
        ImportTable.api.link->memory_realloc(1, capacity, (void**)&g_scenery);
    ImportTable.api.link->file_read(file, g_scenery, length, NULL);
    ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING);
    if (mode == OPEN_READ) {
        ImportTable.api.link->file_close(file);
        file = (AFILE*)1;
    }
    return file;
}

// Original: BGL_EDIT.DLL 0x206a1dc0
// FUNCTION: BGL_EDIT 0x206a1dc0
void StorePosition(SceneryPosition* position)
{
    position->latitudeFraction = ImportTable.global.state->plane0time.lla.lat.f;
    position->latitude = ImportTable.global.state->plane0time.lla.lat.i;
    position->longitudeFraction = ImportTable.global.state->plane0time.lla.lon.lo;
    position->longitude = ImportTable.global.state->plane0time.lla.lon.hi;
}

// Original: BGL_EDIT.DLL 0x206a1e10
// FUNCTION: BGL_EDIT 0x206a1e10
void StoreBuildingParameters(BuildingParameters* building)
{
    building->type = g_buildingType + 1;
    building->textures[0] = g_bottomTexture;
    building->textures[1] = g_windowTexture;
    building->textures[2] = g_topTexture;
    building->textures[3] = g_roofTexture;
    building->length = g_buildingLength;
    building->width = g_buildingWidth;
    building->lowerHeight = g_lowerHeight;
    building->middleHeight = g_middleHeight;
    building->topHeight = g_topHeight;
    building->repeats[0] = g_bottomWidthRepeat;
    building->repeats[1] = g_bottomLengthRepeat;
    building->repeats[2] = g_middleWidthRepeat;
    building->repeats[3] = g_middleHeightRepeat;
    building->repeats[4] = g_middleLengthRepeat;
    building->repeats[5] = g_topWidthRepeat;
    building->repeats[6] = g_topLengthRepeat;
    if (g_tripleSize)
        g_rotatedBuilding.commands.scale = g_building.scale = SCENERY_UNIT_SCALE / 3;
    else
        g_rotatedBuilding.commands.scale = g_building.scale = SCENERY_UNIT_SCALE;
}

// Original: BGL_EDIT.DLL 0x206a1ef0
// FUNCTION: BGL_EDIT 0x206a1ef0
void AddObjectToScenery(int isRunway)
{
    short latitude = (short)(ImportTable.global.state->plane0time.lla.lat.i / 512);
    unsigned long length, written;
    AFILE* file;
    LatitudeBand* bands;
    LatitudeBand* band;
    LatitudeBand* current;
    unsigned char* data;
    int size;

    g_hasHeading = (ImportTable.global.state->plane0time.pbh.heading & 0xffff0000) != 0;
    if (g_objectKind == OBJECT_BUILDING) {
        size = sizeof(ObjectRecord);
        if (g_density > 0)
            size = sizeof(ObjectRecord) + sizeof(DensityCondition);
        if (g_hasHeading)
            size += sizeof(RotatedBuildingTemplate) - sizeof(DensityCondition);
        else
            size += sizeof(BuildingTemplate) - sizeof(DensityCondition);
    } else if (!isRunway) {
        size = sizeof(ObjectRecord) + sizeof(CrashIndirect);
        if (g_density > 0)
            size = sizeof(ObjectRecord) + sizeof(CrashIndirect) + sizeof(DensityCondition);
        if (g_hasHeading)
            size += sizeof(ObjectCommands) + sizeof(unsigned short);
        else
            size += offsetof(ObjectCommands, object) + sizeof(((ObjectCommands*)0)->object.library) +
                sizeof(unsigned short);
    } else {
        if (g_objectKind != OBJECT_RUNWAY)
            return;
        size = sizeof(ObjectRecord) + sizeof(RunwayCommands);
    }

    file = ReadSceneryFile(OPEN_READ_WRITE, &length);
    if (!file)
        return;

    if (!((SceneryHeader*)g_scenery)->objects) {
        ((SceneryHeader*)g_scenery)->objects = length;
        data = g_scenery + length;
        ((LatitudeBand*)data)->type = RECORD_LATITUDE_BAND;
        ((LatitudeBand*)data)->south = latitude - 1;
        ((LatitudeBand*)data)->north = latitude + 1;
        ((LatitudeBand*)data)->offset = sizeof(LatitudeBand) + 1;
        data += sizeof(LatitudeBand);
        *data++ = RECORD_END;
        length += sizeof(LatitudeBand) + 1;
        WriteObjectRecord((RecordPart*)data, size, isRunway);
        length += size;
        data[size] = RECORD_END;
        ++length;
    } else {
        // The offset becomes a pointer in the same variable.
        bands = (LatitudeBand*)((SceneryHeader*)g_scenery)->objects;
        bands = (LatitudeBand*)((unsigned char*)bands + (int)g_scenery);
        band = bands;
        while (TRUE) {
            if (band->type == RECORD_END) {
                for (current = bands; current->type != RECORD_END; ++current)
                    if (current->offset > 0)
                        current->offset += sizeof(LatitudeBand);
                ImportTable.api.link->memory_copy(band + 1, band, length - ((unsigned char*)band - g_scenery));
                length += sizeof(LatitudeBand);
                band->type = RECORD_LATITUDE_BAND;
                band->south = latitude - 1;
                band->north = latitude + 1;
                band->offset = length - ((unsigned char*)bands - g_scenery);
                data = g_scenery + length;
                WriteObjectRecord((RecordPart*)data, size, isRunway);
                length += size;
                data[size] = RECORD_END;
                ++length;
                break;
            }
            if (band->south <= latitude && band->north >= latitude) {
                data = (unsigned char*)bands + band->offset;
                for (current = bands; current->type != RECORD_END; ++current)
                    if ((unsigned char*)bands + current->offset > data)
                        current->offset += size;
                ImportTable.api.link->memory_copy(data + size, data, length - (data - g_scenery));
                length += size;
                WriteObjectRecord((RecordPart*)data, size, isRunway);
                break;
            }
            ++band;
        }
    }

    ExtendSceneryBounds();
    ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING);
    ImportTable.api.link->file_write(file, g_scenery, length, &written);
    ImportTable.api.link->file_close(file);
    WriteScenerySource(length);
    ImportTable.api.link->memory_free((void**)&g_scenery);
    g_sceneryChanged = 1;
}

// Original: BGL_EDIT.DLL 0x206a21a0
// FUNCTION: BGL_EDIT 0x206a21a0
void WriteObjectRecord(RecordPart* part, int size, int isRunway)
{
    RecordPart* start;
    unsigned char* commands;
    int commandSize;

    part->header.type = RECORD_OBJECT;
    part->header.latitude = ImportTable.global.state->plane0time.lla.lat.i;
    part->header.longitude = ImportTable.global.state->plane0time.lla.lon.hi;
    part->header.range = 100;
    part->header.size = (unsigned char)size;
    part = (RecordPart*)(&part->header + 1);
    start = part;

    if (g_objectKind == OBJECT_RUNWAY) {
        ImportTable.api.link->memory_copy(start, &g_runwayCommands, sizeof(g_runwayCommands));
        ImportTable.graphics3D.link->setEditedObject(sizeof(g_runwayCommands), &g_runwayCommands);
        return;
    }
    if (g_objectKind == OBJECT_BUILDING) {
        unsigned short radius = (unsigned short)(sqrt((unsigned)(
            (g_topHeight + g_middleHeight + g_lowerHeight) * (g_topHeight + g_middleHeight + g_lowerHeight) +
            g_buildingLength * g_buildingLength + g_buildingWidth * g_buildingWidth)) - (-1.0));

        if (g_hasHeading) {
            // Retail reuses the rotated preview's position, heading and parameters.
            g_rotatedBuilding.commands.radius = radius;
            commands = (unsigned char*)&g_rotatedBuilding.commands;
            g_rotatedBuilding.commands.crash.density = (unsigned char)g_density;
        } else {
            g_building.radius = radius;
            commands = (unsigned char*)&g_building.crash;
            g_building.crash.density = (unsigned char)g_density;
            StorePosition(&g_building.position);
            StoreBuildingParameters(&g_building.building);
        }
        if (g_density > 0) {
            g_rotatedBuilding.condition.minimum = (short)g_density;
            g_building.condition.minimum = (short)g_density;
            commands -= sizeof(DensityCondition);
        }
        commandSize = size - sizeof(ObjectRecord);
        ImportTable.api.link->memory_copy(start, commands, commandSize);
        ImportTable.graphics3D.link->setEditedObject(commandSize, commands);
        return;
    }

    if (g_density > 0) {
        part->condition.command = SCENERY_IFIN1;
        part->condition.elseOffset = (unsigned short)(size - sizeof(ObjectRecord));
        part->condition.variable = SCENERY_IMAGE_COMPLEXITY;
        part->condition.minimum = (short)g_density;
        part->condition.maximum = 0x7fff;
        part = (RecordPart*)(&part->condition + 1);
    }
    part->crash.command = SCENERY_CRASH_INDIRECT;
    part->crash.flags = 0;
    part->crash.density = (unsigned char)g_density;
    part->crash.category = SCENERY_CAT_RUNWAY;
    if (g_hasHeading) {
        part->crash.offset = 0x44;
        part->crash.alternateOffset = 0x38;
    } else {
        part->crash.offset = 0x38;
        part->crash.alternateOffset = 0;
    }

    part = (RecordPart*)(&part->crash + 1);
    part->object.shadowCall = SCENERY_SHADOW_CALL;
    part->object.shadowOffset = SCENERY_SHADOW_OFFSET;
    part->object.addObject = SCENERY_ADDOBJ;
    part->object.objectOffset = SCENERY_ADDOBJ_OFFSET;
    part->object.jump = SCENERY_JUMP;
    if (g_hasHeading)
        part->object.jumpOffset = 0x48;
    else
        part->object.jumpOffset = 0x3c;
    part->object.header = SCENERY_BGL;
    part->object.scaleAgl = SCENERY_SCALE_AGL;
    if (g_hasHeading)
        part->object.scaleOffset = 0x2a;
    else
        part->object.scaleOffset = 0x34;
    part->object.unknown12 = 0;
    part->object.radius = (unsigned short)g_libraryObjects[g_selectedObject].radius;
    part->object.unknown16 = 0;
    part->object.scale = g_libraryObjects[g_selectedObject].scale;
    part->object.position.latitudeFraction = ImportTable.global.state->plane0time.lla.lat.f;
    part->object.position.latitude = ImportTable.global.state->plane0time.lla.lat.i;
    part->object.position.longitudeFraction = ImportTable.global.state->plane0time.lla.lon.lo;
    part->object.position.longitude = ImportTable.global.state->plane0time.lla.lon.hi;
    part->object.position.altitudeFraction = 0;
    part->object.position.altitude = 0;
    if (g_tripleSize)
        part->object.scale /= 3;

    if (g_hasHeading) {
        part->object.call = SCENERY_INSTANCE_CALL;
        part->object.object.rotated.offset = SCENERY_INSTANCE_OFFSET;
        part->object.object.rotated.pitch = 0;
        part->object.object.rotated.bank = 0;
        part->object.object.rotated.heading = (unsigned short)(ImportTable.global.state->plane0time.pbh.heading >> 16);
        part->object.object.rotated.end = SCENERY_RETURN;
        part->object.object.rotated.libraryCall = SCENERY_LIBRARY_CALL;
        part->object.object.rotated.unknown = 0;
        COPY_ID(part->object.object.rotated.id, g_objectId);
        *(unsigned short*)(&part->object + 1) = SCENERY_RETURN;
    } else {
        part->object.call = SCENERY_LIBRARY_CALL;
        // Retail clears the high word of the third ID component before copying the ID.
        part->object.object.rotated.unknown = 0;
        COPY_ID(part->object.object.library.id, g_objectId);
        *(unsigned short*)(&part->object.object.library + 1) = SCENERY_RETURN;
    }
    ImportTable.graphics3D.link->setEditedObject(size - sizeof(ObjectRecord), start);
}

// Original: BGL_EDIT.DLL 0x206a2500
// FUNCTION: BGL_EDIT 0x206a2500
void ExtendSceneryBounds(void)
{
    if (((SceneryHeader*)g_scenery)->north < ImportTable.global.state->plane0time.lla.lat.i)
        ((SceneryHeader*)g_scenery)->north = ImportTable.global.state->plane0time.lla.lat.i;
    if (((SceneryHeader*)g_scenery)->south > ImportTable.global.state->plane0time.lla.lat.i ||
        !((SceneryHeader*)g_scenery)->south)
        ((SceneryHeader*)g_scenery)->south = ImportTable.global.state->plane0time.lla.lat.i;
    if (((SceneryHeader*)g_scenery)->east < ImportTable.global.state->plane0time.lla.lon.hi)
        ((SceneryHeader*)g_scenery)->east = ImportTable.global.state->plane0time.lla.lon.hi;
    if (((SceneryHeader*)g_scenery)->west > ImportTable.global.state->plane0time.lla.lon.hi ||
        !((SceneryHeader*)g_scenery)->west)
        ((SceneryHeader*)g_scenery)->west = ImportTable.global.state->plane0time.lla.lon.hi;
}

