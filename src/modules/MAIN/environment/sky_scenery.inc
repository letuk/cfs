; Scenery of the sky, the clouds and the ground outside of the scenery area. The commands
; are described in module\scenery.inc.
;
; Points of the sky planes:
;   1-4    Front edge, at the horizon and above it
;   5-8    Rear edge above and below the horizon
;   9-12   Edge and gradient of the ground
;   21-84  Rows of the textured clouds. The tens count the rows from near to far. The digits
;          are 1 and 2 for the left and right end above the eye, 3 and 4 below it.


; The high byte 69h selects the colors that change with the daylight.
COLOR_SKY EQU 69a0h
COLOR_SKY_SHADED EQU 69a7h
COLOR_GROUND EQU 69b0h
COLOR_GROUND_SHADED EQU 69b8h
COLOR_FILL EQU 69bfh ; Replaced before every use
COLOR_CLOUD EQU 0f004h

; Meters per unit with 16 fraction bits
LAYER_SCALE EQU 200h
GROUND_SCALE EQU 200h
CUMULUS_SCALE EQU 4000h
ANY_RADIUS EQU 7fffh

LOWER_TEXTURE EQU <"cloud1  .r8 ">
UPPER_TEXTURE EQU <"cloud2  .r8 ">
CUMULUS_TEXTURE EQU <"stormy  .r8 ">
GROUND_TEXTURE EQU <"synfarm .r8 ">

; Haze of a texture that is seen from a distance or through another cloud
NO_HAZE EQU 0
CLOUD_HAZE EQU 0a2h

; Places the view at the height of a cloud layer and loads its texture. Continues at the
; label if the textures of the sky are switched off or not available.
PrepareClouds MACRO position, scale, texture, offsetX, offsetZ, selectTexture, detail, haze, untextured
    LOCAL placed
    BglVariables skyBase
    BglScaledPosition position - skyBase, scale, 0, 0, placed
placed LABEL WORD
    BglSharedVariables
    BglNative SetCloudScale
    BglTestMask SHARED_sky_textured, BGL_ALL_BITS, untextured
    BglTexture texture, BGL_NOT_LOADED, offsetX, 0, offsetZ
    BglNative selectTexture
    BglTestMask SHARED_texture_avail, BGL_ALL_BITS, untextured
    BglVariables skyBase
    BglCopyToShared SHARED_texture_quality, g_skyDetail + detail * SIZEOF WORD - skyBase
    BglHaze haze
ENDM

PrepareLowerClouds MACRO detail, haze, untextured
    PrepareClouds g_lowerCloud, LOWER_CLOUD_SCALE, %LOWER_TEXTURE, 0, 0, SelectLowerCloudTexture, \
        detail, haze, untextured
ENDM

PrepareUpperClouds MACRO detail, haze, untextured
    PrepareClouds g_upperCloud, UPPER_CLOUD_SCALE, %UPPER_TEXTURE, 128, 128, SelectUpperCloudTexture, \
        detail, haze, untextured
ENDM

ClearVisualPosition MACRO coordinates:VARARG
    FOR offset, <coordinates>
        BglSetWord SHARED_visual_position + offset, 0
    ENDM
ENDM

; Four points of one row of the textured clouds.
CloudRow MACRO first, x, y
    LOCAL index
    index = first
    FOR distance, <8192, 4096, 2816, 2304, 1792, 1536, -1536>
        BglPoint index, x, y, distance
        index = index + 10
    ENDM
ENDM

; Textured strip between two rows. The points of the next row are 10 higher.
CloudStrip MACRO left, right, nextRight, nextLeft
    BglTextures 1
    BglPolygon left, right, nextRight, nextLeft
ENDM

; Hexagon around x and z for a cloud patch, if the layer is dense enough.
CloudPatch MACRO density, brightness, x, z
    LOCAL draw, done
    BglTestRange g_halfDensity - skyBase, 0, density, draw
    BglJump done
draw LABEL WORD
    BglPoints 100, 6
        BglXyz x + 48, 0, z
        BglXyz x + 32, 0, z + 48
        BglXyz x - 32, 0, z + 48
        BglXyz x - 48, 0, z
        BglXyz x - 32, 0, z - 48
        BglXyz x + 32, 0, z - 48
    BglBrightColor COLOR_CLOUD
    BglBrightness brightness
    BglPolygon 100, 101, 102, 103, 104, 105
done LABEL WORD
ENDM

