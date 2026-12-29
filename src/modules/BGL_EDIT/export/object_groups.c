#include "export/object_groups.h"
#include "dialogs/layout_dialogs.h"
#include "export/scenery_source.h"
#include "module/constants.h"
#include "scenery/object_templates.h"

#include <math.h>
#include <stdio.h>

// Original: BGL_EDIT.DLL 0x206a8d40
// FUNCTION: BGL_EDIT 0x206a8d40
void AddGroupToScenery(char* section, GroundPosition* position, unsigned heading)
{
    char text[100] = { 0 };
    char objectKey[] = "object.000";
    char locationKey[] = "location.000";
    char dataKey[] = "data.000";
    unsigned count = 0;
    double angle = (int)(unsigned short)heading * 9.587727708533077e-05;
    double sine = sin(angle);
    double cosine = cos(angle);
    LATLONALTTPO saved;
    SIF48 latitude;
    SIF48 meters;
    unsigned i;
    ANGL48 longitude;
    double values[17];

    ImportTable.api.link->memory_copy(&saved, &ImportTable.global.state->plane0time, sizeof(saved));
    GetPrivateProfileString(section, "objects", text, text, sizeof(text), g_groupFile);
    ImportTable.numeric.link->parseValue(text, 0, &count);
    for (i = 0; i < count; ++i) {
        double north, east;
        int kind;
        unsigned short objectHeading;

        ImportTable.numeric.link->formatValue(&i, 0x21, objectKey + 7);
        ImportTable.api.link->string_copy(locationKey + 9, objectKey + 7);
        ImportTable.api.link->string_copy(dataKey + 5, objectKey + 7);
        if (ImportTable.api.link->configuration_float_array_get_private(
                section, locationKey, values, 5, g_groupFile, TYPE_NONE)) {
            ImportTable.utility.link->showMessage(2, 1, "Unable to read location.???",
                NULL, NULL, NULL, NULL, 0);
            break;
        }

        east = (values[2] * cosine) + (values[3] * sine);
        north = (values[3] * cosine) - (values[2] * sine);
        latitude.f = (unsigned short)((north * 65536.0) + position->lat.f);
        latitude.i = (long)((position->lat.i + north) + (latitude.f < position->lat.f));
        meters.f = (unsigned short)(east * 65536.0);
        meters.i = (long)east;
        ImportTable.utility.link->metersToLongitude(&meters, &position->lat, &longitude);
        longitude.lo += position->lon.lo;
        longitude.hi += position->lon.hi + (longitude.lo < position->lon.lo);

        kind = (int)values[0];
        g_density = (int)values[1];
        objectHeading = heading - (int)(values[4] * -182.0);
        ImportTable.global.state->plane0time.lla.lat.f = latitude.f;
        ImportTable.global.state->plane0time.lla.lat.i = latitude.i;
        ImportTable.global.state->plane0time.lla.lon.lo = longitude.lo;
        ImportTable.global.state->plane0time.lla.lon.hi = longitude.hi;
        ImportTable.global.state->plane0time.pbh.heading = objectHeading << 16;

        if (kind == OBJECT_NONE) {
            int index;
            if (!ImportTable.api.link->configuration_string_get_private(
                    section, objectKey, text, sizeof(text), g_groupFile, TYPE_NONE)) {
                ImportTable.utility.link->showMessage(2, 1, "Unable to read object.???",
                    NULL, NULL, NULL, NULL, 0);
                break;
            }
            index = FindObjectByName(text, &g_objectId);
            // Retail still tries to place the object after a failed lookup.
            if (index < 0)
                ImportTable.utility.link->showMessage(2, 1, "Unable to find library",
                    NULL, NULL, NULL, NULL, 0);
            g_selectedObject = index;
            g_objectKind = OBJECT_LIBRARY;
            AddObjectToScenery(0);
        } else if (kind == OBJECT_BUILDING) {
            if (ImportTable.api.link->configuration_float_array_get_private(
                    section, dataKey, values, 17, g_groupFile, TYPE_NONE)) {
                ImportTable.utility.link->showMessage(2, 1, "Unable to read data.???",
                    NULL, NULL, NULL, NULL, 0);
                break;
            }
            g_buildingType = (unsigned short)values[0];
            g_bottomTexture = (unsigned short)values[1];
            g_windowTexture = (unsigned short)values[2];
            g_topTexture = (unsigned short)values[3];
            g_roofTexture = (unsigned short)values[4];
            g_buildingWidth = (int)values[5];
            g_lowerHeight = (int)values[6];
            g_middleHeight = (int)values[7];
            g_topHeight = (int)values[8];
            g_buildingLength = (int)values[9];
            g_bottomWidthRepeat = (int)values[10] << 8;
            g_bottomLengthRepeat = (int)values[11] << 8;
            g_middleWidthRepeat = (int)values[12] << 8;
            g_middleHeightRepeat = (int)values[13] << 8;
            g_middleLengthRepeat = (int)values[14] << 8;
            g_topWidthRepeat = (int)values[15] << 8;
            g_topLengthRepeat = (int)values[16] << 8;
            StorePosition(&g_rotatedBuilding.commands.position);
            StoreBuildingParameters(&g_rotatedBuilding.commands.object.rotated.building);
            g_rotatedBuilding.commands.object.rotated.heading = objectHeading;
            g_objectKind = OBJECT_BUILDING;
            AddObjectToScenery(0);
        }
    }
    g_objectKind = OBJECT_NONE;
    ImportTable.api.link->memory_copy(&ImportTable.global.state->plane0time, &saved, sizeof(saved));
}

