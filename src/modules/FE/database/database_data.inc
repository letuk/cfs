; Variables of the scenery database. Retail keeps them in one segment without
; alignment. Names and types are reconstructions.

PUBLIC g_calculation, g_angleScale, g_frequencyEntrySize, g_rangeUnit
PUBLIC g_latitudeDivisor, g_databaseFile, g_bytesRead, g_areaSearch
PUBLIC g_areaSearchResult, g_areaIndex, g_fileIndex, g_currentAreaPath, g_scanArea
PUBLIC g_scanFile, g_scanFileValid, g_scanInterrupted, g_areas, g_areasSize
PUBLIC g_areaCount, g_currentFile, g_currentArea, g_searchState, g_worldFile
PUBLIC g_worldTables, g_areaActive, g_vorOffset, g_stationOffset, g_areaDirectory
PUBLIC g_splitDrive, g_splitDirectory, g_splitName, g_path, g_sceneryDirectory
PUBLIC g_splitType, g_scanState, g_drawnArea, g_scanCount, g_bandPosition
PUBLIC g_objectPosition, g_recordPosition, g_scanBandPosition, g_searchPosition
PUBLIC g_stationFrequency, g_ndbExtension, g_frequencyIndex, g_vorResult, g_dmeData
PUBLIC g_stationPosition, g_ndbResult, g_comSignal, g_variationPriority, g_variation
PUBLIC g_exclusions, g_exclusionCount, g_exclusionsSize, g_exclusionFlag
PUBLIC g_exclusionPoint, g_exclusionBounds, g_comAreaType, g_commandLatitude
PUBLIC g_commandLongitude, g_sectionOffset, g_scanSectionOffset, g_recordOffset
PUBLIC g_frequencyEntryPosition, g_facilityGroupPosition, g_gridBits
PUBLIC g_seedSectionMember, g_seedLevel, g_seedShift, g_gridColumns, g_gridRows
PUBLIC g_grid, g_gridComplete, g_rangeSplit, g_gridCenterLatitude
PUBLIC g_gridCenterLongitude, g_columnsPerTurn, g_seed, g_blockSeed, g_tileMask
PUBLIC g_scaleBits, g_rowVerticalBorders, g_rowSideBorders, g_blockCorners
PUBLIC g_blockBorders, g_rowWestBorder, g_columnLimit, g_rowLimit, g_blockTileRow
PUBLIC g_blockTileColumn, g_blockColumns, g_blockRows, g_gridNorth, g_gridSouth
PUBLIC g_gridEast, g_gridWest, g_seedRow, g_seedColumn, g_seedNorth, g_seedSouth
PUBLIC g_seedEast, g_seedWest, g_record, g_areaFiles, g_loadAllWorldSets
PUBLIC g_latitudeBands, g_latitudeBandHeights, g_scaleLimits, s_worldFile
PUBLIC s_preferencesSection, s_worldFileKey, s_worldFileSwitch, g_databaseLock

.data
; Intermediate values of the distance functions.
; GLOBAL: FE 0x20740100
g_calculation DB 44 DUP (0)
; Radians to angle units of the localizer direction.
; GLOBAL: FE 0x2074012c
g_angleScale REAL8 10428.041002255064
; Size of an entry in the frequency index: a record type and an offset.
; GLOBAL: FE 0x20740134
g_frequencyEntrySize DB 5
; Meters per unit of a station range.
; GLOBAL: FE 0x20740135
g_rangeUnit DW 800h
; GLOBAL: FE 0x20740137
g_latitudeDivisor DW 989Dh
; GLOBAL: FE 0x20740139
g_databaseFile DD 0
; GLOBAL: FE 0x2074013d
g_bytesRead DD 0
    DB 128 DUP (0) ; not referenced
