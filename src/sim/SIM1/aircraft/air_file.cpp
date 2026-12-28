#include <fs6/fs6api.h>
#include "module/services.h"
#include "air_file.h"

enum AirRecordFlags { AllowShort = 0x10000, Ignore = 0x20000 };
struct AirRecord {
    unsigned id;
    AirReader* reader;
    unsigned sizeAndFlags;
    unsigned offset;
};
typedef char CheckAirRecord[sizeof(AirRecord) == 16 ? 1 : -1];

// GLOBAL: SIM1 0x2201d9e8
AirRecord g_airRecords[] = {
    { 1, 0, Ignore, 0x0000 },
    { 2, 0, Ignore, 0x0000 },
    { 3, 0, Ignore, 0x0000 },
    { 4, 0, Ignore, 0x0000 },
    { 256, 0, Ignore, 0x0000 },
    { 257, 0, Ignore, 0x0000 },
    { 258, 0, Ignore, 0x0000 },
    { 259, ReadAirFlag, Ignore, 0x0000 },
    { 260, 0, Ignore, 0x0000 },
    { 261, 0, 4, 0x0000 },
    { 768, 0, 12, 0x0008 },
    { 769, ReadAirPosition, 6, 0x0014 },
    { 770, ReadTankCapacities, 88, 0x0024 },
    { 784, 0, 1, 0x028c },
    { 785, 0, 2, 0x028e },
    { 786, 0, 2, 0x0290 },
    { 787, 0, 2, 0x0292 },
    { 788, ReadAirWord, 4, 0x0294 },
    { 789, 0, 2, 0x033c },
    { 790, 0, 4, 0x31e0 },
    { 791, 0, 16, 0x0298 },
    { 792, 0, 4, 0x02a8 },
    { 793, 0, 4, 0x02ac },
    { 800, ReadFixedWing, 140, 0x31e4 },
    { 801, 0, Ignore, 0x0000 },
    { 802, 0, 4, 0x02b4 },
    { 803, 0, 4, 0x02b8 },
    { 804, 0, 4, 0x02bc },
    { 805, 0, 24, 0x02e4 },
    { 807, 0, 4, 0x02c0 },
    { 808, 0, 4, 0x0304 },
    { 809, 0, 12, 0x0314 },
    { 816, 0, 4, 0x0338 },
    { 817, 0, 4, 0x0308 },
    { 818, 0, 4, 0x030c },
    { 819, 0, 8, 0x0320 },
    { 820, 0, 4, 0x0328 },
    { 821, 0, 12, 0x032c },
    { 822, 0, Ignore, 0x0000 },
    { 823, 0, 4, 0x02c4 },
    { 824, 0, 4, 0x0310 },
    { 825, 0, 8, 0x02fc },
    { 832, 0, 28, 0x02c8 },
    { 833, 0, AllowShort | 116, 0x0340 },
    { 834, 0, AllowShort | 116, 0x03b4 },
    { 835, 0, AllowShort | 116, 0x0428 },
    { 836, 0, 4, 0x02b0 },
    { 1024, 0, AllowShort | 180, 0x049c },
    { 1025, 0, AllowShort | 276, 0x0550 },
    { 1026, 0, Ignore, 0x0000 },
    { 1027, 0, Ignore, 0x0000 },
    { 1028, 0, AllowShort | 756, 0x0664 },
    { 1040, 0, 34, 0x0958 },
    { 1041, 0, 34, 0x097a },
    { 1042, 0, 34, 0x099c },
    { 1043, 0, 34, 0x09be },
    { 1056, 0, 34, 0x09e0 },
    { 1057, 0, 34, 0x0a02 },
    { 1058, 0, 34, 0x0a24 },
    { 1059, 0, 34, 0x0a46 },
    { 1072, 0, 34, 0x0a68 },
    { 1073, 0, Ignore, 0x0000 },
    { 1074, 0, Ignore, 0x0000 },
    { 1075, 0, 34, 0x0a8a },
    { 1088, 0, 34, 0x0aac },
    { 1089, 0, 34, 0x0ace },
    { 1090, 0, 34, 0x0af0 },
    { 1091, 0, 34, 0x0b12 },
    { 1104, 0, 34, 0x0b34 },
    { 1105, 0, AllowShort | 148, 0x0b58 },
    { 1106, 0, 34, 0x0bec },
    { 1107, 0, 34, 0x0c0e },
    { 1108, 0, 34, 0x0c30 },
    { 1109, 0, 34, 0x0c52 },
    { 1110, 0, AllowShort | 148, 0x0c74 },
    { 1113, 0, 34, 0x0d08 },
    { 1120, 0, AllowShort | 148, 0x0d2c },
    { 1121, 0, 34, 0x0dc0 },
    { 1122, 0, 34, 0x0de2 },
    { 1123, 0, 34, 0x0e04 },
    { 1124, 0, AllowShort | 148, 0x0e28 },
    { 1125, 0, 34, 0x0ebc },
    { 1138, 0, Ignore, 0x0000 },
    { 1139, 0, AllowShort | 756, 0x0ee0 },
    { 1280, 0, 66, 0x11d4 },
    { 1281, 0, 34, 0x2f80 },
    { 1282, 0, Ignore, 0x0000 },
    { 1283, 0, 162, 0x2fa2 },
    { 1284, 0, 162, 0x3044 },
    { 1285, ReadAirEngine, 4, 0x1218 },
    { 1286, 0, AllowShort | 36, 0x23f0 },
    { 1287, 0, AllowShort | 68, 0x2414 },
    { 1288, 0, AllowShort | 84, 0x2458 },
    { 1289, 0, AllowShort | 68, 0x24ac },
    { 1296, ReadAirPropeller, 4, 0x1290 },
    { 1297, 0, AllowShort | 1352, 0x24f0 },
    { 1298, 0, AllowShort | 1352, 0x2a38 },
    { 1299, 0, 36, 0x12e0 },
    { 1300, 0, AllowShort | 84, 0x1304 },
    { 1301, 0, 16, 0x1400 },
    { 1302, 0, 16, 0x1410 },
    { 1303, 0, AllowShort | 84, 0x1420 },
    { 1304, 0, AllowShort | 84, 0x1474 },
    { 1305, 0, AllowShort | 84, 0x14c8 },
    { 1312, 0, 16, 0x16c0 },
    { 1313, 0, 16, 0x16d0 },
    { 1314, 0, 8, 0x16e0 },
    { 1315, 0, 4, 0x16e8 },
    { 1316, 0, 4, 0x16ec },
    { 1317, 0, 48, 0x007c },
    { 1318, 0, 48, 0x00ac },
    { 1319, 0, 48, 0x00dc },
    { 1320, 0, 48, 0x010c },
    { 1321, 0, 48, 0x013c },
    { 1328, 0, 48, 0x016c },
    { 1329, 0, 48, 0x019c },
    { 1330, 0, 48, 0x01cc },
    { 1331, 0, 48, 0x01fc },
    { 1332, 0, 48, 0x022c },
    { 1333, 0, 48, 0x025c },
    { 1334, 0, AllowShort | 84, 0x1570 },
    { 1335, 0, AllowShort | 84, 0x15c4 },
    { 1336, 0, AllowShort | 84, 0x1618 },
    { 1337, 0, AllowShort | 84, 0x166c },
    { 1344, 0, 24, 0x1358 },
    { 1345, 0, 32, 0x1370 },
    { 1346, 0, 32, 0x1390 },
    { 1347, 0, 32, 0x13b0 },
    { 1348, 0, 24, 0x13d0 },
    { 1349, 0, 24, 0x13e8 },
    { 1350, 0, AllowShort | 84, 0x151c },
    { 1536, ReadAirTurbine, 2, 0x171a },
    { 1537, 0, 34, 0x3298 },
    { 1538, 0, 34, 0x32ba },
    { 1539, 0, 34, 0x32dc },
    { 1540, 0, 34, 0x32fe },
    { 1541, 0, 34, 0x3320 },
    { 1542, 0, 34, 0x3342 },
    { 4096, 0, Ignore, 0x0000 },
    { 4097, 0, 16, 0x3364 },
    { 4098, ReadEnginePositions, 2, 0x2378 },
    { 4099, 0, 48, 0x3374 },
    { 4100, ReadWheelContacts, 188, 0x1c04 },
    { 4101, ReadBodyContacts, 188, 0x1ef4 },
    { 4352, 0, Ignore, 0x0000 },
    { 4353, 0, 250, 0x30e6 },
    { 4505, ReadAirStations, 80, 0x174c },
    { 4608, 0, Ignore, 0x0000 },
    { 4609, 0, Ignore, 0x0000 },
    { 4610, 0, 4, 0x3294 },
    { 4611, 0, 36, 0x3270 },
    { 4612, ReadAirGeometry, 4, 0x16f0 },
    { 4613, ReadAirRecord4613, 2, 0x1708 },
    { 4614, ReadAirRecord4614, 2, 0x1712 },
    { 4864, 0, Ignore, 0x0000 },
    { 5120, 0, 64, 0x33a4 },
    { 5121, 0, 64, 0x33e4 },
    { 5122, 0, 128, 0x3424 },
    { 5123, 0, 104, 0x34a4 },
    { 5124, 0, 48, 0x350c },
};