// Original: BGL_EDIT.DLL 0x206a92f0
// FUNCTION: BGL_EDIT 0x206a92f0
void AddObjectsToTemplates(char* name)
{
    unsigned i = 0;
    char section[] = "group.000";
    char nameKey[] = "name";
    char objectKey[] = "object.000";
    char extraKey[] = "extra.000";
    char locationKey[] = "location.000";
    char dataKey[] = "data.000";
    char text[100] = { 0 };
    unsigned index;
    unsigned group;
    SIF48 latitude;
    unsigned short longitudeFraction;
    ANGL48 longitude;
    double origin, fraction;
    unsigned heading;
    double north, east;
    ANGL48 difference;
    SIF48 meters;

    if (ReadPlacedObjects(1) == -1)
        return;

    group = FindFreeGroup();
    ImportTable.numeric.link->formatValue(&group, 0x21, section + 6);
    WritePrivateProfileString(section, nameKey, name, g_groupFile);
    ImportTable.numeric.link->formatValue(&g_placedObjectCount, 0x10021, text);
    WritePrivateProfileString(section, "objects", text, g_groupFile);

    latitude.i = ImportTable.global.state->plane0time.lla.lat.i;
    latitude.f = ImportTable.global.state->plane0time.lla.lat.f;
    longitude.hi = ImportTable.global.state->plane0time.lla.lon.hi;
    longitudeFraction = ImportTable.global.state->plane0time.lla.lon.lo;
    // Retail shifts the 16-bit fraction by 16, discarding it.
    origin = (double)(unsigned short)(latitude.f >> 16) + latitude.i;
    for (index = 0; index < g_placedObjectCount; ++i, ++index) {
        ImportTable.numeric.link->formatValue(&i, 0x21, objectKey + 7);
        ImportTable.api.link->string_copy(locationKey + 9, objectKey + 7);
        ImportTable.api.link->string_copy(dataKey + 5, objectKey + 7);
        ImportTable.api.link->string_copy(extraKey + 6, objectKey + 7);

        ImportTable.api.link->string_copy(text, g_placedObjects[index].text);
        if (g_placedObjects[index].kind == OBJECT_BUILDING) {
            if (g_placedObjects[index].data.parameters[0] == 0)
                ImportTable.api.link->string_concatenate(text, " (Rectangular, flat roof)");
            else if (g_placedObjects[index].data.parameters[0] == 1)
                ImportTable.api.link->string_concatenate(text, " (Rectangular, ridge roof)");
            else if (g_placedObjects[index].data.parameters[0] == 2)
                ImportTable.api.link->string_concatenate(text, " (Rectangular, peak roof)");
        }
        WritePrivateProfileString(section, objectKey, text, g_groupFile);

        text[0] = 0;
        AppendHex(text, g_placedObjects[index].scale);
        ImportTable.api.link->string_concatenate(text, ", ");
        ImportTable.numeric.link->formatValue(&g_placedObjects[index].radius, 0,
            text + ImportTable.api.link->string_length(text));
        if (g_placedObjects[index].kind == OBJECT_NONE) {
            ImportTable.api.link->string_concatenate(text, ", ");
            AppendHex(text, g_placedObjects[index].data.id.Data1);
            ImportTable.api.link->string_concatenate(text, ", ");
            AppendHex(text, ((unsigned*)&g_placedObjects[index].data.id)[1]);
            ImportTable.api.link->string_concatenate(text, ", ");
            AppendHex(text, ((unsigned*)&g_placedObjects[index].data.id)[2]);
            ImportTable.api.link->string_concatenate(text, ", ");
            AppendHex(text, ((unsigned*)&g_placedObjects[index].data.id)[3]);
        }
        WritePrivateProfileString(section, extraKey, text, g_groupFile);

        north = (g_placedObjects[index].position.lat.i +
            (fraction = g_placedObjects[index].position.lat.f / 65536.0)) - origin;
        difference.lo = g_placedObjects[index].position.lon.lo - longitudeFraction;
        // Retail compares the base fraction with the result for the borrow.
        difference.hi = g_placedObjects[index].position.lon.hi -
            (longitudeFraction < difference.lo) - longitude.hi;
        ImportTable.utility.link->longitudeToMeters(&difference, &latitude, &meters);
        east = meters.f / 65536.0;
        east += meters.i;

        ImportTable.numeric.link->formatValue(&g_placedObjects[index].kind, 0x1f, text);
        ImportTable.api.link->string_concatenate(text, ", ");
        ImportTable.numeric.link->formatValue(&g_placedObjects[index].density, 0x1f,
            text + ImportTable.api.link->string_length(text));
        sprintf(text + ImportTable.api.link->string_length(text), ", %f, %f, ", east, north);
        heading = g_placedObjects[index].heading >> 16;
        ImportTable.numeric.link->formatValue(&heading, 0xe,
            text + ImportTable.api.link->string_length(text));
        WritePrivateProfileString(section, locationKey, text, g_groupFile);

        if (g_placedObjects[index].kind == OBJECT_BUILDING) {
            text[0] = 0;
            AppendNumber(text, &g_placedObjects[index].data.parameters[0], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[1], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[2], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[3], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[4], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[5], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[6], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[7], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[8], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[9], 0);
            AppendNumber(text, &g_placedObjects[index].data.parameters[10], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[11], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[12], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[13], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[14], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[15], 0x2d);
            AppendNumber(text, &g_placedObjects[index].data.parameters[16], 0x2d);
            WritePrivateProfileString(section, dataKey, text, g_groupFile);
        }
    }
    FreePlacedObjects();
}

