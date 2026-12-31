#include "facilities/map_facilities.h"

enum { AIRPORT_COUNT = 92, STATION_COUNT = 87, OUTLINE_POINT_COUNT = 15 };
enum { SEARCH_WIDTH = 2, HEAP_RETRY = 1, ZERO_INITIALIZE = 1 };

#define LATLON(latFraction, latWhole, lonFraction, lonWhole) \
    { 0, latFraction, latWhole }, { 0, lonFraction, lonWhole }

// GLOBAL: SYM_MAPPER 0x20a95338
MapAirport g_airports[AIRPORT_COUNT] = {
    { "GREENVILLE                            ", "US01357", LATLON(0x9a76, 0x0041dae6, 0x3a90, 0xc0712bc5), 0x662c2552UL },
    { "FRASCA FIELD                          ", "US01950", LATLON(0x8031, 0x004413b2, 0x91e5, 0xc147eecf), 0x2fa905f2UL },
    { "JOLIET PARK DISTRICT                  ", "US02486", LATLON(0xd71a, 0x004666e6, 0x0b3b, 0xc14c1455), 0xa6b8ed44UL },
    { "SCHAUMBURG REGIONAL                   ", "US02525", LATLON(0x6b40, 0x004733a7, 0xe115, 0xc159aea3), 0xc6e8a9b5UL },
    { "TAYLORVILLE MUNI                      ", "US02550", LATLON(0xe7b2, 0x004309ed, 0x8011, 0xc07a5fd4), 0x318e799eUL },
    { "DACY                                  ", "US02577", LATLON(0x9979, 0x0047e7ce, 0x7044, 0xc0f8cb49), 0xc3518a6eUL },
    { "HOWELL NEW LENOX                      ", "US02620", LATLON(0x9327, 0x00465680, 0x825e, 0xc17a664d), 0x04733195UL },
    { "APPLE CANYON                          ", "US02755", LATLON(0x1553, 0x0047fbb4, 0x0d95, 0xbfe13444), 0x2b89f97bUL },
    { "QUAD CITY INTL                        ", "US02802", LATLON(0x4f66, 0x004648e0, 0x2d57, 0xbfa3a9bc), 0xe4decd5bUL },
    { "CARTHAGE                              ", "US02949", LATLON(0x4553, 0x004482e0, 0x9c90, 0xbf2beb11), 0xcf26c2a2UL },
    { "ZELMER MEMORIAL AIRPARK INC           ", "US02997", LATLON(0x7ffe, 0x0042d85e, 0x9342, 0xc0019e41), 0xca6c5df4UL },
    { "ST LOUIS METRO EAST SHAFER FIELD      ", "US02999", LATLON(0x1cd5, 0x0041ae0b, 0x8760, 0xc0233eef), 0x6f870aa5UL },
    { "GREATER PEORIA REGIONAL               ", "US04461", LATLON(0x6ecf, 0x0044f477, 0xdcdc, 0xc037e0a6), 0xa69f093bUL },
    { "TRI TOWNSHIP                          ", "US05147", LATLON(0x08e2, 0x00474cfa, 0xe1bd, 0xbfebf9a1), 0xd6bc9156UL },
    { "DE KALB TAYLOR MUNI                   ", "US05659", LATLON(0x31c5, 0x004719f8, 0x42fb, 0xc0ea3b04), 0xb5e48aa9UL },
    { "WILLIAMSON COUNTY REGIONAL            ", "US06592", LATLON(0x09ac, 0x004004be, 0xf961, 0xc0b3f89e), 0x360e9d38UL },
    { "SPARTA COMMUNITY HUNTER FLD           ", "US08105", LATLON(0xde37, 0x0040aff8, 0x7c39, 0xc036d0cc), 0x1ab9a27fUL },
    { "CASEY MUNI                            ", "US10407", LATLON(0xa8e2, 0x0042a55c, 0x2bab, 0xc16b6186), 0x426bc29dUL },
    { "CARMI MUNI                            ", "US10867", LATLON(0x1f34, 0x004096c5, 0x758d, 0xc155aff4), 0x7c5f2b36UL },
    { "LAKE IN THE HILLS                     ", "US14552", LATLON(0x5096, 0x00479212, 0x88f1, 0xc1315439), 0x2c660bc9UL },
    { "POPLAR GROVE                          ", "US16466", LATLON(0xeffe, 0x0047c45a, 0x4c70, 0xc0d3d436), 0x9d984906UL },
    { "GALT                                  ", "US18703", LATLON(0x61c5, 0x0047e715, 0x1a06, 0xc127aba8), 0x9dffd92aUL },
    { "JACKSONVILLE MUNI                     ", "US24635", LATLON(0x3d08, 0x0043721d, 0xa62c, 0xbfd4d0a5), 0x63b1d270UL },
    { "MARSHALL COUNTY                       ", "US24652", LATLON(0xff66, 0x00458f4b, 0xc785, 0xc06fe822), 0x62a1f810UL },
    { "RANTOUL NATIONAL AVN CENTER           ", "US27233", LATLON(0x84bc, 0x0044537c, 0x3809, 0xc15232b9), 0x2dca0b47UL },
    { "PAXTON                                ", "US28596", LATLON(0x9fcb, 0x004496e4, 0x2752, 0xc154d3e2), 0xb4c7be44UL },
    { "VANDALIA MUNI                         ", "US28805", LATLON(0x5c70, 0x00421db4, 0xd16e, 0xc097667a), 0xcf87d9c6UL },
    { "ROBINSON MUNI                         ", "US29343", LATLON(0x3bd8, 0x004228eb, 0x16cf, 0xc1abdae3), 0x81c1da20UL },
    { "MERRILL C MEIGS                       ", "US30607", LATLON(0xb521, 0x0046fafa, 0xcdaa, 0xc1b37da3), 0xb62544c0UL },
    { "ST LOUIS DOWNTOWN  PARKS              ", "US32687", LATLON(0xe031, 0x004167fb, 0xd80e, 0xbfe36ddc), 0x2f2791c3UL },
    { "PONTIAC MUNI                          ", "US33591", LATLON(0xa35a, 0x00456517, 0xfa51, 0xc0fa4fa5), 0xe4b17e4cUL },
    { "WHITESIDE CO JOS H BITTORF            ", "US34143", LATLON(0x15b8, 0x0046c8b2, 0xf590, 0xc03af651), 0x422b0886UL },
    { "SKYDIVE CHICAGO                       ", "US37071", LATLON(0x8f99, 0x00462494, 0xd31a, 0xc0cfaeb0), 0xfaeafd32UL },
    { "COLES COUNTY MEMORIAL                 ", "US38826", LATLON(0x6063, 0x0042f173, 0x4d9a, 0xc1391dd0), 0xfbad2b77UL },
    { "CENTRALIA MUNI                        ", "US39913", LATLON(0x7a44, 0x00414f62, 0xc2e5, 0xc0a54e75), 0x949e7ad5UL },
    { "MT VERNON                             ", "US41503", LATLON(0x7457, 0x0040fc2e, 0xdc4e, 0xc0cfc894), 0x461cc5edUL },
    { "FLORA MUNI                            ", "US43512", LATLON(0x0f99, 0x00419080, 0x1f5b, 0xc119a9c9), 0x849d4424UL },
    { "GREATER BEARDSTOWN                    ", "US43720", LATLON(0xdf01, 0x0043c873, 0xe1c4, 0xbfb6865c), 0x8b164670UL },
    { "VERMILION COUNTY                      ", "US44160", LATLON(0x9817, 0x00442aba, 0x9cbd, 0xc1b5c42e), 0xb3deb9f1UL },
    { "MT STERLING MUNI                      ", "US44537", LATLON(0x171a, 0x0043ceb9, 0xf625, 0xbf6d9b1e), 0x536fe1a8UL },
    { "OLNEY NOBLE                           ", "US46222", LATLON(0x5424, 0x0041a938, 0x0207, 0xc14bfa71), 0xbe22a397UL },
    { "CAPITAL                               ", "US47172", LATLON(0x81f8, 0x00439061, 0xde8e, 0xc03ab597), 0xb89f97a1UL },
    { "CLOW INTERNATIONAL                    ", "US47938", LATLON(0x1f66, 0x0046b451, 0x1050, 0xc1549328), 0xdfc3518bUL },
    { "GREATER KANKAKEE                      ", "US48027", LATLON(0xd489, 0x0045a691, 0x6aa0, 0xc1883464), 0xafa5c970UL },
    { "INGERSOLL                             ", "US51009", LATLON(0x3f66, 0x0044cbf3, 0x4129, 0xbff2a66c), 0x50dbaabeUL },
    { "GREATER ROCKFORD                      ", "US51500", LATLON(0x4521, 0x00478d7d, 0xb07d, 0xc0a51aad), 0xf2791c32UL },
    { "CENTRAL ILLINOIS REGIONAL             ", "US52491", LATLON(0x6914, 0x0044a409, 0xfa57, 0xc0c4dc60), 0xc59e8e40UL },
    { "LAWRENCEVILLE VINCENNES INT           ", "US53479", LATLON(0x0780, 0x0041bb11, 0x3c1b, 0xc1b4b454), 0x49c0d738UL },
    { "MORRIS MUNI J R WASHBURN              ", "US54969", LATLON(0x222a, 0x00463ede, 0x555d, 0xc11fe211), 0x7a25926cUL },
    { "FAIRFIELD MUNI                        ", "US55040", LATLON(0x5fcc, 0x0041144c, 0xba9a, 0xc120fedd), 0xc83fb72fUL },
    { "MC HENRY FARMS                        ", "US57438", LATLON(0xdb73, 0x0047dc78, 0xc4c4, 0xc131fc83), 0xba850b4eUL },
    { "LITCHFIELD MUNI                       ", "US57571", LATLON(0xafcc, 0x00426a27, 0x0c92, 0xc03b370c), 0x7723525aUL },
    { "SOUTHERN ILLINOIS                     ", "US57859", LATLON(0x2bd8, 0x00400fb7, 0x6853, 0xc0882deb), 0x56e02ae2UL },
    { "PINCKNEYVILLE DU QUOIN                ", "US58924", LATLON(0x8b0e, 0x0040664b, 0x6a46, 0xc074822a), 0xf9a0e1bdUL },
    { "SCHERTZ FIELD                         ", "US59875", LATLON(0x47e5, 0x0044a6ee, 0x2147, 0xc13b714d), 0xddc3f9d5UL },
    { "DU PAGE                               ", "US60406", LATLON(0x25eb, 0x00470fd7, 0x5a31, 0xc13ee196), 0x8e257888UL },
    { "AURORA MUNI                           ", "US61294", LATLON(0xea11, 0x0046d4df, 0xd409, 0xc11605b7), 0xa6852532UL },
    { "CAMPBELL                              ", "US62248", LATLON(0xe4ee, 0x0047c551, 0xad40, 0xc15ebd2d), 0x86f0c0f8UL },
    { "LANDINGS CONDOMINIUM                  ", "US62359", LATLON(0x2d3a, 0x00477675, 0x5ba9, 0xc122c3f4), 0xf35ba782UL },
    { "DECATUR                               ", "US64030", LATLON(0xf0fb, 0x00438c47, 0x6943, 0xc0ce84f2), 0x76e91145UL },
    { "HARRISBURG RALEIGH                    ", "US66541", LATLON(0x85eb, 0x00401e2f, 0xebc7, 0xc10837a0), 0xb8318e7aUL },
    { "ST LOUIS REGIONAL                     ", "US67019", LATLON(0x2cd5, 0x0041f26a, 0x08ba, 0xbff7a804), 0xe38e38e3UL },
    { "CAIRO REGIONAL                        ", "US67362", LATLON(0x4d6d, 0x003ed9d0, 0x82b9, 0xc08e1887), 0x5ba78195UL },
    { "MT HAWLEY AUXILIARY                   ", "US71227", LATLON(0xe22a, 0x00452d61, 0x058b, 0xc04663fa), 0xd2b768e8UL },
    { "CHICAGO MIDWAY                        ", "US73033", LATLON(0xdf66, 0x0046db62, 0x74ca, 0xc199320a), 0xfed64197UL },
    { "MT CARMEL MUNI                        ", "US73418", LATLON(0xd61e, 0x004176d0, 0x2e8d, 0xc19e0ccc), 0x2dca0b47UL },
    { "ROCHELLE MUNI KORITZ FIELD            ", "US74184", LATLON(0x89ac, 0x004709ee, 0xa8fa, 0xc0a7d5ba), 0xbef83ce3UL },
    { "METROPOLIS MUNI                       ", "US74843", LATLON(0xed08, 0x003f0ede, 0xd5c1, 0xc0e36763), 0xe4ebbf60UL },
    { "ALBERTUS                              ", "US75742", LATLON(0xcc3d, 0x0047a331, 0x08ee, 0xc04c0ddc), 0xc56ac62dUL },
    { "MEADOW CREEK                          ", "US76705", LATLON(0x9cd5, 0x0046421f, 0x8d03, 0xc193d5d4), 0xe868fa9eUL },
    { "ILLINOIS VALLEY REGIONAL              ", "US77805", LATLON(0xb096, 0x00461ee9, 0xce86, 0xc09a2e79), 0xa348a40bUL },
    { "PALWAUKEE MUNI                        ", "US80068", LATLON(0xbd07, 0x004769ea, 0xcdb0, 0xc17e0a5e), 0x48909fccUL },
    { "SCOTT AFB                             ", "US80466", LATLON(0x4e9c, 0x00415b90, 0xa281, 0xc01b1aba), 0x9c75039dUL },
    { "DIXON MUNI CHAS R WALGREEN            ", "US80603", LATLON(0x7193, 0x0046f020, 0xd7c1, 0xc064d518), 0x356ccbfeUL },
    { "LEWIS UNIVERSITY                      ", "US80648", LATLON(0x32f5, 0x00468e55, 0x8b58, 0xc15b8d9e), 0xc00e9046UL },
    { "SALEM LECKRONE                        ", "US84388", LATLON(0x1a11, 0x00418737, 0x0c44, 0xc0bc9e48), 0x619896b2UL },
    { "LANSING MUNI                          ", "US84645", LATLON(0x687c, 0x0046708c, 0xb5ec, 0xc1c14bba), 0x589ec881UL },
    { "GALESBURG MUNICIPAL                   ", "US85571", LATLON(0xdb73, 0x00456b5c, 0x1a33, 0xbfb184c5), 0x3e2c5919UL },
    { "PEKIN MUNI                            ", "US85963", LATLON(0x5e37, 0x0044a7c6, 0x1a60, 0xc03b5de2), 0x23da46bfUL },
    { "WAUKEGAN REGIONAL                     ", "US86288", LATLON(0x83bf, 0x0047ef48, 0x0ce6, 0xc1845c8b), 0x4c3b2a1aUL },
    { "MACOMB MUNI                           ", "US86692", LATLON(0x3dd2, 0x0044b5c3, 0xc20f, 0xbf892a5a), 0xaa08d971UL },
    { "FRANKFORT                             ", "US86789", LATLON(0x9e37, 0x00465589, 0xc20f, 0xc1892a5a), 0x79febc5eUL },
    { "SHELBY COUNTY                         ", "US87444", LATLON(0x1063, 0x0042d426, 0xb92f, 0xc0d235f5), 0x395e8965UL },
    { "CHICAGO OHARE INTL                    ", "US89532", LATLON(0x1d07, 0x00472f50, 0x9fac, 0xc17d88ea), 0xd88e99fbUL },
    { "KEWANEE MUNI                          ", "US89848", LATLON(0xeecf, 0x0045dee1, 0x6d3b, 0xc006d3a1), 0x73ac901fUL },
    { "EDGAR COUNTY                          ", "US90054", LATLON(0x0e37, 0x004351eb, 0xbdaf, 0xc1a80ffb), 0x82840865UL },
    { "QUINCY MUNI BALDWIN FIELD             ", "US90372", LATLON(0x538c, 0x00454a90, 0x73bb, 0xbe5e1b5c), 0xa794ff91UL },
    { "CASA DE AERO PARK                     ", "US91595", LATLON(0x9193, 0x004778de, 0xa6c1, 0xc1077572), 0x39244850UL },
    { "EFFINGHAM COUNTY MEMORIAL             ", "US91822", LATLON(0xb817, 0x0042425c, 0xe8df, 0xc10aff9f), 0xfd585e0fUL },
    { "LOGAN COUNTY                          ", "US95445", LATLON(0x8096, 0x0044193e, 0x163b, 0xc0793616), 0xd379972dUL },
    { "PITTSFIELD PENSTONE MUNI              ", "US97859", LATLON(0x7ba6, 0x004337a1, 0x944b, 0xbf722834), 0xe93e93e9UL },
    { "UNIV OF ILLINOIS WILLARD              ", "US98574", LATLON(0xf74d, 0x0043e507, 0x726a, 0xc1398560), 0x262dc393UL },
};

