; Structures, constants and macros of the sky, the clouds and the daylight.

INCLUDE environment\cloud_definitions.inc

DrawCloudTexture PROTO ; 0x20939562
TestCloudContact PROTO ; 0x20939c83

SKY_VIEW EQU 1
SKY_MAP EQU 2

CumulusScenery STRUCT 2
    position DD ?
    drawing DD ?
CumulusScenery ENDS

; Signed random offsets from the origin of the cumulus grid.
CloudSeedPair STRUCT
    latitude DW ?
    longitude DW ?
CloudSeedPair ENDS

; Texture coordinates with 16 fraction bits.
CloudTextureOffset STRUCT
    x DD ?
    z DD ?
CloudTextureOffset ENDS

LayerPair STRUCT
    lower DW ?
    upper DW ?
LayerPair ENDS

; The last character of the file stem selects the layer.
CloudFileName STRUCT
    stem DB 5 DUP (?)
    digit DB ?
    terminator DB ?
CloudFileName ENDS

; Units and limits
FRACTION_BITS EQU 16
CELL_LEVEL EQU 8
CUMULUS_COUNT EQU 16 ; One seed pair, position and drawing for each
CELL_LONGITUDE EQU 1000000h ; 1/256 of a turn in BAM32
COLOR_WISP EQU 69afh
TEXTURE_SIDE EQU 256
CLOUD_PIXELS EQU TEXTURE_SIDE * TEXTURE_SIDE
CLOUD_PATH_SIZE EQU 256
FIRST_TEXTURE_X EQU 20 ; Initial horizontal offset in texture units
UNSET_CELL EQU 7fffh
UNCACHED_DENSITY EQU 1 ; Outside the set of masked densities

; Event chains and layer selectors
ENVIRONMENT_READY EQU 8
CUMULUS_BLOCK EQU 384h
LOWER_LAYER EQU 1
UPPER_LAYER EQU 2
LOWER_FROM_BELOW EQU 1
UPPER_FROM_ABOVE EQU 3
BELOW_CLOUDS EQU 0
IN_LOWER_CLOUD EQU 1
IN_UPPER_CLOUD EQU 3
ABOVE_CLOUDS EQU 4
HIGH_QUALITY EQU 2
NORMAL_DETAIL EQU 1
HIGH_DETAIL EQU 2
BANK_LIMIT EQU 1000h
ALL_WORD_BITS EQU 0ffffh
ALL_DWORD_BITS EQU 0ffffffffh
DENSITY_MASK EQU 0ff00h
CLEAR_VISIBILITY EQU 32000
MAX_HAZE_HEIGHT EQU 700

; Center the plane on the viewer at the altitude of the cloud base.
PlaceCloudPlane MACRO position, cloud
    mov     edi, ImportTable.global.state
    mov     ax, [edi].GLOBAL.visual_time.lla.lat.fraction
    mov     position.lat.fraction, ax
    mov     eax, [edi].GLOBAL.visual_time.lla.lat.whole
    mov     position.lat.whole, eax
    mov     ax, [edi].GLOBAL.visual_time.lla.lon.fraction
    mov     position.lon.fraction, ax
    mov     eax, [edi].GLOBAL.visual_time.lla.lon.whole
    mov     position.lon.whole, eax
    mov     ax, cloud.alt.fraction
    mov     position.alt.fraction, ax
    mov     eax, cloud.alt.whole
    mov     position.alt.whole, eax
ENDM

; Contact flags and color indices
INSIDE_CUMULUS EQU 8000h
INNER_CONTACT EQU 4
FULL_CONTACT EQU 8007h ; Inside flag and all three low bits
COLOR_CUMULUS_FILL EQU 690eh
COLOR_FAINT_WISP EQU 68afh
FIXED_PALETTE EQU 1 ; Selects palette 68h here. The wider meaning is unknown.
FLASH_LIMIT EQU 4000h
FLICKER_MASK EQU 1fh

