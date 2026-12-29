; Variables of the sky and the clouds.

.data

PUBLIC g_skyMode, g_scenery, g_cloudTransparency, g_skyDetail, g_denseCloud
PUBLIC g_lowerCloud, g_upperCloud, g_lastLatitude, g_lastLongitude, g_latitudeSpacing
PUBLIC g_longitudeSpacing, g_seedDistance, g_lowerCloudView, g_upperCloudView, g_cloudColor
PUBLIC g_cumulusFlags, g_cumulusSeed, g_cumulusOrigin, g_cumulusPositions, g_cumulusDrawings
PUBLIC g_cloudView, g_resetCumulus, g_gridDelay, g_cumulusHeight, g_outerCloudBias
PUBLIC g_middleCloudBias, g_innerCloudBias, g_cumulusAttitude, g_skyAttitude, g_cumulusSpacing
PUBLIC g_cumulusReady, g_cloudSeedPairs, g_skyCloudFlags, g_textureOffset, g_layerOffsets
PUBLIC g_windLongitude, g_windLongitudeHigh, g_windLatitude, g_cloudTexture, g_cloudFile
PUBLIC g_cloudPath, g_cloudSource, g_cloudTarget, g_cloudDensity, g_textureLayer
PUBLIC g_textureBase, g_textureShift, g_nearCloud, g_cloudFlicker, g_savedVisibility
PUBLIC g_savedRenderBias, g_seasonSine, g_seasonCosine, g_declinationCosine, g_declinationSine
PUBLIC g_latitudeCosine, g_latitudeSine, g_hourCosine, g_hourSine, g_viewAltitude
PUBLIC g_cloudLatitudeStep, g_cloudLongitudeStep, g_cloudBytes, g_cloudAttributes, g_layerLatitude
PUBLIC g_layerLongitude, g_layerAltitude, g_layerAltitudeHigh, g_halfDensity, g_layerLatitudeStep
PUBLIC g_layerLongitudeStep, g_layerPosition, g_gridUpdated, g_lastCumulusLatitude, g_lastCumulusLongitude
PUBLIC g_sunVertical, g_contactTime, g_contactAltitude, g_cumulusScenery, g_skyScenery
PUBLIC g_cumulusStatus
PUBLIC g_fillColor, g_lowerTextureScenery, g_upperTextureScenery, g_lowerCloudScenery
PUBLIC g_lowerOverUpperScenery, g_upperCloudScenery, g_upperBehindLowerScenery, g_clearSkyScenery
PUBLIC g_insideCloudScenery, g_overcastScenery, g_layerTileScenery, g_groundScenery
PUBLIC g_lowerCloudsBelow, g_lowerCloudsAbove, g_upperCloudsBelow, g_upperCloudsAbove
PUBLIC g_cumulusScale, g_showCumulusScenery, g_cumulusCorners, g_testCumulusScenery, g_cumulusVisible

; GLOBAL: MAIN 0x2094cbd0
g_skyMode DW 0

; GLOBAL: MAIN 0x2094cbd2
g_scenery DD 0

; GLOBAL: MAIN 0x2094cbd6
g_cloudTransparency DW 0

; The first word changes with the bank angle. Distant clouds use the second.
; GLOBAL: MAIN 0x2094cbd8
g_skyDetail DW 0, NORMAL_DETAIL, HIGH_DETAIL

; GLOBAL: MAIN 0x2094cbde
g_denseCloud DW 0

; GLOBAL: MAIN 0x2094cbe0
g_lowerCloud LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cbf8
g_upperCloud LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cc10
g_lastLatitude DW 0

; GLOBAL: MAIN 0x2094cc12
g_lastLongitude DW 0

; GLOBAL: MAIN 0x2094cc14
g_latitudeSpacing FIXED48 <0, 0, 0>

; GLOBAL: MAIN 0x2094cc1c
g_longitudeSpacing FIXED48 <0, 0, 0>

; GLOBAL: MAIN 0x2094cc24
g_seedDistance DD 0

; GLOBAL: MAIN 0x2094cc28
g_lowerCloudView LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cc40
g_upperCloudView LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cc58
g_cloudColor DW COLOR_WISP

; GLOBAL: MAIN 0x2094cc5a
g_cumulusFlags DW 0

; GLOBAL: MAIN 0x2094cc5c
g_cumulusSeed LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cc74
g_cumulusOrigin LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cc8c
g_cumulusPositions LATLONALT CUMULUS_COUNT DUP (<<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>)

; GLOBAL: MAIN 0x2094ce0c
g_cumulusDrawings LATLONALT CUMULUS_COUNT DUP (<<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>)

; GLOBAL: MAIN 0x2094cf8c
g_cloudView LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094cfa4
g_resetCumulus DW 0

; GLOBAL: MAIN 0x2094cfa6
g_gridDelay DW 0

; GLOBAL: MAIN 0x2094cfa8
g_cumulusHeight DW 0

; GLOBAL: MAIN 0x2094cfaa
g_outerCloudBias DD 0

; GLOBAL: MAIN 0x2094cfae
g_middleCloudBias DD 0

; GLOBAL: MAIN 0x2094cfb2
g_innerCloudBias DD 0

; GLOBAL: MAIN 0x2094cfb6
g_cumulusAttitude PBH32 <0, 0, 0>

; GLOBAL: MAIN 0x2094cfc2
g_skyAttitude PBH32 <0, 0, 0>

; GLOBAL: MAIN 0x2094cfce
g_cumulusSpacing DD 1