// GLOBAL: SYM_MAPPER 0x20a97728
OutlinePoint g_outlinePoints[OUTLINE_POINT_COUNT] = {
    { LATLON(0xeb4c, 0x0043e8d7, 0x9056, 0xc137a4f8) },
    { LATLON(0x750c, 0x0043e998, 0x0a24, 0xc137f6d0) },
    { LATLON(0x7a85, 0x0043e96d, 0x77a1, 0xc138c033) },
    { LATLON(0x4081, 0x0043e808, 0xf080, 0xc139918d) },
    { LATLON(0x39b0, 0x0043e7d2, 0x5415, 0xc13a67ea) },
    { LATLON(0x65f4, 0x0043e918, 0x9704, 0xc13b0e3c) },
    { LATLON(0xd4a6, 0x0043e794, 0x8423, 0xc13bf069) },
    { LATLON(0x3321, 0x0043e68f, 0x85e4, 0xc13b7c5d) },
    { LATLON(0xe0bd, 0x0043e27c, 0xdc55, 0xc13cb456) },
    { LATLON(0xac58, 0x0043e120, 0x5d02, 0xc13cd354) },
    { LATLON(0x07df, 0x0043dff0, 0xb820, 0xc13c4a3c) },
    { LATLON(0xc389, 0x0043e2bf, 0x0f99, 0xc13ac075) },
    { LATLON(0xfef9, 0x0043e2d1, 0x5441, 0xc1399674) },
    { LATLON(0xab2b, 0x0043e0cf, 0x0b57, 0xc1389144) },
    { LATLON(0x57bc, 0x0043e211, 0x9f84, 0xc137d30b) },
};

