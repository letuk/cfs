; Scenery of the textured clouds near the aircraft. The variables are relative to
; g_cellLongitude, the first variable of this object.

CLOUD_COLOR_KIND EQU 69h ; High byte, the low byte is an entry of g_cloudPalette

; One side of a cell, if the row or column is drawn and the side is not hidden.
CloudFace MACRO enabled, visible, first, second, third, fourth
    LOCAL done
    BglTestMask enabled - g_cellLongitude, 1, done
    BglTestMask visible - g_cellLongitude, 1, done
    BglPolygon first, second, third, fourth
done LABEL WORD
ENDM

; Places the grid of a cloud layer. The points 1 to 3 give the turned unit vectors, point 4
; the origin of the layer. The code reads them from the point table of G3D.DLL.
; GLOBAL: MAIN 0x2094e68c
g_textureScenery LABEL WORD
    BglVariables g_cellLongitude
gridPosition LABEL BglScaledPositionCommand
    BglScaledPosition g_texturePosition - g_cellLongitude, 0, 0, 0, gridInvisible
    BglPoints 0, 5
        BglXyz 0, 0, 0
        BglXyz 1, 0, 0
        BglXyz 0, 1, 0
        BglXyz 0, 0, 1
gridOrigin LABEL BglVertex
        BglXyz 0, 0, 0
    BglReturn

gridInvisible LABEL WORD
    BglNative FinishCloudTransform
    BglReturn

; Draws one cell. The points 0 to 7 are the lower ends of the four sides, which rise to the top
; of a lower neighbor. 8 to 11 are the corners of the top, 12 to 15 those of the bottom.
; GLOBAL: MAIN 0x2094e6d0
g_cellScenery LABEL WORD
cellColor LABEL BglValueCommand
    BglBrightColor CLOUD_COLOR_KIND SHL 8
    CloudFace g_cellFaces.leadingRow, g_cellFaces.south, 4, 5, 11, 10
    CloudFace g_cellFaces.trailingColumn, g_cellFaces.west, 6, 7, 8, 11
    CloudFace g_cellFaces.trailingRow, g_cellFaces.north, 0, 1, 9, 8
    CloudFace g_cellFaces.leadingColumn, g_cellFaces.east, 2, 3, 10, 9
    BglTestMask g_viewHeight - g_cellLongitude, 8000h, drawCellTop

    ; A viewer below the base of the layer sees the bottom, all others the top.
    BglPolygon 12, 13, 14, 15
    BglReturn

drawCellTop LABEL WORD
    BglTestMask g_cellFaces.top - g_cellLongitude, 1, cellDone
    BglPolygon 8, 9, 10, 11
cellDone LABEL WORD
    BglReturn