; Scenery that shows and tests each cumulus cloud.
; GLOBAL: MAIN 0x2094d1ee
g_cumulusScenery LABEL CumulusScenery
cumulus = 0
REPT CUMULUS_COUNT
    CumulusScenery <OFFSET @CatStr(showCumulus, %cumulus), OFFSET @CatStr(testCumulus, %cumulus)>
    cumulus = cumulus + 1
ENDM

; Defines the points of the sky planes, turned by the heading of the view.
; GLOBAL: MAIN 0x2094d26e
g_skyScenery LABEL WORD
    BglVariables skyBase
    BglCallTurned skyPoints, g_skyAttitude - skyBase
    BglSharedVariables
    BglReturn

skyPoints LABEL WORD
    BglShadedPoint 1, 0ffffh, -21504, 0, 21504
    BglShadedPoint 2, 0ffffh, 21504, 0, 21504
    BglShadedPoint 3, 0, -21504, 400, 21504
    BglShadedPoint 4, 0, 21504, 400, 21504
    BglShadedPoint 5, 0, -21504, 360, -21504
    BglShadedPoint 6, 0, 21504, 360, -21504
    BglShadedPoint 7, 0ffffh, -21504, -360, -21504
    BglShadedPoint 8, 0ffffh, 21504, -360, -21504
    BglShadedPoint 9, 0ffffh, -24576, 0, 24576
    BglShadedPoint 10, 0ffffh, 24576, 0, 24576
    BglShadedPoint 11, 0, -24576, -60, 24576
    BglShadedPoint 12, 0, 24576, -60, 24576

    ; The rows are not needed for the map.
    BglTestMask g_skyMode - skyBase, SKY_VIEW, skyPointsDone
    CloudRow 21, -24576, 90
    CloudRow 22, 24576, 90
    CloudRow 23, -24576, -90
    CloudRow 24, 24576, -90
skyPointsDone LABEL WORD
    BglReturn

; Fills the view above and below the horizon with the color of the surrounding cloud.
; The address is also the base of all variables in this file.
; GLOBAL: MAIN 0x2094d432
g_fillColor LABEL BglValueCommand
skyBase LABEL WORD
    BglBrightColor COLOR_FILL
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 1, 2, 8, 7
    BglPolygon 1, 2, 6, 5
invisible LABEL WORD
    BglReturn

; Load the textures for GenerateCloudTexture.
; GLOBAL: MAIN 0x2094d464
g_lowerTextureScenery LABEL WORD
    BglBegin
    BglTexture %LOWER_TEXTURE, BGL_NOT_LOADED, 0, 0, 0
    BglReturn

; GLOBAL: MAIN 0x2094d486
g_upperTextureScenery LABEL WORD
    BglBegin
    BglTexture %UPPER_TEXTURE, BGL_NOT_LOADED, 0, 0, 0
    BglReturn

; Moves the view to the origin and defines the sky points again.
centerView LABEL WORD
    BglSharedVariables
    ClearVisualPosition 0, 2, 4, 6, 8, 10
    BglJump g_skyScenery

; A cloud layer below or above the aircraft, for DrawClouds.
; GLOBAL: MAIN 0x2094d4d4
g_lowerCloudsBelow LABEL WORD
    BglBegin
    BglVariables skyBase
    BglPosition g_lowerCloudView - skyBase, 0, 0, invisible
    BglCall centerView
    BglCall drawLowerCloudsBelow
    BglNative DrawLowerCloudTexture
    BglReturn

; GLOBAL: MAIN 0x2094d4f8
g_lowerCloudsAbove LABEL WORD
    BglBegin
    BglVariables skyBase
    BglPosition g_lowerCloudView - skyBase, 0, 0, invisible
    BglCall centerView
    BglCall drawLowerCloudsAbove
    BglNative DrawLowerCloudTexture
    BglReturn

; GLOBAL: MAIN 0x2094d51c
g_upperCloudsBelow LABEL WORD
    BglBegin
    BglVariables skyBase
    BglPosition g_upperCloudView - skyBase, 0, 0, invisible
    BglCall centerView
    BglCall drawUpperCloudsBelow
    BglNative DrawUpperCloudTexture
    BglReturn

; GLOBAL: MAIN 0x2094d540
g_upperCloudsAbove LABEL WORD
    BglBegin
    BglVariables skyBase
    BglPosition g_upperCloudView - skyBase, 0, 0, invisible
    BglCall centerView
    BglCall drawUpperCloudsAbove
    BglNative DrawUpperCloudTexture
    BglReturn