// GLOBAL: SYM_MAPPER 0x20a97818
MapOutline g_airportOutline = {
    "UNIV OF ILLINOIS WILLARD              ", OUTLINE_POINT_COUNT, g_outlinePoints, { 0, 0 }
};

// GLOBAL: SYM_MAPPER 0x20a97868
MapStation g_stations[STATION_COUNT] = {
    { LATLON(0x9489, 0x0045cda3, 0x7cf5, 0xc028c1fb), "AAA ", 5 },
    { LATLON(0x8096, 0x00437cf7, 0x7615, 0xc0f33b4b), "AJG ", 5 },
    { LATLON(0x3b73, 0x0042bfa6, 0xbfdc, 0xbfb356cd), "AL  ", 5 },
    { LATLON(0xe4bc, 0x00410b7e, 0x970d, 0xc0b013d3), "BDD ", 5 },
    { LATLON(0x90c8, 0x00476dc6, 0x9761, 0xbff93952), "BDF ", 2 },
    { LATLON(0x19ac, 0x004181ab, 0xe149, 0xbfae147b), "BEE ", 5 },
    { LATLON(0x22c2, 0x00429d86, 0x421f, 0xc0038a2e), "BIB ", 2 },
    { LATLON(0xb7e5, 0x00437824, 0x3498, 0xbfb76f61), "BL  ", 5 },
    { LATLON(0x03bf, 0x004704de, 0xc98b, 0xbfbbe292), "BMI ", 4 },
    { LATLON(0x6e69, 0x00489895, 0x7a8e, 0xbffe8896), "BOZ ", 5 },
    { LATLON(0x935a, 0x004520b8, 0x136c, 0xbfa63101), "CAP ", 2 },
    { LATLON(0x861e, 0x00481090, 0xd0da, 0xc164c1ad), "CGT ", 2 },
    { LATLON(0x0d08, 0x0040d02b, 0x1077, 0xc013df8a), "CIR ", 5 },
    { LATLON(0xd71a, 0x0045ca9f, 0x8e74, 0xbfad2b77), "CJ  ", 5 },
    { LATLON(0x0553, 0x00467ec7, 0x9bf5, 0xc02eb989), "CM  ", 5 },
    { LATLON(0x5f01, 0x00441697, 0x6434, 0xc09092da), "CMI ", 2 },
    { LATLON(0xb063, 0x0041d632, 0x1bf1, 0xbf49732c), "CP  ", 5 },
    { LATLON(0xea43, 0x004773ec, 0x6c1e, 0xbf36a37d), "CTK ", 5 },
    { LATLON(0x3fcc, 0x00426063, 0xddb8, 0xc11e917c), "CUL ", 5 },
    { LATLON(0xa160, 0x00437486, 0x2d1c, 0xbf84b729), "CVM ", 5 },
    { LATLON(0x49ac, 0x00438756, 0xcdb7, 0xc1489719), "CZB ", 5 },
    { LATLON(0x8b40, 0x0044af02, 0xa97c, 0xc07ad456), "DE  ", 5 },
    { LATLON(0x6a11, 0x004415a0, 0x2580, 0xc05d3f4a), "DEC ", 2 },
    { LATLON(0xe71a, 0x0049b8a8, 0x08ad, 0xc0628e8e), "DKB ", 5 },
    { LATLON(0x3553, 0x00461356, 0x2a7b, 0xc13b8b31), "DNV ", 2 },
    { LATLON(0x2fcb, 0x004836ca, 0x91aa, 0xc128fc3c), "DPA ", 4 },
    { LATLON(0xfc0b, 0x0041b67b, 0xd61c, 0xbff7199d), "ENL ", 2 },
    { LATLON(0x1031, 0x00467b0a, 0x7d56, 0xc10700f0), "EON ", 2 },
    { LATLON(0x087c, 0x00460ee0, 0x32b3, 0xbf603498), "EZI ", 5 },
    { LATLON(0xfcd5, 0x0049b12e, 0x0c58, 0xc01c4479), "FEP ", 5 },
    { LATLON(0x9c3d, 0x0041f3dc, 0x394c, 0xc0e1af3f), "FOA ", 5 },
    { LATLON(0xd6b5, 0x004353f7, 0x5192, 0xc0716c7f), "FWC ", 5 },
    { LATLON(0xc650, 0x0046176f, 0xa480, 0xbf9c886f), "GBG ", 4 },
    { LATLON(0x91f8, 0x0041ffeb, 0x87a1, 0xc00cbe3d), "GRE ", 5 },
    { LATLON(0x8b73, 0x004722e4, 0x1338, 0xc151cb29), "HK  ", 5 },
    { LATLON(0x6dd2, 0x004582e0, 0xab54, 0xc13cf5a9), "HMJ ", 5 },
    { LATLON(0x44bc, 0x00420972, 0x386a, 0xc03071ae), "HSB ", 5 },
    { LATLON(0xff34, 0x0047615a, 0xe5b6, 0xc1244850), "IA  ", 5 },
    { LATLON(0x2947, 0x0047db44, 0x9efd, 0xc120b131), "ID  ", 5 },
    { LATLON(0x235a, 0x004516f4, 0xf4ee, 0xbf73380e), "IJX ", 4 },
    { LATLON(0x66b5, 0x0046f3dd, 0xb427, 0xc05ed098), "IKK ", 4 },
    { LATLON(0x425d, 0x004320b8, 0xee95, 0xbfdb3cb5), "JD  ", 5 },
    { LATLON(0x6424, 0x0048a4a4, 0x88b7, 0xc11261a6), "JOT ", 2 },
    { LATLON(0x9c0b, 0x0044fe79, 0x12ca, 0xbede72be), "JZY ", 5 },
    { LATLON(0xbecf, 0x0045ae0b, 0x9aff, 0xc01dd5c7), "LQ  ", 5 },
    { LATLON(0x66e8, 0x004521ce, 0x98d2, 0xc0128ef5), "LTD ", 5 },
    { LATLON(0xd9de, 0x004247c9, 0x8966, 0xc16f395f), "LWV ", 4 },
    { LATLON(0x9d3a, 0x0040c92c, 0xb344, 0xbfad9307), "MD  ", 5 },
    { LATLON(0xd22a, 0x00475a1e, 0x7106, 0xc0b54933), "ME  ", 5 },
    { LATLON(0x0521, 0x0048ed1d, 0x6930, 0xbf6edec1), "ML  ", 5 },
    { LATLON(0xd424, 0x00446877, 0x98f9, 0xc0d1db57), "MT  ", 5 },
    { LATLON(0x4b73, 0x0044d8da, 0x8b24, 0xc10727c6), "MTO ", 4 },
    { LATLON(0xf193, 0x0041237d, 0x0e3d, 0xc0737f42), "MW  ", 5 },
    { LATLON(0x3817, 0x0040bbab, 0x16c9, 0xbfe14e28), "MWA ", 4 },
    { LATLON(0x7c70, 0x004824f1, 0xc95e, 0xc1320975), "MX  ", 5 },
    { LATLON(0xd35a, 0x0046ce7b, 0x4be8, 0xbf3648df), "MZV ", 2 },
    { LATLON(0x9e9c, 0x0048cc31, 0x1fd0, 0xc1578eef), "OBK ", 2 },
    { LATLON(0xc38c, 0x0047c570, 0x0eab, 0xc0e6d7ad), "OH  ", 5 },
    { LATLON(0x422a, 0x0041e564, 0xd25e, 0xc0ddbd81), "OLY ", 5 },
    { LATLON(0xcd6d, 0x0048501c, 0xfbc8, 0xc0de3203), "OR  ", 5 },
    { LATLON(0x99de, 0x0047ed5a, 0x33f0, 0xc1252463), "ORD ", 4 },
    { LATLON(0x03f1, 0x0045cf16, 0x9501, 0xbf998ca8), "PI  ", 5 },
    { LATLON(0x3424, 0x00473b40, 0xc2cb, 0xbf7b1b89), "PIA ", 2 },
    { LATLON(0x3553, 0x0041cd65, 0x00ca, 0xbf870aa6), "PJY ", 5 },
    { LATLON(0x8424, 0x0049c9a9, 0x66f6, 0xbfce7e79), "PLL ", 4 },
    { LATLON(0xc8e2, 0x004466a8, 0x745c, 0xc125d99f), "PLX ", 5 },
    { LATLON(0x071a, 0x0045fb76, 0xd5c1, 0xc0e36763), "PNT ", 4 },
    { LATLON(0x0d3a, 0x00447c9b, 0x47a2, 0xbe7f616c), "PPQ ", 5 },
    { LATLON(0x0489, 0x0045d768, 0x4c29, 0xc11fc82d), "PRG ", 5 },
    { LATLON(0x5780, 0x004756dd, 0x64f7, 0xc04d10c4), "RBS ", 4 },
    { LATLON(0xff99, 0x0049d802, 0x464b, 0xbf903eb5), "RF  ", 5 },
    { LATLON(0x084a, 0x0049197d, 0xab4e, 0xbf7268ee), "RFD ", 2 },
    { LATLON(0xaf99, 0x00426761, 0x1fa9, 0xc098428d), "RSV ", 4 },
    { LATLON(0x1adb, 0x0041924f, 0x0818, 0xc12fe9c1), "SAM ", 4 },
    { LATLON(0x722a, 0x0042b281, 0x676a, 0xc00c639f), "SAR ", 5 },
    { LATLON(0xb553, 0x00435416, 0xe19d, 0xbef739fa), "SKE ", 3 },
    { LATLON(0x2489, 0x004352c3, 0x56a1, 0xc0af5e97), "SLO ", 5 },
    { LATLON(0x2f66, 0x00448794, 0x3d58, 0xbf79a41f), "SP  ", 5 },
    { LATLON(0x19ac, 0x0043f2c7, 0x8533, 0xc017f81d), "SYZ ", 5 },
    { LATLON(0x4947, 0x004381ca, 0x3ebc, 0xbffde04c), "TAZ ", 5 },
    { LATLON(0x6683, 0x0042ab26, 0xb3b9, 0xbfeb782d), "TOY ", 2 },
    { LATLON(0x838c, 0x004a5d9e, 0x44da, 0xc176e912), "UG  ", 5 },
    { LATLON(0x4096, 0x00444050, 0xb510, 0xbeda9ae4), "UI  ", 5 },
    { LATLON(0x55eb, 0x0046081f, 0xb524, 0xbe3a4115), "UIN ", 2 },
    { LATLON(0xabd8, 0x00440784, 0x5969, 0xbfb7d6f1), "VLA ", 2 },
    { LATLON(0x0979, 0x00430f5b, 0x85a8, 0xc055dd43), "VNN ", 4 },
    { LATLON(0x39ac, 0x0046eca1, 0x464b, 0xbf903eb5), "VYS ", 5 },
};