// Original: BGL_EDIT.DLL 0x206a9a80
// FUNCTION: BGL_EDIT 0x206a9a80
unsigned FindFreeGroup(void)
{
    char sections[1000] = { 0 };
    int used[100] = { 0 };
    unsigned number = 0;
    char prefix[] = "group.";
    unsigned i;
    unsigned length;

    GetPrivateProfileSectionNames(sections, sizeof(sections), g_groupFile);
    i = 0;
    length = ImportTable.api.link->string_length(prefix);
    for (; i < sizeof(sections); ++i) {
        if (!sections[i])
            break;
        // Retail ignores the comparison and parses every section at this offset.
        ImportTable.api.link->memory_compare(&sections[i], prefix, length);
        ImportTable.numeric.link->parseValue(&sections[i + sizeof(prefix) - 1], 0, &number);
        if (number < 100)
            used[number] = 1;
        while (i < sizeof(sections) && sections[i])
            ++i;
    }
    for (i = 0; i < 100; ++i) {
        if (!used[i])
            return i;
    }
    return 101;
}

// Original: BGL_EDIT.DLL 0x206a9ba0
// FUNCTION: BGL_EDIT 0x206a9ba0
void AppendNumber(char* text, const void* value, int format)
{
    unsigned length = ImportTable.api.link->string_length(text);

    if (length > 0) {
        ImportTable.api.link->string_concatenate(text, ", ");
        length += 2;
    }
    ImportTable.numeric.link->formatValue(value, format | 0x10000, text + length);
}