// Original: SIM1.sim 0x22010100
// FUNCTION: SIM1 0x22010100
int FindAirRecord(unsigned id)
{
    unsigned low = 0, high = sizeof(g_airRecords) / sizeof(g_airRecords[0]);
    while (low < high) {
        unsigned mid = (low + high) / 2;
        if (id > g_airRecords[mid].id)
            low = mid + 1;
        else if (id < g_airRecords[mid].id)
            high = mid;
        else
            return mid;
    }
    return -1;
}

// Original: SIM1.sim 0x22010ba0
// FUNCTION: SIM1 0x22010ba0
void SetAirDefaults(AirFile* data)
{
    int i;
    for (i = 0; i < 8; ++i) {
        data->correction[i].count = 1;
        for (int j = 0; j < 5; ++j)
            data->correction[i].points[j].y = 1.0;
    }
    data->scales[0] = data->scales[1] = data->scales[2] = 1.0;
}

// Reconstruction-only bounds check for the original fixed-layout readers.
// Some legacy files carry only seven capacities in record 770. Retail still
// reads eleven words from the backing buffer, including subsequent data.
static unsigned ReaderExtent(unsigned id)
{
    switch (id) {
    case 769: return 12;
    case 770: return 44;
    case 788: return 2;
    case 1285: return sizeof(AirEngine);
    case 1296: return sizeof(AirPropeller);
    case 1536: return 84;
    case 4098: return 48;
    case 4100:
    case 4101: return 80;
    case 4505: return 15 * 56;
    case 4612: return 28;
    case 4613: return 18;
    case 4614: return 14;
    }
    return 0;
}