; GLOBAL: FE 0x207401c1
g_areaSearch DD 0
; GLOBAL: FE 0x207401c5
g_areaSearchResult FINDDATA <>
; GLOBAL: FE 0x207402d5
g_areaIndex DD 0
; GLOBAL: FE 0x207402d9
g_fileIndex DD 0
; GLOBAL: FE 0x207402dd
g_currentAreaPath DD 0
; GLOBAL: FE 0x207402e1
g_scanArea DD 0
; GLOBAL: FE 0x207402e5
g_scanFile DD -1
; GLOBAL: FE 0x207402e9
g_scanFileValid DD 1
; GLOBAL: FE 0x207402ed
g_scanInterrupted DD 0
; GLOBAL: FE 0x207402f1
g_areas DD 0
; GLOBAL: FE 0x207402f5
g_areasSize DD 0
; GLOBAL: FE 0x207402f9
g_areaCount DD 0
; GLOBAL: FE 0x207402fd
g_currentFile DD 0
; GLOBAL: FE 0x20740301
g_currentArea DD 0
; GLOBAL: FE 0x20740305
g_searchState DW 0
; GLOBAL: FE 0x20740307
g_worldFile DD 0
; GLOBAL: FE 0x2074030b
g_worldTables WorldTables <>
; GLOBAL: FE 0x20740329
g_areaActive DB 0
; GLOBAL: FE 0x2074032a
g_vorOffset StationOffset <>
; GLOBAL: FE 0x20740332
g_stationOffset StationOffset <>
; GLOBAL: FE 0x2074033a
g_areaDirectory DB 260 DUP (0)
; GLOBAL: FE 0x2074043e
g_splitDrive DB 256 DUP (0)
; GLOBAL: FE 0x2074053e
g_splitDirectory DB 256 DUP (0)
; GLOBAL: FE 0x2074063e
g_splitName DB 256 DUP (0)
; GLOBAL: FE 0x2074073e
g_path DB 256 DUP (0)
; GLOBAL: FE 0x2074083e
g_sceneryDirectory DB 256 DUP (0)
; GLOBAL: FE 0x2074093e
g_splitType DD 0
; GLOBAL: FE 0x20740942
g_scanState DW 0
; Area of the last seed that was stored in the grid.
; GLOBAL: FE 0x20740944
g_drawnArea DD 0
; Records read by the current call of ReadScenery, which stops after 15.
; GLOBAL: FE 0x20740948
g_scanCount DW 0
; GLOBAL: FE 0x2074094a
g_bandPosition DD 0
; GLOBAL: FE 0x2074094e
g_objectPosition DD 0
; GLOBAL: FE 0x20740952
g_recordPosition DD 0
; GLOBAL: FE 0x20740956
g_scanBandPosition DD 0
    DB 16 DUP (0) ; not referenced
; GLOBAL: FE 0x2074096a
g_searchPosition DD 0
; GLOBAL: FE 0x2074096e
g_stationFrequency DW 0
; GLOBAL: FE 0x20740970
g_ndbExtension DB 0
; GLOBAL: FE 0x20740971
g_frequencyIndex DB 0
; GLOBAL: FE 0x20740972
g_vorResult VorResult <>
; DME flags and position of the current record.
; GLOBAL: FE 0x207409be
g_dmeData DB 10 DUP (0)
; GLOBAL: FE 0x207409c8
g_stationPosition StationPosition <>
    DB 4 DUP (0) ; not referenced
; GLOBAL: FE 0x207409e0
g_ndbResult NdbResult <>
; GLOBAL: FE 0x20740a11
g_comSignal DD 0
; GLOBAL: FE 0x20740a15
g_variationPriority DD 0
; GLOBAL: FE 0x20740a19
g_variation DW 0
; GLOBAL: FE 0x20740a1b
g_exclusions DD 0
; GLOBAL: FE 0x20740a1f
g_exclusionCount DW 0
; Size of the exclusion list in bytes.
; GLOBAL: FE 0x20740a21
g_exclusionsSize DD 0
; GLOBAL: FE 0x20740a25
g_exclusionFlag DW 0
; GLOBAL: FE 0x20740a27
g_exclusionPoint MapPoint <>
; GLOBAL: FE 0x20740a2f
g_exclusionBounds BOUNDBOX <>
    DB 2 DUP (0) ; not referenced
; Record type NextComArea searches for.
; GLOBAL: FE 0x20740a41
g_comAreaType DB 0
    DB 1 DUP (0) ; not referenced