#undef LATLON

// Both passes use strict latitude bounds in whole map units.
// Original: SYM_MAPPER.DLL 0x20a92f00
// FUNCTION: SYM_MAPPER 0x20a92f00
void SelectAirports(MAP_DATA* map, double scale, unsigned long* count)
{
    MapAirport* airport;
    MapAirport* destination;
    unsigned long selected = 0;
    unsigned i;
    unsigned long copied;
    long delta;

    for (i = 0; i < AIRPORT_COUNT; ++i) {
        delta = g_airports[i].latitude.i - map->center_location.lat.i;
        if (delta < map->search_bound * SEARCH_WIDTH && delta > -map->search_bound * SEARCH_WIDTH)
            ++selected;
    }
    *count = selected;
    if (selected) {
        ImportTable.api.link->memory_alloc(HEAP_RETRY, selected * sizeof(MapAirport),
                                           (void**)&map->airports_buffer, ZERO_INITIALIZE);
        *count = selected;
        destination = (MapAirport*)map->airports_buffer;
        copied = 0;
        for (airport = g_airports; airport < g_airports + AIRPORT_COUNT; ++airport) {
            delta = airport->latitude.i - map->center_location.lat.i;
            if (delta < map->search_bound * SEARCH_WIDTH && delta > -map->search_bound * SEARCH_WIDTH) {
                ImportTable.api.link->memory_copy(destination, airport, sizeof(MapAirport));
                ++destination;
                if (++copied >= map->airports_buffer_size)
                    break;
            }
        }
    }
}