// Original: BGL_EDIT.DLL 0x206a9bf0
// FUNCTION: BGL_EDIT 0x206a9bf0
void AppendHex(char* text, unsigned value)
{
    char* end;
    int digits;

    ImportTable.api.link->string_concatenate(text, "0x");
    end = text + ImportTable.api.link->string_length(text) + 8;
    digits = 8;
    *end = 0;
    for (; digits > 0; --digits) {
        char digit = value & 15;
        value >>= 4;
        if (digit > 9)
            digit += 'A' - 10;
        else
            digit += '0';
        end[-1] = digit;
        --end;
    }
}

// Original: BGL_EDIT.DLL 0x206a9c40
// FUNCTION: BGL_EDIT 0x206a9c40
int UpdateRadii(void)
{
    unsigned long size, written;
    AFILE* file;
    LatitudeBand* bands;
    LatitudeBand* band;
    int changed = 0;

    file = ReadSceneryFile(OPEN_READ_WRITE, &size);
    if (!file)
        return -1;

    if (!*(unsigned*)(g_scenery + 0x3a)) {
        char message[] = "Unable to edit scenery file.  File is EMPTY!\0";
        ImportTable.api.link->memory_free((void**)&g_scenery);
        ImportTable.utility.link->showMessage(1, 1, message, NULL, NULL, NULL, NULL, 0);
        return -1;
    }

    bands = (LatitudeBand*)(g_scenery + *(unsigned*)(g_scenery + 0x3a));
    for (band = bands; band->type == RECORD_LATITUDE_BAND; ++band) {
        ObjectRecord* record = (ObjectRecord*)((unsigned char*)bands + band->offset);
        while (record->type == RECORD_OBJECT) {
            ObjectCommands* commands = (ObjectCommands*)(record + 1);
            unsigned index;

            if (commands->shadowCall == SCENERY_IFIN1)
                commands = (ObjectCommands*)((unsigned char*)commands + sizeof(DensityCondition));
            if (commands->shadowCall == SCENERY_CRASH_INDIRECT)
                commands = (ObjectCommands*)((unsigned char*)commands + sizeof(((BuildingCommands*)0)->crash));

            if (commands->shadowCall == SCENERY_SHADOW_CALL &&
                commands->addObject == SCENERY_ADDOBJ &&
                commands->jump == SCENERY_JUMP &&
                commands->header == SCENERY_BGL &&
                commands->scaleAgl == SCENERY_SCALE_AGL &&
                commands->call == SCENERY_LIBRARY_CALL) {
                index = FindObjectById(&commands->object.library.id);
                if (index != NO_OBJECT) {
                    commands->radius = (unsigned short)g_libraryObjects[index].radius;
                    changed = 1;
                }
            } else if (commands->shadowCall == SCENERY_SHADOW_CALL &&
                commands->addObject == SCENERY_ADDOBJ &&
                commands->jump == SCENERY_JUMP &&
                commands->header == SCENERY_BGL &&
                commands->scaleAgl == SCENERY_SCALE_AGL &&
                commands->call == SCENERY_INSTANCE_CALL &&
                commands->object.rotated.end == SCENERY_RETURN &&
                commands->object.rotated.libraryCall == SCENERY_LIBRARY_CALL) {
                index = FindObjectById(&commands->object.rotated.id);
                if (index != NO_OBJECT) {
                    commands->radius = (unsigned short)g_libraryObjects[index].radius;
                    changed = 1;
                }
            }
            record = (ObjectRecord*)((unsigned char*)record + record->size);
        }
    }

    // Retail closes the file only after updating a radius.
    if (changed) {
        ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING);
        ImportTable.api.link->file_write(file, g_scenery, size, &written);
        ImportTable.api.link->file_close(file);
        WriteScenerySource(size);
    }
    return ImportTable.api.link->memory_free((void**)&g_scenery);
}
