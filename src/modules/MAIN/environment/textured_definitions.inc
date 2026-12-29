; Structures and constants of the textured clouds near the aircraft.

; The first four flags select the facing sides for each half of the grid.
; The next four account for neighbors. The last controls the top polygon.
CellFaces STRUCT 2
    leadingRow DW ?
    trailingRow DW ?
    leadingColumn DW ?
    trailingColumn DW ?
    south DW ?
    north DW ?
    east DW ?
    west DW ?
    top DW ?
CellFaces ENDS

; The same palette lookup supplies both tests.
CloudThresholds STRUCT
    drawing DB ?
    contact DB ?
CloudThresholds ENDS

; BX holds the column in BL and the row in BH. Each wraps at 256 cells.
; The signed latitude and longitude counts locate the texture repeat
; relative to the layer origin.
; The x and z bytes locate the cell within that repeat before the wind shift.
; The fractional offsets and the two unknown words are never read here.
TextureCell STRUCT 2
    cell      DW ?
    latitude  DW ?
    longitude DW ?
    xOffset   DB ?
    x         DB ?
    unknown08 DW ?
    zOffset   DB ?
    z         DB ?
    unknown0C DW ?
TextureCell ENDS

; The grid extends 16 cells on either side of the viewer, including the center.
GRID_RADIUS_BITS EQU 4
GRID_RADIUS      EQU 1 SHL GRID_RADIUS_BITS
CELL_PARITY_MASK EQU 0101h
PARITY_COUNT     EQU 4
HEIGHT_COUNT     EQU 4
MAX_CLOUD_LEVEL  EQU HEIGHT_COUNT - 1
HEIGHT_INTERVALS EQU HEIGHT_COUNT - 1
HEIGHT_THIRD_Q31 EQU 55555555h ; One third in signed Q31
CLOUD_COLOR_BASE EQU 0a200h
DWORD_INDEX_BITS EQU 2

; The density byte in AL has already passed the threshold. Return the height
; index in AX. Values above the last level share its height and color.
CloudLevel MACRO threshold
    LOCAL inRange
    sub     al, threshold
    xor     ah, ah
    cmp     ax, MAX_CLOUD_LEVEL
    jb      inRange
    mov     ax, MAX_CLOUD_LEVEL
inRange:
ENDM

; Positions in the G3D point table. Leave the clip codes and shade intact.
StorePoint MACRO point
    mov     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.x, eax
    mov     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.y, ecx
    mov     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.z, edx
ENDM

