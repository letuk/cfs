#include "database/database.h"

// Northern borders of the latitude cells at 8 grid bits in 1/128 meters. A cell is
// as high as it is wide: from the border b the next one is 20037500 * cos(b / r)
// away with r = 128 * 40007000 / (2 * pi).
// GLOBAL: FE 0x20740f3c
static long g_latitudeBands[257] = {
    0, 20037500, 40068945, 60082234, 80065312, 100006202, 119893045, 139714131, 159457934,
    179113149, 198668715, 218113851, 237438080, 256631258, 275683592, 294585667, 313328461, 331903361,
    350302181, 368517167, 386541012, 404366862, 421988315, 439399431, 456594727, 473569174, 490318198,
    506837673, 523123909, 539173650, 554984060, 570552713, 585877580, 600957016, 615789749, 630374860,
    644711773, 658800235, 672640305, 686232335, 699576956, 712675060, 725527786, 738136503, 750502797,
    762628454, 774515445, 786165913, 797582160, 808766631, 819721903, 830450674, 840955746, 851240020,
    861306482, 871158191, 880798275, 890229914, 899456340, 908480822, 917306659, 925937180, 934375725,
    942625652, 950690321, 958573092, 966277323, 973806362, 981163541, 988352177, 995375565, 1002236976,
    1008939654, 1015486812, 1021881630, 1028127255, 1034226797, 1040183327, 1045999875, 1051679431, 1057224943,
    1062639315, 1067925405, 1073086028, 1078123952, 1083041900, 1087842548, 1092528525, 1097102413, 1101566747,
    1105924017, 1110176663, 1114327080, 1118377617, 1122330576, 1126188214, 1129952742, 1133626325, 1137211086,
    1140709101, 1144122405, 1147452989, 1150702799, 1153873745, 1156967690, 1159986459, 1162931837, 1165805569,
    1168609362, 1171344884, 1174013766, 1176617604, 1179157955, 1181636342, 1184054253, 1186413143, 1188714432,
    1190959508, 1193149727, 1195286413, 1197370861, 1199404333, 1201388062, 1203323255, 1205211087, 1207052708,
    1208849238, 1210601774, 1212311384, 1213979112, 1215605977, 1217192974, 1218741073, 1220251223, 1221724348,
    1223161351, 1224563114, 1225930496, 1227264337, 1228565456, 1229834652, 1231072706, 1232280378, 1233458412,
    1234607532, 1235728446, 1236821844, 1237888400, 1238928770, 1239943596, 1240933503, 1241899102, 1242840988,
    1243759742, 1244655932, 1245530110, 1246382816, 1247214576, 1248025905, 1248817302, 1249589258, 1250342248,
    1251076739, 1251793183, 1252492025, 1253173695, 1253838616, 1254487198, 1255119843, 1255736941, 1256338875,
    1256926016, 1257498729, 1258057367, 1258602275, 1259133792, 1259652245, 1260157957, 1260651239, 1261132397,
    1261601729, 1262059525, 1262506069, 1262941638, 1263366500, 1263780919, 1264185151, 1264579447, 1264964052,
    1265339202, 1265705130, 1266062064, 1266410223, 1266749824, 1267081077, 1267404188, 1267719355, 1268026775,
    1268326637, 1268619128, 1268904429, 1269182717, 1269454163, 1269718936, 1269977200, 1270229115, 1270474838,
    1270714519, 1270948308, 1271176350, 1271398786, 1271615753, 1271827386, 1272033817, 1272235172, 1272431578,
    1272623155, 1272810022, 1272992295, 1273170087, 1273343509, 1273512666, 1273677665, 1273838608, 1273995594,
    1274148720, 1274298082, 1274443772, 1274585880, 1274724494, 1274859701, 1274991584, 1275120224, 1275245701,
    1275368094, 1275487478, 1275603927, 1275717512, 1275828306, 1275936375, 1276041788, 1276144609, 1276244902,
    1276342729, 1276438151, 1276531228, 1276622016, 1276710572, 1276796951, 1276881206, 1276963389, 1277043553,
    1277121745, 1277198015, 1277272410, 1277344976, 1277415758
};

// Cell number of a latitude, negative in the southern hemisphere. Bands are halved
// linearly for more than 8 bits.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073324a
// FUNCTION: FE 0x2073324a
int LatitudeToCell(const long* latitude, unsigned short bits)
{
    const bool south = *latitude < 0;
    const long distance = (south ? -*latitude : *latitude) << 7;

    int cell = 0;
    while (g_latitudeBands[cell + 1] - distance < 0)
        ++cell;

    long border = g_latitudeBands[cell];
    unsigned long height = g_latitudeBands[cell + 1] - border;
    for (short remaining = bits - 8; --remaining >= 0; ) {
        cell += cell;
        height >>= 1;
        border += height;
        if (distance - border < 0)
            border -= height;
        else
            ++cell;
    }
    return south ? ~cell : cell;
}

// Latitude of the border between cell index - 1 and cell index.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207332b6
// FUNCTION: FE 0x207332b6
void CellToLatitude(short index, unsigned short bits, SIF48* latitude)
{
    const unsigned short cell = index < 0 ? -index : index;
    const int shift = (bits - 8) & 0x1f;
    const unsigned band = cell >> shift;
    const unsigned short part = (unsigned short)((unsigned short)(cell - (band << shift)) << ((23 - bits) & 0x1f));
    const unsigned long height = g_latitudeBands[band + 1] - g_latitudeBands[band];

    unsigned __int64 value = (unsigned __int64)height * part * 2;
    value += (unsigned __int64)(unsigned long)g_latitudeBands[band] << 16;
    value <<= 9;
    if (index < 0)
        value = 0 - value;
    latitude->i = (long)(value >> 32);
    latitude->f = (unsigned short)(value >> 16);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20733348
// FUNCTION: FE 0x20733348
unsigned LongitudeToCell(const unsigned long* longitude, unsigned short bits)
{
    return (*longitude >> 16) >> ((16 - bits) & 0x1f);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20733369
// FUNCTION: FE 0x20733369
void CellToLongitude(unsigned short index, unsigned short bits, ANGL48* longitude)
{
    longitude->hi = (unsigned long)index << ((16 - bits) & 0x1f) << 16;
    longitude->lo = 0;
}

// Bounds of the square with the given radius in meters around a position.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20733397
// FUNCTION: FE 0x20733397
void SetSearchBounds(const LATLONALT* position, int radius, BOUNDBOX* bounds)
{
    SIF48 distance;
    ANGL48 width;

    bounds->N = position->lat.i + radius;
    bounds->S = position->lat.i - radius;
    distance.f = 0;
    distance.i = radius;
    ImportTable.utilities.link->metersToLongitude(&distance, &position->lat, &width);
    bounds->E = position->lon.hi + width.hi;
    bounds->W = position->lon.hi - width.hi;
}