; GLOBAL: FE 0x20740a43
g_commandLatitude SIF48 <>
; GLOBAL: FE 0x20740a4b
g_commandLongitude ANGL48 <>
; GLOBAL: FE 0x20740a53
g_sectionOffset DD 0
; GLOBAL: FE 0x20740a57
g_scanSectionOffset DD 0
; GLOBAL: FE 0x20740a5b
g_recordOffset DD 0
; GLOBAL: FE 0x20740a5f
g_frequencyEntryPosition DD 0
; Position of the next group, kept apart from g_recordPosition because the caller
; reads the facilities of a group between two groups.
; GLOBAL: FE 0x20740a63
g_facilityGroupPosition DD 0
; GLOBAL: FE 0x20740a67
g_gridBits DW 8
; File offset within SceneryFile of the current seed section.
; GLOBAL: FE 0x20740a69
g_seedSectionMember DD 0
; GLOBAL: FE 0x20740a6d
g_seedLevel DD 0
; GLOBAL: FE 0x20740a71
g_seedShift DD 0
; GLOBAL: FE 0x20740a75
g_gridColumns DD 0
; GLOBAL: FE 0x20740a79
g_gridRows DD 0
; GLOBAL: FE 0x20740a7d
g_grid DD 0
; 0 if the scan bounds had to be reduced to the size of the grid. Not read.
; GLOBAL: FE 0x20740a81
g_gridComplete DW 0
    DB 2 DUP (0) ; not referenced
; 1 while a range that crosses both edges of a wrapped grid has its western part
; left to read.
; GLOBAL: FE 0x20740a85
g_rangeSplit DW 0
; GLOBAL: FE 0x20740a87
g_gridCenterLatitude DD 0
; GLOBAL: FE 0x20740a8b
g_gridCenterLongitude DD 0
; GLOBAL: FE 0x20740a8f
g_columnsPerTurn DD 0
; GLOBAL: FE 0x20740a93
g_seed SurfaceSeed <>
; Seed of the block that is being emitted.
; GLOBAL: FE 0x20740a9a
g_blockSeed SurfaceSeed <>
; Cells whose numbers differ in these bits belong to different texture tiles.
; GLOBAL: FE 0x20740aa1
g_tileMask DW 0
; GLOBAL: FE 0x20740aa3
g_scaleBits DW 0
; GLOBAL: FE 0x20740aa5
g_rowVerticalBorders DB 0
; GLOBAL: FE 0x20740aa6
g_rowSideBorders DB 0
; GLOBAL: FE 0x20740aa7
g_blockCorners DB 0
; GLOBAL: FE 0x20740aa8
g_blockBorders DB 0
; GLOBAL: FE 0x20740aa9
g_rowWestBorder DB 0
; GLOBAL: FE 0x20740aaa
g_columnLimit DD 0
; GLOBAL: FE 0x20740aae
g_rowLimit DD 0
; GLOBAL: FE 0x20740ab2
g_blockTileRow DW 0
; GLOBAL: FE 0x20740ab4
g_blockTileColumn DW 0
; GLOBAL: FE 0x20740ab6
g_blockColumns DD 0
; GLOBAL: FE 0x20740aba
g_blockRows DD 0
; GLOBAL: FE 0x20740abe
g_gridNorth DD 0
; GLOBAL: FE 0x20740ac2
g_gridSouth DD 0
; GLOBAL: FE 0x20740ac6
g_gridEast DD 0
; GLOBAL: FE 0x20740aca
g_gridWest DD 0
; GLOBAL: FE 0x20740ace
g_seedRow DD 0
    DB 4 DUP (0) ; not referenced
; Column of the current seed, -1 for a range.
; GLOBAL: FE 0x20740ad6
g_seedColumn DD 0
    DB 4 DUP (0) ; not referenced
; Grid bounds in cells of the seed level.
; GLOBAL: FE 0x20740ade
g_seedNorth DD 0
; GLOBAL: FE 0x20740ae2
g_seedSouth DD 0
; GLOBAL: FE 0x20740ae6
g_seedEast DD 0
; GLOBAL: FE 0x20740aea
g_seedWest DD 0
; Retail fills the buffer with the word 0x00a7. No reader depends on it.
; GLOBAL: FE 0x20740aee
g_record LABEL SceneryRecord
    DW 100 DUP (0A7h)
