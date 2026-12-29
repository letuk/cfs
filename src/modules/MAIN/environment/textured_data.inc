; Variables of the textured clouds.

PUBLIC g_cellLongitude, g_cloudThreshold, g_columnStep, g_cellHeight, g_rowStep
PUBLIC g_cloudHeights, g_heightVectors, g_columnSpan, g_rowSpan, g_layerOrigin
PUBLIC g_textureCell, g_cellFaces, g_viewHeight, g_heightLimits, g_heightDivisor
PUBLIC g_heightFraction, g_textureOrigin, g_textureCloud, g_texturePosition, g_textureHeight
PUBLIC g_textureMap, g_cellLatitude, g_cloudPalette, g_textureScenery, g_cellScenery, g_cloudAltitudes
PUBLIC g_textureCommand, g_paletteEntry

; GLOBAL: MAIN 0x2094e580
g_cellLongitude FIXED48 <0, 0, 0>

; GLOBAL: MAIN 0x2094e588
g_cloudThreshold CloudThresholds <0, 0>

; GLOBAL: MAIN 0x2094e58a
g_columnStep XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e596
g_cellHeight XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e5a2
g_rowStep XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e5ae
g_cloudHeights XYZ32 HEIGHT_INTERVALS DUP (<0, 0, 0>)

; The unit height vector becomes the lowest cut after scaling.
; GLOBAL: MAIN 0x2094e5d2
g_heightVectors DD OFFSET g_cellHeight, OFFSET g_cloudHeights, \
                   OFFSET g_cloudHeights + SIZEOF XYZ32, OFFSET g_cloudHeights + 2 * SIZEOF XYZ32

; GLOBAL: MAIN 0x2094e5e2
g_columnSpan XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e5ee
g_rowSpan XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e5fa
g_layerOrigin XYZ32 <0, 0, 0>

; GLOBAL: MAIN 0x2094e606
g_textureCell TextureCell <0, 0, 0, 0, 0, 0, 0, 0, 0>

; GLOBAL: MAIN 0x2094e614
g_cellFaces CellFaces <0, 0, 0, 0, 0, 0, 0, 0, 0>

; GLOBAL: MAIN 0x2094e626
g_viewHeight DW 0

; GLOBAL: MAIN 0x2094e628
g_heightLimits DD HEIGHT_COUNT DUP (0)

; GLOBAL: MAIN 0x2094e638
g_heightDivisor DD HEIGHT_INTERVALS

; GLOBAL: MAIN 0x2094e63c
g_heightFraction DD HEIGHT_THIRD_Q31

; GLOBAL: MAIN 0x2094e640
g_textureOrigin DD 0

; GLOBAL: MAIN 0x2094e644
g_textureCloud DW 0

; GLOBAL: MAIN 0x2094e646
g_texturePosition LATLONALT <<0, 0, 0>, <0, 0, 0>, <0, 0, 0>>

; GLOBAL: MAIN 0x2094e65e
g_textureHeight DW 0

; GLOBAL: MAIN 0x2094e660
g_textureMap DD 0

; GLOBAL: MAIN 0x2094e664
g_cellLatitude FIXED48 <0, 0, 0>

; Four parity entries per height, first outside the clouds, then inside.
; GLOBAL: MAIN 0x2094e66c
g_cloudPalette DB PARITY_COUNT DUP (0a2h)
               DB PARITY_COUNT DUP (0a3h)
               DB PARITY_COUNT DUP (0a4h)
               DB PARITY_COUNT DUP (0a5h)
               DB 0a3h, 0a4h, 0a4h, 0a3h
               DB 0a4h, 0a5h, 0a5h, 0a4h
               DB 0a5h, 0a6h, 0a6h, 0a5h
               DB 0a6h, 0a7h, 0a7h, 0a6h

INCLUDE environment\textured_scenery.inc

; Layer base followed by the four possible cell tops in meters.
; GLOBAL: MAIN 0x2094e7a0
g_cloudAltitudes DW (HEIGHT_COUNT + 1) DUP (0)

; GLOBAL: MAIN 0x2094e7aa
g_textureCommand DD 0

; GLOBAL: MAIN 0x2094e7ae
g_paletteEntry DW 0