; Distances in meters
VIEW_OFFSET EQU 16
NEAR_DISTANCE EQU 1500
FLAT_WISP_GAP EQU 52
THICK_WISP_GAP EQU 4
BELOW_WISP_GAP EQU 6
FLAT_DENSE_GAP EQU FLAT_WISP_GAP / 2
THICK_DENSE_GAP EQU THICK_WISP_GAP / 2
BELOW_DENSE_GAP EQU BELOW_WISP_GAP / 2

; BX is the signed gap. A hit leaves its magnitude in BX for the density test.
CheckWispDistance MACRO miss
    LOCAL compareGap, thickGap, below
    or      bx, bx
    jns     below
    neg     bx
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.cloud_thickness, 0
    jne     thickGap
    cmp     bx, FLAT_WISP_GAP

compareGap:
    ja      miss
    jmp     checkDenseAbove

thickGap:
    cmp     bx, THICK_WISP_GAP
    jmp     compareGap

below:
    je      miss
    cmp     bx, BELOW_WISP_GAP
    ja      miss
    jmp     checkDenseBelow
ENDM

; ZF is set on a dark tick. The last two indices run past the table.
SampleFlicker MACRO
    mov     g_fillColor.value, COLOR_FAINT_WISP
    mov     edi, ImportTable.global.state
    movzx   ebx, [edi].GLOBAL.tick18
    and     ebx, FLICKER_MASK
    mov     dl, g_cloudFlicker[ebx]
    or      dl, dl
ENDM

; R8 texture conversion
TEXTURE_DIRECTORY EQU 9006h
READ_ONLY_FILE EQU 2
UPDATE_TEXTURE EQU 2 ; Unlock mode. The meaning of the bit is unknown.
WISP_BASE EQU 0a0h
DENSE_BASE EQU 0a4h
WISP_SHIFT EQU 5
DENSE_SHIFT EQU 6
COVERAGE_FACTOR EQU 237 ; Empirical gain, 237/256
HALF_COVERAGE EQU 128
MAX_INTENSITY EQU 255

; Build the R8 path in place from the texture directory and a file stem.
CloudPath MACRO stem
    CALL_API resource_string_get, TEXTURE_DIRECTORY, OFFSET g_cloudPath, SIZEOF g_cloudPath
    CALL_API file_path_make, OFFSET g_cloudPath, 0, OFFSET g_cloudPath, OFFSET stem
ENDM

; Quantize AL into the active palette and advance the wrapped pixel count.
StorePixel MACRO
    mov     cl, g_textureShift
    shr     al, cl
    add     al, g_textureBase
    mov     [esi+edi], al
    inc     esi
    dec     bp
ENDM

; Cumulus geometry and contact bands
OUTER_CONTACT EQU 2
CONTACT_BANDS EQU INNER_CONTACT OR OUTER_CONTACT
WIDTH_RATIO EQU 0cccdh
INNER_RATIO EQU 0c000h
MIDDLE_RATIO EQU 0d99ah
OUTER_RATIO EQU 0ffffh
BIAS_SHIFT EQU 8
DENSITY_ROUNDING EQU 1000h
GRID_SHIFT EQU 2 ; One quarter of the spacing
FACE_SHIFT EQU 2 ; One quarter of a cloud dimension

; Only active cumulus with a nonzero altitude can be moved or drawn.
RequireCumulus MACRO inactive
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.visual_cloud_cumulus.active, 0
    je      inactive
    cmp     [edi].GLOBAL.visual_cloud_cumulus.altitude, 0
    je      inactive
ENDM

; ESI indexes the seed pair. EDI indexes the two position arrays.
PlaceCumulus MACRO
    mov     ax, g_cloudSeedPairs[esi].latitude
    call    SetCumulusLatitude
    mov     ax, g_cloudSeedPairs[esi].longitude
    call    SetCumulusLongitude
ENDM