; GLOBAL: MAIN 0x2094cfd2
g_cumulusReady DW 0

; GLOBAL: MAIN 0x2094cfd4
g_cloudSeedPairs CloudSeedPair CUMULUS_COUNT DUP (<0, 0>)

; GLOBAL: MAIN 0x2094d014
g_skyCloudFlags DW 0

; GLOBAL: MAIN 0x2094d016
g_textureOffset CloudTextureOffset <0, 0>

; The upper texture starts half a tile away on both axes.
; GLOBAL: MAIN 0x2094d01e
g_layerOffsets CloudTextureOffset <FIRST_TEXTURE_X SHL FRACTION_BITS, 0>, \
                                  <(FIRST_TEXTURE_X + TEXTURE_SIDE / 2) SHL FRACTION_BITS, \
                                   (TEXTURE_SIDE / 2) SHL FRACTION_BITS>

; GLOBAL: MAIN 0x2094d02e
g_windLongitude DD 0

; GLOBAL: MAIN 0x2094d032
g_windLongitudeHigh DD 0

; GLOBAL: MAIN 0x2094d036
g_windLatitude DD 0

; GLOBAL: MAIN 0x2094d03a
g_cloudTexture LayerPair <UNCACHED_DENSITY, UNCACHED_DENSITY>

; GLOBAL: MAIN 0x2094d03e
g_cloudFile DD 0

; GLOBAL: MAIN 0x2094d042
g_cloudPath DB CLOUD_PATH_SIZE DUP (0)

; GLOBAL: MAIN 0x2094d142
g_cloudSource DB "clouds", 0

; GLOBAL: MAIN 0x2094d149
g_cloudTarget CloudFileName <"cloud", "X", 0>

; GLOBAL: MAIN 0x2094d150
g_cloudDensity DW 0

; GLOBAL: MAIN 0x2094d152
g_textureLayer DB 0

; GLOBAL: MAIN 0x2094d153
g_textureBase DB WISP_BASE

; GLOBAL: MAIN 0x2094d154
g_textureShift DB WISP_SHIFT

; GLOBAL: MAIN 0x2094d155
g_nearCloud LayerPair <0, 0>

; The 32-tick cycle reads the two bytes of g_savedVisibility for ticks 30 and 31.
; GLOBAL: MAIN 0x2094d159
g_cloudFlicker DB 0, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1
               DB 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0
               DB 1, 1, 1, 0, 0, 1

; GLOBAL: MAIN 0x2094d177
g_savedVisibility DW 0

; GLOBAL: MAIN 0x2094d179
g_savedRenderBias DD 0

; GLOBAL: MAIN 0x2094d17d
g_seasonSine DW 0

; GLOBAL: MAIN 0x2094d17f
g_seasonCosine DW 0

; GLOBAL: MAIN 0x2094d181
g_declinationCosine DW 0

; GLOBAL: MAIN 0x2094d183
g_declinationSine DW 0

; GLOBAL: MAIN 0x2094d185
g_latitudeCosine DW 0

; GLOBAL: MAIN 0x2094d187
g_latitudeSine DW 0

; GLOBAL: MAIN 0x2094d189
g_hourCosine DW 0

; GLOBAL: MAIN 0x2094d18b
g_hourSine DW 0

; The purpose of these words is unknown. The two nonzero values are opposite tilts.
unusedTilt DW TILT_SINE, 0, -TILT_SINE, 0, 0

; GLOBAL: MAIN 0x2094d197
g_viewAltitude DW 0

; Shared conversion scratch. The input and output slots trade roles when
; converting meters to longitude instead of longitude to meters.
; GLOBAL: MAIN 0x2094d199
g_cloudLatitudeStep FIXED48 <0, 0, 0>

; GLOBAL: MAIN 0x2094d1a1
g_cloudLongitudeStep FIXED48 <0, 0, 0>

; GLOBAL: MAIN 0x2094d1a9
g_cloudBytes DD 0

; GLOBAL: MAIN 0x2094d1ad
g_cloudAttributes DD 0
                  DB 0 ; Unused byte before the layer coordinates

; GLOBAL: MAIN 0x2094d1b2
g_layerLatitude DD 0

; GLOBAL: MAIN 0x2094d1b6
g_layerLongitude DD 0

; GLOBAL: MAIN 0x2094d1ba
g_layerAltitude DW 0

; GLOBAL: MAIN 0x2094d1bc
g_layerAltitudeHigh DW 0

; GLOBAL: MAIN 0x2094d1be
g_halfDensity DW 0

; GLOBAL: MAIN 0x2094d1c0
g_layerLatitudeStep DD 0

; GLOBAL: MAIN 0x2094d1c4
g_layerLongitudeStep DD CELL_LONGITUDE

; GLOBAL: MAIN 0x2094d1c8
g_layerPosition LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094d1e0
g_gridUpdated DW 0

; GLOBAL: MAIN 0x2094d1e2
g_lastCumulusLatitude DW UNSET_CELL

; GLOBAL: MAIN 0x2094d1e4
g_lastCumulusLongitude DW UNSET_CELL

; GLOBAL: MAIN 0x2094d1e6
g_sunVertical DW 0

; GLOBAL: MAIN 0x2094d1e8
g_contactTime DD 0

; GLOBAL: MAIN 0x2094d1ec
g_contactAltitude DW 0

INCLUDE environment\sky_scenery.inc

; GLOBAL: MAIN 0x2094e572
g_cumulusStatus DW 0
                DW 6 DUP (0) ; Unused tail of the object