; GLOBAL: FE 0x20740bb6
g_areaFiles DW 450 DUP (0A7h)
; GLOBAL: FE 0x20740f3a
g_loadAllWorldSets DW 0
; Northern borders of the latitude cells at 8 grid bits in 1/128 meters. A cell is
; as high as it is wide: from the border b the next one is 20037500 * cos(b / r)
; away with r = 128 * 40007000 / (2 * pi).
; GLOBAL: FE 0x20740f3c
g_latitudeBands LABEL DWORD
    DD 0, 20037500, 40068945, 60082234, 80065312, 100006202, 119893045, 139714131
    DD 159457934, 179113149, 198668715, 218113851, 237438080, 256631258, 275683592, 294585667
    DD 313328461, 331903361, 350302181, 368517167, 386541012, 404366862, 421988315, 439399431
    DD 456594727, 473569174, 490318198, 506837673, 523123909, 539173650, 554984060, 570552713
    DD 585877580, 600957016, 615789749, 630374860, 644711773, 658800235, 672640305, 686232335
    DD 699576956, 712675060, 725527786, 738136503, 750502797, 762628454, 774515445, 786165913
    DD 797582160, 808766631, 819721903, 830450674, 840955746, 851240020, 861306482, 871158191
    DD 880798275, 890229914, 899456340, 908480822, 917306659, 925937180, 934375725, 942625652
    DD 950690321, 958573092, 966277323, 973806362, 981163541, 988352177, 995375565, 1002236976
    DD 1008939654, 1015486812, 1021881630, 1028127255, 1034226797, 1040183327, 1045999875, 1051679431
    DD 1057224943, 1062639315, 1067925405, 1073086028, 1078123952, 1083041900, 1087842548, 1092528525
    DD 1097102413, 1101566747, 1105924017, 1110176663, 1114327080, 1118377617, 1122330576, 1126188214
    DD 1129952742, 1133626325, 1137211086, 1140709101, 1144122405, 1147452989, 1150702799, 1153873745
    DD 1156967690, 1159986459, 1162931837, 1165805569, 1168609362, 1171344884, 1174013766, 1176617604
    DD 1179157955, 1181636342, 1184054253, 1186413143, 1188714432, 1190959508, 1193149727, 1195286413
    DD 1197370861, 1199404333, 1201388062, 1203323255, 1205211087, 1207052708, 1208849238, 1210601774
    DD 1212311384, 1213979112, 1215605977, 1217192974, 1218741073, 1220251223, 1221724348, 1223161351
    DD 1224563114, 1225930496, 1227264337, 1228565456, 1229834652, 1231072706, 1232280378, 1233458412
    DD 1234607532, 1235728446, 1236821844, 1237888400, 1238928770, 1239943596, 1240933503, 1241899102
    DD 1242840988, 1243759742, 1244655932, 1245530110, 1246382816, 1247214576, 1248025905, 1248817302
    DD 1249589258, 1250342248, 1251076739, 1251793183, 1252492025, 1253173695, 1253838616, 1254487198
    DD 1255119843, 1255736941, 1256338875, 1256926016, 1257498729, 1258057367, 1258602275, 1259133792
    DD 1259652245, 1260157957, 1260651239, 1261132397, 1261601729, 1262059525, 1262506069, 1262941638
    DD 1263366500, 1263780919, 1264185151, 1264579447, 1264964052, 1265339202, 1265705130, 1266062064
    DD 1266410223, 1266749824, 1267081077, 1267404188, 1267719355, 1268026775, 1268326637, 1268619128
    DD 1268904429, 1269182717, 1269454163, 1269718936, 1269977200, 1270229115, 1270474838, 1270714519
    DD 1270948308, 1271176350, 1271398786, 1271615753, 1271827386, 1272033817, 1272235172, 1272431578
    DD 1272623155, 1272810022, 1272992295, 1273170087, 1273343509, 1273512666, 1273677665, 1273838608
    DD 1273995594, 1274148720, 1274298082, 1274443772, 1274585880, 1274724494, 1274859701, 1274991584
    DD 1275120224, 1275245701, 1275368094, 1275487478, 1275603927, 1275717512, 1275828306, 1275936375
    DD 1276041788, 1276144609, 1276244902, 1276342729, 1276438151, 1276531228, 1276622016, 1276710572
    DD 1276796951, 1276881206, 1276963389, 1277043553, 1277121745, 1277198015, 1277272410, 1277344976
    DD 1277415758