; Keep the billboard at the aircraft altitude. EBX points to GLOBAL.
CopyDrawingAltitude MACRO
    mov     ax, [ebx].GLOBAL.plane0time.lla.alt.fraction
    mov     cx, WORD PTR [ebx].GLOBAL.plane0time.lla.alt.whole
    mov     dx, WORD PTR [ebx].GLOBAL.plane0time.lla.alt.whole[2]
    mov     g_cumulusDrawings[edi].alt.fraction, ax
    mov     WORD PTR g_cumulusDrawings[edi].alt.whole, cx
    mov     WORD PTR g_cumulusDrawings[edi].alt.whole[2], dx
ENDM

; Scale the width in CX by an unsigned Q16 ratio for the render bias.
SetCloudBias MACRO limit, ratio
    mov     ax, ratio
    mul     cx
    mov     WORD PTR limit, ax
    mov     WORD PTR limit[2], dx
    shr     limit, BIAS_SHIFT
ENDM

; Convert DX:AX:CX in meters to a longitude step in DX:CX:AX.
ConvertToLongitude MACRO origin
    mov     g_cloudLongitudeStep.fraction, cx
    mov     WORD PTR g_cloudLongitudeStep.whole, ax
    mov     WORD PTR g_cloudLongitudeStep.whole[2], dx
    CALL_MODULE utilities, UtilityLinkage, metersToLongitude, \
                OFFSET g_cloudLongitudeStep, origin, OFFSET g_cloudLatitudeStep
    mov     ax, g_cloudLatitudeStep.fraction
    mov     cx, WORD PTR g_cloudLatitudeStep.whole
    mov     dx, WORD PTR g_cloudLatitudeStep.whole[2]
ENDM

; Add EDX:EAX across 48 bits. The carry extends into the following filler word.
DriftCumulus MACRO axis
    add     DWORD PTR g_cumulusPositions[edi].axis.fraction, eax
    adc     DWORD PTR g_cumulusPositions[edi].axis.whole[2], edx
    add     DWORD PTR g_cumulusDrawings[edi].axis.fraction, eax
    adc     DWORD PTR g_cumulusDrawings[edi].axis.whole[2], edx
ENDM

; Solar angles in BAM16 and light components in signed 1.15
DAYS_PER_YEAR EQU 365
SEASON_OFFSET EQU 650h ; Phase correction in BAM16
TILT_SINE EQU 1004h ; Signed 1.15
METERS_PER_LAT_UNIT EQU 305
SHADOW_CUTOFF EQU 256
DIFFUSE_LIMIT EQU 1000h
HALF_INTENSITY EQU 4000h
DAYLIGHT EQU 1
TWILIGHT EQU 2
NIGHT EQU 4
TWILIGHT_LIMIT EQU 7000
NIGHT_LIMIT EQU 384
SHADOW_LIMIT EQU 1510
MOONLIGHT_MIN EQU 1c00h
NIGHT_MIN EQU 1000h
RED_PEAK_DEPTH EQU 1000
RED_DEPTH EQU 4000
RED_HEIGHT EQU 6000
REDNESS_SHIFT EQU 5

; BX supplies the angle in BAM16.
AngleSinCos MACRO sine, cosine
    ALIGN_STACK
    push    OFFSET cosine
    push    OFFSET sine
    PushWordSlot bx
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK
ENDM

; Multiply signed 1.15 values. Return the truncated product in DX.
MultiplyFraction MACRO factor
    imul    factor
    add     ax, ax
    adc     dx, dx
ENDM

; Preserve the low word of the component.
ScaleLight MACRO component
    mov     ax, WORD PTR [edi].GLOBAL.component[2]
    MultiplyFraction bx
    mov     WORD PTR [edi].GLOBAL.component[2], dx
ENDM

; Grid search
MAX_SEED_DISTANCE EQU 7fffffffh

; Convert an aircraft coordinate to a cell and recover its origin.
FindCell MACRO coordinate, seed, toCell, fromCell
    mov     edi, ImportTable.global.state
    CALL_MODULE facilities, FacilityLinkage, toCell, ADDR coordinate, CELL_LEVEL
    mov     edi, ImportTable.global.state
    mov     bx, ax
    ALIGN_STACK
    lea     eax, [edi].GLOBAL.seed.filler
    push    eax
    push    CELL_LEVEL
    PushWordSlot bx
    CALL_LINK facilities, FacilityLinkage, fromCell
    RESTORE_STACK