// Original: SYM_MAPPER.DLL 0x20a92fc0
// FUNCTION: SYM_MAPPER 0x20a92fc0
void SelectStations(MAP_DATA* map, double scale, unsigned long* count)
{
    MapStation* station;
    MapStation* destination;
    unsigned long selected = 0;
    unsigned i;
    unsigned long copied;
    long delta;

    for (i = 0; i < STATION_COUNT; ++i) {
        delta = g_stations[i].latitude.i - map->center_location.lat.i;
        if (delta < map->search_bound * SEARCH_WIDTH && delta > -map->search_bound * SEARCH_WIDTH)
            ++selected;
    }
    *count = selected;
    if (selected) {
        ImportTable.api.link->memory_alloc(HEAP_RETRY, selected * sizeof(MapStation),
                                           (void**)&map->vors_buffer, ZERO_INITIALIZE);
        *count = selected;
        destination = (MapStation*)map->vors_buffer;
        copied = 0;
        // Retail tests the corresponding airport here. If fewer stations
        // pass this test, the rest of the allocated buffer stays zero.
        for (i = 0, station = g_stations; i < STATION_COUNT; ++i, ++station) {
            delta = g_airports[i].latitude.i - map->center_location.lat.i;
            if (delta < map->search_bound * SEARCH_WIDTH && delta > -map->search_bound * SEARCH_WIDTH) {
                ImportTable.api.link->memory_copy(destination, station, sizeof(MapStation));
                ++destination;
                if (++copied >= map->vors_buffer_size)
                    break;
            }
        }
    }
}