; Sky with the lower cloud layer, seen from below.
; GLOBAL: MAIN 0x2094d564
g_lowerCloudScenery LABEL WORD
    BglBegin
    PrepareLowerClouds 0, NO_HAZE, lowerCloudsUntextured
    BglAntiAlias 1
    BglCall drawCloudsAbove
    BglAntiAlias 0
    BglNative DrawLowerCloudTexture
    BglReturn

drawCloudsAbove LABEL WORD
    BglTestMask g_skyMode - skyBase, SKY_MAP, drawCloudRowsAbove
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 1, 2, 6, 5
    BglReturn

; The surface is already open because BglTexture opens it.
drawCloudsBelow LABEL WORD
    BglTestMask g_skyMode - skyBase, SKY_MAP, drawCloudRowsBelow
    BglBrightness BGL_FULL_BRIGHTNESS
    BglEdge 1, 2, 8, 7
    BglReturn

; The strip at the horizon has the color of the sky.
drawCloudRowsAbove LABEL WORD
    BglBrightness BGL_FULL_BRIGHTNESS
    BglNative SetFullRenderBias
    BglTextures 0
    BglTextures 0
    BglBrightColor COLOR_SKY
    BglPolygon 1, 2, 22, 21
    BglNative RestoreRenderBias
    CloudStrip 21, 22, 32, 31
    CloudStrip 31, 32, 42, 41
    CloudStrip 41, 42, 52, 51
    CloudStrip 51, 52, 62, 61
    CloudStrip 61, 62, 72, 71
    CloudStrip 71, 72, 82, 81
    CloudStrip 81, 82, 6, 5
    BglReturn

; The last strip ends at the points above the eye, unlike the first rows.
drawCloudRowsBelow LABEL WORD
    BglBrightness BGL_FULL_BRIGHTNESS
    CloudStrip 43, 44, 54, 53
    CloudStrip 53, 54, 64, 63
    CloudStrip 63, 64, 74, 73
    CloudStrip 73, 74, 84, 83
    CloudStrip 83, 84, 6, 5
    BglReturn

lowerCloudsUntextured LABEL WORD
    BglCall drawClearSky
drawLowerCloudPatches LABEL WORD
    BglNative DrawLowerCloudLayer
    BglReturn

drawLowerCloudsBelow LABEL WORD
    PrepareLowerClouds 1, CLOUD_HAZE, drawLowerCloudPatches
    BglNative LimitCloudVisibility
    BglCall drawCloudsBelow
    BglNative RestoreCloudVisibility
    BglReturn

drawLowerCloudsAbove LABEL WORD
    PrepareLowerClouds 1, CLOUD_HAZE, drawLowerCloudPatches
    BglNative LimitCloudVisibility
    BglCall drawCloudsAbove
    BglNative RestoreCloudVisibility
    BglReturn

; Lower layer in front of the upper one, which was drawn before.
; GLOBAL: MAIN 0x2094d870
g_lowerOverUpperScenery LABEL WORD
    BglBegin
    BglNative DrawLowerCloudTexture
    BglSharedVariables
    ClearVisualPosition 2, 6, 10, 0, 4, 8
    BglCopyShared SHARED_xfrm_zoom, SHARED_xfrm_zoom_c
    BglCall g_skyScenery
    PrepareLowerClouds 1, CLOUD_HAZE, drawLowerCloudPatches
    BglCall drawCloudsAbove
    BglReturn

; Sky with the upper cloud layer, seen from between the layers.
; GLOBAL: MAIN 0x2094d914
g_upperCloudScenery LABEL WORD
    BglBegin
    PrepareUpperClouds 0, NO_HAZE, upperCloudsUntextured
    BglNative MaximizeCloudVisibility
    BglCall drawCloudsAbove
    BglNative RestoreCloudVisibility
    BglNative DrawUpperCloudTexture
    BglReturn

upperCloudsUntextured LABEL WORD
    BglCall drawClearSky
drawUpperCloudPatches LABEL WORD
    BglNative DrawUpperCloudLayer
    BglReturn

drawUpperCloudsAbove LABEL WORD
    PrepareUpperClouds 1, CLOUD_HAZE, drawUpperCloudPatches
    BglNative LimitCloudVisibility
    BglCall drawCloudsAbove
    BglNative RestoreCloudVisibility
    BglReturn