; Height of the 256 cells between equator and pole at 8 grid bits, in meters: the
; differences of g_latitudeBands / 128.
; GLOBAL: FE 0x20741340
g_latitudeBandHeights LABEL DWORD
    DD 156542, 156495, 156353, 156117, 155788, 155365, 154852, 154248
    DD 153556, 152777, 151915, 150970, 149946, 148846, 147672, 146428
    DD 145116, 143740, 142304, 140811, 139264, 137667, 136024, 134338
    DD 132612, 130851, 129058, 127236, 125388, 123518, 121630, 119725
    DD 117808, 115880, 113946, 112007, 110066, 108125, 106187, 104254
    DD 102328, 100411, 98505, 96611, 94731, 92867, 91019, 89189
    DD 87378, 85588, 83818, 82070, 80345, 78644, 76966, 75313
    DD 73684, 72081, 70503, 68951, 67425, 65926, 64452, 63005
    DD 61584, 60189, 58820, 57477, 56161, 54870, 53604, 52364
    DD 51149, 49959, 48793, 47652, 46535, 45441, 44371, 43324
    DD 42299, 41297, 40317, 39358, 38421, 37505, 36609, 35733
    DD 34877, 34041, 33223, 32425, 31644, 30882, 30137, 29410
    DD 28699, 28005, 27328, 26666, 26020, 25389, 24773, 24171
    DD 23584, 23010, 22451, 21904, 21371, 20850, 20342, 19846
    DD 19362, 18889, 18428, 17978, 17539, 17111, 16692, 16284
    DD 15886, 15497, 15118, 14748, 14387, 14035, 13691, 13356
    DD 13029, 12709, 12398, 12094, 11798, 11508, 11226, 10951
    DD 10682, 10420, 10164, 9915, 9672, 9434, 9203, 8977
    DD 8757, 8542, 8332, 8127, 7928, 7733, 7543, 7358
    DD 7177, 7001, 6829, 6661, 6498, 6338, 6182, 6030
    DD 5882, 5738, 5597, 5459, 5325, 5194, 5067, 4942
    DD 4821, 4702, 4587, 4474, 4364, 4257, 4152, 4050
    DD 3950, 3853, 3759, 3666, 3576, 3488, 3402, 3319
    DD 3237, 3158, 3080, 3004, 2930, 2858, 2788, 2719
    DD 2653, 2587, 2524, 2462, 2401, 2342, 2285, 2228
    DD 2174, 2120, 2068, 2017, 1968, 1919, 1872, 1826
    DD 1781, 1737, 1695, 1653, 1612, 1573, 1534, 1496
    DD 1459, 1424, 1389, 1354, 1321, 1289, 1257, 1226
    DD 1196, 1166, 1138, 1110, 1082, 1056, 1030, 1005
    DD 980, 956, 932, 909, 887, 865, 844, 823
    DD 803, 783, 764, 745, 727, 709, 691, 674
    DD 658, 642, 626, 610, 595, 581, 566, 552
    DD 539
; First of the 256 latitude cells that takes twice as many columns per texture.
; GLOBAL: FE 0x20741744
g_scaleLimits LABEL WORD
    DW 54, 84, 112, 144, 160, 32767
    DB 4 DUP (0) ; not referenced
; Name of the world file as it is stored in the configuration.
; GLOBAL: FE 0x20741754
s_worldFile DB 256 DUP (0)
; GLOBAL: FE 0x20741854
s_preferencesSection DB 'PREFS', 0
; GLOBAL: FE 0x2074185a
s_worldFileKey DB 'VIS_FILE', 0
; GLOBAL: FE 0x20741863
s_worldFileSwitch DB 'VIS', 0
; GLOBAL: FE 0x20741867
g_databaseLock DB 24 DUP (0)
    DB 1 DUP (0) ; not referenced

.code