// Original: SIM1.sim 0x22010140
// FUNCTION: SIM1 0x22010140
int LoadAirFile(AIRCRAFT_CONTAINER* aircraft, AirFile* data)
{
    FS6API* api = (FS6API*)ImportTable.api.linkage;
    api->memory_set(data, 0, sizeof(*data));
    SetAirDefaults(data);
    char path[256];
    ((AircraftModels*)ImportTable.remaining[0].linkage)->getName(aircraft, 2, path, sizeof(path));
    AFILE* file;
    if (api->file_open(&file, path, TYPE_AIRCRAFT, OPEN_READ))
        return 0;

    unsigned long size, bytesRead = 0;
    void* buffer = 0;
    if (!api->file_size_get(file, &size) && api->memory_alloc(1, size, &buffer, 0))
        buffer = 0;
    int success = 0;
    if (buffer && (!api->file_read(file, buffer, size, &bytesRead) || bytesRead == size))
        success = 1;
    api->file_close(file);

    if (success) {
        unsigned short seen[sizeof(g_airRecords) / sizeof(g_airRecords[0])] = { 0 };
        unsigned cursor = 0;
        while (cursor < size) {
            if (size - cursor < 8) {
                success = 0;
                break;
            }
            const unsigned* header = (const unsigned*)((char*)buffer + cursor);
            unsigned id = header[0], length = header[1];
            cursor += 8;
            if (length > size - cursor) {
                success = 0;
                break;
            }
            int index = FindAirRecord(id);
            if (index >= 0 && !seen[index]) {
                const AirRecord& record = g_airRecords[index];
                unsigned capacity = record.sizeAndFlags & 0xffff;
                void* dest = (char*)data + record.offset;
                void* source = (char*)buffer + cursor;
                if (record.reader) {
                    if (ReaderExtent(id) > size - cursor || (id == 800 && length > capacity)) {
                        success = 0;
                        break;
                    }
                    record.reader(data, dest, source, length);
                } else if (!(record.sizeAndFlags & Ignore)) {
                    if (length > capacity || (length < capacity && !(record.sizeAndFlags & AllowShort)))
                        success = 0;
                    api->memory_copy(dest, source, min(length, capacity));
                }
                ++seen[index];
            }
            cursor += length;
        }
        // The piston and turbine descriptions are mutually exclusive.
        if (seen[84] && seen[131])
            success = 0;
    }
    if (buffer)
        api->memory_free(&buffer);
    return success;
}