AddToPoint MACRO point
    add     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.x, eax
    add     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.y, ecx
    add     [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.z, edx
ENDM

LoadPoint MACRO point, regX, regY, regZ
    mov     regX, [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.x
    mov     regY, [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.y
    mov     regZ, [esi + (point) * SIZEOF BglTablePoint].BglTablePoint.z
ENDM

LoadVector MACRO regX, regY, regZ, vector
    mov     regX, vector.x
    mov     regY, vector.y
    mov     regZ, vector.z
ENDM

StoreVector MACRO vector, regX, regY, regZ
    mov     vector.x, regX
    mov     vector.y, regY
    mov     vector.z, regZ
ENDM

AddVector MACRO regX, regY, regZ, vector
    add     regX, vector.x
    add     regY, vector.y
    add     regZ, vector.z
ENDM

SubtractVector MACRO regX, regY, regZ, vector
    sub     regX, vector.x
    sub     regY, vector.y
    sub     regZ, vector.z
ENDM

; BX is the current cell, DI its level and ESI the point table.
; A gap leaves the whole side visible. A shorter neighbor raises the
; two lower endpoints. A neighbor of equal or greater height hides the side.
CheckNeighbor MACRO columnDelta, rowDelta, side, firstPoint
    LOCAL hideSide, done
    push    ebx
    add     bl, columnDelta
    add     bh, rowDelta
    movzx   ebx, bx
    add     ebx, g_textureMap
    mov     al, [ebx]
    cmp     al, g_cloudThreshold.drawing
    jb      done

    CloudLevel g_cloudThreshold.drawing
    cmp     ax, di
    jae     hideSide
    movzx   ebp, ax
    mov     ebp, g_heightVectors[ebp * TYPE g_heightVectors]
    LoadVector eax, ecx, edx, [ebp].XYZ32
    AddToPoint firstPoint
    AddToPoint firstPoint + 1
    jmp     done

hideSide:
    mov     g_cellFaces.side, 0
done:
    pop     ebx
ENDM

; The layer offsets have 16 fraction bits. Save the high fraction byte
; and use the low byte of the whole part for sampling.
OFFSET_FRACTION_BYTE EQU FRACTION_BITS / 8 - 1
OFFSET_CELL_BYTE     EQU FRACTION_BITS / 8

; Save the fractional wind offset. Set the grid scale and the base in meters.
; Only the low word of the whole altitude is written.
PrepareCloudGrid MACRO layerOffset, cloud, scale
    mov     al, BYTE PTR g_layerOffsets[layerOffset + OFFSET_FRACTION_BYTE].x
    mov     g_textureCell.xOffset, al
    mov     al, BYTE PTR g_layerOffsets[layerOffset + OFFSET_FRACTION_BYTE].z
    mov     g_textureCell.zOffset, al
    mov     ax, [edi].GLOBAL.cloud.altitude
    mov     bx, [edi].GLOBAL.cloud.height
    mov     g_textureHeight, bx
    shr     bx, 1
    sub     ax, bx
    mov     WORD PTR g_texturePosition.alt.whole, ax
    mov     gridPosition.metersPerUnit, scale
ENDM

; Point 0 is in EAX, EBX, ECX. Subtract it from a transformed unit point.
GridStep MACRO point, stepVector
    LoadPoint point, edx, edi, ebp
    sub     edx, eax
    sub     edi, ebx
    sub     ebp, ecx
    StoreVector stepVector, edx, edi, ebp
ENDM

; Extend a horizontal step to the edge of the grid.
GridSpan MACRO spanVector
    shl     edx, GRID_RADIUS_BITS
    shl     edi, GRID_RADIUS_BITS
    shl     ebp, GRID_RADIUS_BITS
    StoreVector spanVector, edx, edi, ebp
ENDM

; The four cuts start at full height. Set the lowest to a third of that
; height, then divide the remainder into three equal intervals.
; Work down from the top to keep the rounding of the signed division.
SetHeightCuts MACRO lowest, first, second
    imul    g_heightFraction
    shld    edx, eax, 1
    mov     eax, lowest
    sub     eax, edx
    mov     lowest, edx
    cdq
    idiv    g_heightDivisor
    sub     second, eax
    shl     eax, 1
    sub     first, eax
ENDM

; Scale one component of the transformed vertical unit by the layer
; thickness in EBX, with 16 fraction bits, then split it into four cuts.
ScaleHeight MACRO component
    mov     eax, g_cellHeight.&component
    imul    ebx
    shrd    eax, edx, FRACTION_BITS
    mov     g_cloudHeights[2 * SIZEOF XYZ32].&component, eax
    mov     g_cloudHeights[SIZEOF XYZ32].&component, eax
    mov     g_cloudHeights.&component, eax
    mov     g_cellHeight.&component, eax
    SetHeightCuts g_cellHeight.&component, g_cloudHeights.&component, \
                  g_cloudHeights[SIZEOF XYZ32].&component
ENDM

; Apply the whole-cell part of the wind offset. The two bytes wrap separately.
ShiftCloudCell MACRO layerOffset
    sub     bl, BYTE PTR g_layerOffsets[layerOffset + OFFSET_CELL_BYTE].x
    sub     bh, BYTE PTR g_layerOffsets[layerOffset + OFFSET_CELL_BYTE].z
ENDM