; Sky with the upper cloud layer, seen from below both layers.
; GLOBAL: MAIN 0x2094da14
g_upperBehindLowerScenery LABEL WORD
    BglBegin
    PrepareUpperClouds 0, NO_HAZE, upperBehindUntextured
    BglCall drawCloudsAbove
    BglNative DrawUpperCloudTexture
    BglReturn

upperBehindUntextured LABEL WORD
    BglCall drawClearSky
    BglNative DrawUpperCloudLayer
    BglReturn

drawUpperCloudsBelow LABEL WORD
    PrepareUpperClouds 1, CLOUD_HAZE, drawUpperCloudPatches
    BglNative LimitCloudVisibility
    BglCall drawCloudsBelow
    BglNative RestoreCloudVisibility
    BglReturn

; Sky without clouds, with a gradient at the horizon if the display can blend it.
; GLOBAL: MAIN 0x2094db08
g_clearSkyScenery LABEL WORD
    BglBegin
drawClearSky LABEL WORD
    BglNative ClearRenderBias
    BglNative SetCloudScale
    BglTestMask SHARED_gradient_horizon, BGL_ALL_BITS, drawPlainSky
    BglShadedColor COLOR_SKY_SHADED
    BglBrightness BGL_FULL_BRIGHTNESS
    BglShadedPolygon 1, 2, 4, 3
    BglShadedPolygon 1, 3, 5, 7
    BglShadedPolygon 2, 4, 6, 8
    BglSurfaceColor COLOR_SKY
    BglPolygon 3, 4, 6, 5
    BglNative RestoreRenderBias
    BglReturn

drawPlainSky LABEL WORD
    BglSurfaceColor COLOR_SKY
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 1, 2, 6, 5
    BglNative RestoreRenderBias
    BglReturn

; Covers everything with the color of the cloud around the aircraft.
; GLOBAL: MAIN 0x2094dba6
g_insideCloudScenery LABEL WORD
    BglBegin
    BglVariables skyBase
    BglPosition g_cloudView - skyBase, 0, ANY_RADIUS, invisible
    BglSharedVariables
    ClearVisualPosition 2, 6, 10, 0, 4, 8
    BglCopyShared SHARED_xfrm_zoom, SHARED_xfrm_zoom_c
    BglNative ClearRenderBias
    BglCall g_skyScenery
    BglCall g_fillColor
    BglNative RestoreRenderBias
    BglReturn

; Dense layer without textures. The code sets the brightness.
; GLOBAL: MAIN 0x2094dbfe
g_overcastScenery LABEL WORD
    BglVariables skyBase
    BglScaledPosition g_layerPosition - skyBase, LAYER_SCALE, 0, 0, layerTileDone
    BglPoints 100, 4
        BglXyz 16383, 0, 16383
        BglXyz -16383, 0, 16383
        BglXyz -16383, 0, -16383
        BglXyz 16383, 0, -16383
    BglBrightColor COLOR_CLOUD
overcastBrightness LABEL BglValueCommand
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 100, 101, 102, 103
    BglReturn

; Tile of a layer without textures. More patches appear with a higher density. The code sets
; the scale.
; GLOBAL: MAIN 0x2094dc50
g_layerTileScenery LABEL WORD
    BglVariables skyBase
layerTilePosition LABEL BglScaledPositionCommand
    BglScaledPosition g_layerPosition - skyBase, LAYER_SCALE, 0, 0, layerTileDone
    CloudPatch 0fffh, BGL_FULL_BRIGHTNESS, 0, 0
    CloudPatch 1fffh, 3fffh, 160, 0
    CloudPatch 1fffh, 5fffh, 160, 160
    CloudPatch 3fffh, 1fffh, 0, 160
    CloudPatch 3fffh, BGL_FULL_BRIGHTNESS, -160, 0
    CloudPatch 3fffh, 3fffh, -160, -160
    CloudPatch 5fffh, 5fffh, 0, -160
    CloudPatch 5fffh, 1fffh, 160, -160
    CloudPatch 5fffh, BGL_FULL_BRIGHTNESS, -160, 160
layerTileDone LABEL WORD
    BglReturn

; Ground up to the horizon: a texture, a gradient or a plain color. The code sets the
; color and the scale.
; GLOBAL: MAIN 0x2094dfa4
g_groundScenery LABEL WORD
    BglBegin