// Original: SYM_MAPPER.DLL 0x20a93090
// FUNCTION: SYM_MAPPER 0x20a93090
void AngleToDouble(const SIF48* angle, double* value)
{
    *value = angle->i - angle->f * (-1.0 / 65536.0);
}

// Each edge clips in integer pixels. Retail truncates the slope before
// multiplying by the distance to the edge, so shallow lines can flatten.

// Original: SYM_MAPPER.DLL 0x20a930c0
// FUNCTION: SYM_MAPPER 0x20a930c0
int ClipLeft(int* fromX, int* fromY, int* toX, int* toY, int left)
{
    int a = *fromX;
    int b = *toX;
    int start, end;

    if (a == b && a < left)
        return 1;
    start = *fromY;
    end = *toY;
    if (start == end) {
        if (a < left && b < left)
            return 1;
        if (a < left) {
            *fromX = left;
            return 0;
        }
        if (b < left) {
            *toX = left;
            return 0;
        }
    } else {
        if (a < left && b < left)
            return 1;
        if (a < left) {
            *fromY = (end - start) / (b - a) * (left - a) + start;
            *fromX = left;
            return 0;
        }
        if (b < left) {
            *toY = (start - end) / (a - b) * (left - b) + end;
            *toX = left;
        }
    }
    return 0;
}