ENDM

; Snap one layer to the nearest grid point on each axis.
SnapLayer MACRO cloud, scale
    mov     ebx, scale
    call    SetCloudSpacing
    mov     eax, cloud.lon.whole
    call    SnapLongitude
    mov     cloud.lon.whole, eax
    mov     eax, cloud.lat.whole
    call    SnapLatitude
    mov     cloud.lat.whole, eax
ENDM

; Untextured layers
LOWER_BRIGHTNESS EQU 4000h
UPPER_LAT_OFFSET EQU 32768
UPPER_LON_OFFSET EQU 0c00000h

; Apply one signed grid step on each axis. A zero step still propagates carry.
DrawTile MACRO latOp, latCarry, latitude, lonOp, lonCarry, longitude
    mov     ax, WORD PTR g_layerLatitude
    mov     dx, WORD PTR g_layerLatitude[2]
    IFIDNI <latitude>, <0>
        latOp   ax, 0
        latCarry dx, 0
    ELSE
        latOp   ax, WORD PTR latitude
        latCarry dx, WORD PTR latitude[2]
    ENDIF
    mov     bx, WORD PTR g_layerLongitude
    mov     cx, WORD PTR g_layerLongitude[2]
    IFIDNI <longitude>, <0>
        lonOp   bx, 0
        lonCarry cx, 0
    ELSE
        lonOp   bx, WORD PTR longitude
        lonCarry cx, WORD PTR longitude[2]
    ENDIF
    mov     si, g_layerAltitude
    mov     di, g_layerAltitudeHigh
    call    DrawLayerTile
ENDM

; Texture movement
CLOUD_RENDER_SCALE EQU 4000h

; BX and BP receive the direction and speed of the first matching band.
SelectWind MACRO band, miss
    mov     bx, [edi].GLOBAL.average_winds.wnd_&band&_dir
    mov     bp, [edi].GLOBAL.average_winds.wnd_&band&_vel
    cmp     ax, [edi].GLOBAL.average_winds.wnd_&band&_top
    ja      miss
    cmp     ax, [edi].GLOBAL.average_winds.wnd_&band&_bot
    jb      miss
    jmp     applyWind
ENDM

; Move a layer through the shared texture origin, then copy it back.
AdvanceTexture MACRO origin, layer, scale
    mov     eax, origin.x
    mov     g_textureOffset.x, eax
    mov     eax, origin.z
    mov     g_textureOffset.z, eax
    mov     ax, [edi].GLOBAL.layer.altitude
    mov     cx, scale
    call    MoveCloudTexture
    mov     eax, g_textureOffset.x
    mov     origin.x, eax
    mov     eax, g_textureOffset.z
    mov     origin.z, eax
ENDM

; Temporary rendering state
CLOUD_VISIBILITY_LIMIT EQU 8191
MAX_VISIBILITY EQU 32767

SaveVisibility MACRO
    mov     edi, ImportTable.global.state
    mov     ax, [edi].GLOBAL.average_visib_filtered.visib
    mov     g_savedVisibility, ax
ENDM

; Cumulus transfer protocol
IMPORT_BLOCK EQU 1
IMPORT_FIELD EQU 2
IMPORT_DONE EQU 3
EXPORT_BLOCK EQU 5
EXPORT_FIELD EQU 6
EXPORT_DONE EQU 7
IMPORT_DELAY EQU 3
TRANSFER_WIDTH EQU 4

; Select a field without changing the carry from the previous test.
TransferField MACRO pointer, field, status
    lea     pointer, field
    mov     ecx, SIZEOF field
    mov     ax, status
ENDM

; Delayed cloud contact
CONTACT_DELAY EQU 10
CONTACT_DENSITY EQU 0c000h
LAYER_CONTACT EQU 8005h ; Delayed contact. The low bit has no confirmed meaning.