groundColor LABEL BglValueCommand
    BglSurfaceColor COLOR_GROUND
    BglTestMask SHARED_map_view, BGL_ALL_BITS, drawTexturedGround
    BglJump drawPlainGround

drawTexturedGround LABEL WORD
    BglTestMask SHARED_ground_texture, BGL_ALL_BITS, drawShadedGround
    BglSharedVariables
groundPosition LABEL BglScaledPositionCommand
    BglScaledPosition SHARED_seed8, GROUND_SCALE, 0, 0, groundDone
    BglTexture %GROUND_TEXTURE, 0, 0, 0, 0
    BglVariables skyBase
    BglCopyToShared SHARED_texture_quality, g_skyDetail - skyBase
    BglHaze 1
    BglAntiAlias 1
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 9, 10, 8, 7
    BglAntiAlias 0
groundDone LABEL WORD
    BglReturn

drawShadedGround LABEL WORD
    BglTestMask SHARED_gradient_horizon, BGL_ALL_BITS, drawPlainGround
    BglShadedColor COLOR_GROUND_SHADED
    BglBrightness BGL_FULL_BRIGHTNESS
    BglShadedPolygon 9, 10, 12, 11
    BglPolygon 11, 12, 8, 7
    BglReturn

drawPlainGround LABEL WORD
    BglBrightness BGL_FULL_BRIGHTNESS
    BglPolygon 9, 10, 8, 7
    BglReturn

; Nothing in the module uses it.
palette LABEL WORD
    BglPalette "fs4     .pal"
    BglReturn

; Meters per unit of the cumulus clouds with 16 fraction bits.
; GLOBAL: MAIN 0x2094e088
g_cumulusScale DD CUMULUS_SCALE

; Places and draws one cumulus cloud.
; GLOBAL: MAIN 0x2094e08c
g_showCumulusScenery LABEL WORD
cumulus = 0
REPT CUMULUS_COUNT
@CatStr(showCumulus, %cumulus) LABEL WORD
    BglBegin
    BglVariables skyBase
    BglScaledPosition g_cumulusPositions + cumulus * SIZEOF LATLONALT - skyBase, \
        CUMULUS_SCALE, 0, ANY_RADIUS, cumulusDone
    BglJump drawCumulus
    cumulus = cumulus + 1
ENDM

drawCumulus LABEL WORD
    BglNative SetInsideCloudVisibility
    BglCallTurned cumulusShape, g_cumulusAttitude - skyBase
    BglNative RestoreCloudVisibility
    BglReturn

; Rectangle with a texture on both sides. ResetCumulus sets the size.
cumulusShape LABEL WORD
    BglPoints 0, 4
; GLOBAL: MAIN 0x2094e266
g_cumulusCorners LABEL BglVertex
        BglXyz -40, 0, -40
        BglXyz 40, 0, -40
        BglXyz 40, 0, 0
        BglXyz -40, 0, 0
    BglTexture %CUMULUS_TEXTURE, BGL_NOT_LOADED, 0, 0, 0
    BglHaze 1
    BglTexturedPolygon 4, 0, 32767, 0, 0
        BglTexturePoint 0, 0, 199
        BglTexturePoint 1, 255, 199
        BglTexturePoint 2, 255, 0
        BglTexturePoint 3, 0, 0
    BglTexturedPolygon 4, 0, -32767, 0, 0
        BglTexturePoint 0, 0, 199
        BglTexturePoint 1, 255, 199
        BglTexturePoint 2, 255, 0
        BglTexturePoint 3, 0, 0
cumulusDone LABEL WORD
    BglHaze 0
    BglReturn

; Tests the distance to one cumulus cloud and marks it as visible.
; GLOBAL: MAIN 0x2094e2f2
g_testCumulusScenery LABEL WORD
cumulus = 0
REPT CUMULUS_COUNT
@CatStr(testCumulus, %cumulus) LABEL WORD
    BglBegin
    BglVariables skyBase
    BglScaledPosition g_cumulusDrawings + cumulus * SIZEOF LATLONALT - skyBase, \
        CUMULUS_SCALE, 0, ANY_RADIUS, cumulusDone
    BglNative TestCumulusVisibility
    BglSetWord g_cumulusVisible + cumulus * SIZEOF WORD - skyBase, 1
    BglReturn
    cumulus = cumulus + 1
ENDM

; Set by the scenery, cleared by UpdateCumulusGrid.
; GLOBAL: MAIN 0x2094e552
g_cumulusVisible DW CUMULUS_COUNT DUP (0)