// Original: SYM_MAPPER.DLL 0x20a93190
// FUNCTION: SYM_MAPPER 0x20a93190
int ClipTop(int* fromX, int* fromY, int* toX, int* toY, int top)
{
    int a = *fromY;
    int b = *toY;
    int start, end;

    if (a == b && a < top)
        return 1;
    start = *fromX;
    end = *toX;
    if (start == end) {
        if (a < top && b < top)
            return 1;
        if (a < top) {
            *fromY = top;
            return 0;
        }
        if (b < top) {
            *toY = top;
            return 0;
        }
    } else {
        if (a < top && b < top)
            return 1;
        if (a < top) {
            *fromX = (end - start) / (b - a) * (top - a) + start;
            *fromY = top;
            return 0;
        }
        if (b < top) {
            *toX = (start - end) / (a - b) * (top - b) + end;
            *toY = top;
        }
    }
    return 0;
}

// Original: SYM_MAPPER.DLL 0x20a93260
// FUNCTION: SYM_MAPPER 0x20a93260
int ClipRight(int* fromX, int* fromY, int* toX, int* toY, int right)
{
    int a = *fromX;
    int b = *toX;
    int start, end;

    if (a == b && a > right)
        return 1;
    start = *fromY;
    end = *toY;
    if (start == end) {
        if (a > right && b > right)
            return 1;
        if (a > right) {
            *fromX = right;
            return 0;
        }
        if (b > right) {
            *toX = right;
            return 0;
        }
    } else {
        if (a > right && b > right)
            return 1;
        if (a > right) {
            *fromY = (end - start) / (b - a) * (right - a) + start;
            *fromX = right;
            return 0;
        }
        if (b > right) {
            *toY = (start - end) / (a - b) * (right - b) + end;
            *toX = right;
        }
    }
    return 0;
}

// Original: SYM_MAPPER.DLL 0x20a93330
// FUNCTION: SYM_MAPPER 0x20a93330
int ClipBottom(int* fromX, int* fromY, int* toX, int* toY, int bottom)
{
    int a = *fromY;
    int b = *toY;
    int start, end;

    if (a == b && a > bottom)
        return 1;
    start = *fromX;
    end = *toX;
    if (start == end) {
        if (a > bottom && b > bottom)
            return 1;
        if (a > bottom) {
            *fromY = bottom;
            return 0;
        }
        if (b > bottom) {
            *toY = bottom;
            return 0;
        }
    } else {
        if (a > bottom && b > bottom)
            return 1;
        if (a > bottom) {
            *fromX = (end - start) / (b - a) * (bottom - a) + start;
            *fromY = bottom;
            return 0;
        }
        if (b > bottom) {
            *toX = (start - end) / (a - b) * (bottom - b) + end;
            *toY = bottom;
        }
    }
    return 0;
}

// Original: SYM_MAPPER.DLL 0x20a93400
// FUNCTION: SYM_MAPPER 0x20a93400
int ClipLine(int* fromX, int* fromY, int* toX, int* toY, int left, int top, int right, int bottom)
{
    int rejected = 0;

    // Retail jumps from each rejected edge to the shared return at 0x20a9346a.
    rejected |= ClipLeft(fromX, fromY, toX, toY, left);
    if (rejected)
        goto done;
    rejected = ClipTop(fromX, fromY, toX, toY, top);
    if (rejected)
        goto done;
    rejected |= ClipRight(fromX, fromY, toX, toY, right);
    if (rejected)
        goto done;
    rejected = ClipBottom(fromX, fromY, toX, toY, bottom);
done:
    return rejected;
}
