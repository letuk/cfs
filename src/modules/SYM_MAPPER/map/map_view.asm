; The map's rotation, lighting and rendering share an assembler object.
; Evidence includes the register interface between the rotation routines,
; the inline zoom table and the aligned module calls also seen in WINDOW.
; See reference/map_view_reference.c for the C description.

INCLUDE map\map_view.inc

.data

PUBLIC g_mapSearchArea, g_viewAltitude, g_pitch, g_bank, g_heading
PUBLIC g_sinPitch, g_sinBank, g_sinHeading, g_cosPitch, g_cosBank
PUBLIC g_cosHeadingCosBank, g_sinHeadingSinBank, g_cosHeadingSinBank
PUBLIC g_sinHeadingCosBank, g_sinPitchCosHeadingCosBank, g_cosHeading
PUBLIC g_bankSin, g_headingSin, g_pitchSin, g_bankCos, g_headingCos, g_pitchCos
PUBLIC g_renderWindow, g_renderView, g_panelShade

; The retail assembler aligned its variables to 16 bytes. MASM 6.11 only
; aligns .data to four, so this fills the gap after the C variables.
alignmentGap DD 3 DUP (0)

; Horizontal and vertical search ranges in meters.
; GLOBAL: SYM_MAPPER 0x20a952b0
g_mapSearchArea SearchArea <0, 0, 0, SEARCH_HORIZONTAL, SEARCH_VERTICAL, OFFSET UpdateSearchArea>
; GLOBAL: SYM_MAPPER 0x20a952c8
g_viewAltitude Fixed48 <0, 0, 0>

; Angles in turns, then Q15 matrix intermediates and sine/cosine results.
; GLOBAL: SYM_MAPPER 0x20a952d0
g_pitch DW 0
; GLOBAL: SYM_MAPPER 0x20a952d2
g_bank DW 0
; GLOBAL: SYM_MAPPER 0x20a952d4
g_heading DW 0
; GLOBAL: SYM_MAPPER 0x20a952d6
g_sinPitch DW 0
; GLOBAL: SYM_MAPPER 0x20a952d8
g_sinBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952da
g_sinHeading DW 0
; GLOBAL: SYM_MAPPER 0x20a952dc
g_cosPitch DW 0
; GLOBAL: SYM_MAPPER 0x20a952de
g_cosBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952e0
g_cosHeadingCosBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952e2
g_sinHeadingSinBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952e4
g_cosHeadingSinBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952e6
g_sinHeadingCosBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952e8
g_sinPitchCosHeadingCosBank DW 0
; GLOBAL: SYM_MAPPER 0x20a952ea
g_cosHeading DW 0
; GLOBAL: SYM_MAPPER 0x20a952ec
g_bankSin DW 0
; GLOBAL: SYM_MAPPER 0x20a952ee
g_headingSin DW 0
; GLOBAL: SYM_MAPPER 0x20a952f0
g_pitchSin DW 0
; GLOBAL: SYM_MAPPER 0x20a952f2
g_bankCos DW 0
; GLOBAL: SYM_MAPPER 0x20a952f4
g_headingCos DW 0
; GLOBAL: SYM_MAPPER 0x20a952f6
g_pitchCos DW 0
; GLOBAL: SYM_MAPPER 0x20a952f8
g_renderWindow DD 0
; GLOBAL: SYM_MAPPER 0x20a952fc
g_renderView DD 0

; A square around the eye, with the same commands as WINDOW 0x20ad74b5.
; GLOBAL: SYM_MAPPER 0x20a95300
g_panelShade DW DEFINE_VERTICES, 0, 4
    DW  PANEL_EXTENT,  PANEL_EXTENT, VERTEX_FORMAT
    DW -PANEL_EXTENT,  PANEL_EXTENT, VERTEX_FORMAT
    DW -PANEL_EXTENT, -PANEL_EXTENT, VERTEX_FORMAT
    DW  PANEL_EXTENT, -PANEL_EXTENT, VERTEX_FORMAT
    DW BEGIN_FACE, FIRST_VERTEX, 0, NEXT_VERTEX, 1, NEXT_VERTEX, 2, NEXT_VERTEX, 3
    DW END_FACE, END_OBJECT, 0, 0

.code

PUBLIC g_zoomHeights, g_mapPitch

; Knots at 128 zoom units. Retail skips the 18-bit mask and ends with
; six zero entries. The caller must keep both indices within this table.
; GLOBAL: SYM_MAPPER 0x20a92820
g_zoomHeights DD 0000000fh, 0000003fh, 0000007fh, 000000ffh
    DD 000001ffh, 000003ffh, 000007ffh, 00000fffh
    DD 00001fffh, 00003fffh, 00007fffh, 0000ffffh
    DD 0001ffffh, 0007ffffh, 000fffffh, 001fffffh
    DD 003fffffh, 007fffffh, 00ffffffh, 01ffffffh
    DD 03ffffffh, 07ffffffh, 6 DUP (0)
; GLOBAL: SYM_MAPPER 0x20a92890
g_mapPitch DW QUARTER_TURN

; Stack inputs: zoom and output height pointers. Returns the height in
; the fraction and whole fields, preserving the padding word.
; FUNCTION: SYM_MAPPER 0x20a92892
GetZoomAltitude PROC USES ebx esi edi, zoom:DWORD, altitude:DWORD
    mov     ebx, zoom
    mov     bx, [ebx]
    push    bx
    and     ebx, ZOOM_MASK
    mov     cl, ZOOM_INDEX_SHIFT
    shr     ebx, cl
    mov     ax, WORD PTR g_zoomHeights[ebx]
    mov     dx, WORD PTR g_zoomHeights[ebx+2]
    mov     di, WORD PTR g_zoomHeights[ebx+4]
    mov     si, WORD PTR g_zoomHeights[ebx+6]

    ; Interpolate between successive knots. Keep the lower knot on
    ; the stack while calculating the signed difference in SI:DI.
    pop     cx
    push    dx
    push    ax
    sub     di, ax
    sbb     si, dx
    and     cx, ZOOM_INTERVAL - 1
    mov     ch, cl
    xor     cl, cl
    ; Retail loads DX:AX before packing the same difference in EAX.
    mov     dx, si
    mov     ax, di
    mov     ax, si
    shl     eax, 16
    mov     ax, di
    movsx   ecx, cx
    add     ecx, ecx
    imul    ecx

    pop     di
    pop     si
    shr     eax, 16
    add     ax, di
    adc     dx, si
    movsx   edx, dx
    ExpandAltitude
    mov     ebx, altitude
    mov     [ebx].Fixed48.whole, edx
    mov     [ebx].Fixed48.fraction, ax
    ret
GetZoomAltitude ENDP

; Stack input: output matrix. Clobbers ESI, EBX, ECX, EDX and EAX.
; FUNCTION: SYM_MAPPER 0x20a9291c
BuildMapMatrix PROC matrix:DWORD
    mov     esi, matrix
    mov     cx, g_pitch
    mov     bx, g_bank
    mov     dx, g_heading
    call    ResolveMapAngles
    ret
BuildMapMatrix ENDP

; ESI points to the output matrix. CX, BX and DX hold pitch, bank
; and heading. Returns the completed matrix through ESI.
; FUNCTION: SYM_MAPPER 0x20a92940
ResolveMapAngles PROC
    push    ecx
    mov     ecx, ebx
    MapSinCos cx, g_bankSin, g_bankCos
    pop     ecx
    MapSinCos cx, g_pitchSin, g_pitchCos
    MapSinCos dx, g_headingSin, g_headingCos
    call    ComposeMapMatrix
    ret
ResolveMapAngles ENDP

; ESI points to the output matrix. The three sine/cosine pairs are
; in the globals above. Each product is truncated before reuse.
; FUNCTION: SYM_MAPPER 0x20a929dd
ComposeMapMatrix PROC
    mov     ax, g_pitchSin
    mov     cx, g_pitchCos
    mov     g_sinPitch, ax
    mov     g_cosPitch, cx
    neg     ax
    mov     [esi].ROTMTRX.m6, ax

    mov     ax, g_bankSin
    mov     cx, g_bankCos
    mov     g_sinBank, ax
    mov     g_cosBank, cx
    MultiplyQ15 ax, g_cosPitch
    mov     [esi].ROTMTRX.m4, dx
    MultiplyQ15 g_cosBank, g_cosPitch
    mov     [esi].ROTMTRX.m5, dx

    mov     ax, g_headingSin
    mov     cx, g_headingCos
    mov     g_sinHeading, ax
    mov     g_cosHeading, cx
    MultiplyQ15 ax, g_cosPitch
    mov     [esi].ROTMTRX.m3, dx
    MultiplyQ15 g_cosPitch, g_cosHeading
    mov     [esi].ROTMTRX.m9, dx

    ; Combine heading and bank, then apply pitch to the cross terms.
    MultiplyQ15 g_cosHeading, g_sinBank
    mov     g_cosHeadingSinBank, dx
    MultiplyQ15 g_cosHeading, g_cosBank
    mov     g_cosHeadingCosBank, dx
    MultiplyQ15 dx, g_sinPitch
    mov     g_sinPitchCosHeadingCosBank, dx
    MultiplyQ15 g_sinHeading, g_sinBank
    mov     g_sinHeadingSinBank, dx
    MultiplyQ15 dx, g_sinPitch
    add     dx, g_cosHeadingCosBank
    mov     [esi].ROTMTRX.m1, dx
    mov     ax, g_sinHeadingSinBank
    add     ax, g_sinPitchCosHeadingCosBank
    mov     [esi].ROTMTRX.m8, ax

    MultiplyQ15 g_sinHeading, g_cosBank
    mov     g_sinHeadingCosBank, dx
    MultiplyQ15 g_sinPitch, dx
    sub     dx, g_cosHeadingSinBank
    mov     [esi].ROTMTRX.m2, dx
    MultiplyQ15 g_cosHeadingSinBank, g_sinPitch
    sub     dx, g_sinHeadingCosBank
    mov     [esi].ROTMTRX.m7, dx
    ret
ComposeMapMatrix ENDP

OPTION PROLOGUE:NONE
OPTION EPILOGUE:NONE

; No arguments. Clobbers EDI and volatile registers. Draw the panel
; shade only in low light with the panel lights switched on.
; FUNCTION: SYM_MAPPER 0x20a92b6b
DrawPanelShade PROC
    LOCAL identity:ROTMTRX
    push    ebp
    mov     ebp, esp
    add     esp, -MATRIX_FRAME_SIZE
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.time_of_day_master, DAYLIGHT
    jnz     done
    test    [edi].GLOBAL.panel_lights, ALL_PANEL_LIGHTS
    jz      done
    cmp     [edi].GLOBAL.brightness, HALF_BRIGHTNESS
    jae     done

    mov     [edi].GLOBAL.visualX, 0
    mov     [edi].GLOBAL.visualY, 0
    mov     [edi].GLOBAL.visualZ, 0

    ; Retail defect at 0x20a92bc0. EDI (GLOBAL) is added to the
    ; stack address on all nine writes. G3D receives the unfilled
    ; local. WINDOW 0x20ad750a uses the local alone.
    mov     identity[edi].m1, Q15_ONE
    mov     identity[edi].m2, 0
    mov     identity[edi].m3, 0
    mov     identity[edi].m4, 0
    mov     identity[edi].m5, Q15_ONE
    mov     identity[edi].m6, 0
    mov     identity[edi].m7, 0
    mov     identity[edi].m8, 0
    mov     identity[edi].m9, Q15_ONE
    CALL_MODULE graphics3D, Graphics3DLinkage, setViewMatrix, ADDR identity

    mov     [edi].GLOBAL.scolor_var, PANEL_SHADE
    push    [edi].GLOBAL.shadow_density
    mov     [edi].GLOBAL.shadow_density, PANEL_DENSITY
    CALL_MODULE graphics3D, Graphics3DLinkage, drawObject, OFFSET g_panelShade
    pop     [edi].GLOBAL.shadow_density
done:
    leave
    ret
DrawPanelShade ENDP

; Stack input: output matrix. Sets the visual position and the
; downward-looking, heading-relative view for WINDOW.
; FUNCTION: SYM_MAPPER 0x20a92c78
PrepareMapView PROC USES ebx esi edi, matrix:DWORD
    LOCAL height:Fixed48
    push    ebp
    mov     ebp, esp
    add     esp, -SIZEOF Fixed48
    push    ebx
    push    esi
    push    edi
    mov     edi, ImportTable.global.state
    mov     ax, g_mapPitch
    mov     g_pitch, ax
    xor     ax, ax
    mov     g_bank, ax
    mov     eax, [edi].GLOBAL.aircraftHeading
    shr     eax, 16
    mov     g_heading, ax

    mov     ebx, [edi].GLOBAL.pcurrent_viewblock
    mov     [edi].GLOBAL.xfrm_zoom_c, MAP_ZOOM_WHOLE
    lea     eax, height
    push    eax
    lea     eax, [ebx].VIEWBLOCK.zoomLevel
    push    eax
    call    GetZoomAltitude

    ; Double the zoom height and add the signed 16.16 ground altitude.
    ; Unlike GetMapAltitude, this path sign-extends the high word directly.
    mov     ax, height.fraction
    mov     edx, height.whole
    mov     edi, ImportTable.global.state
    add     ax, ax
    adc     edx, edx
    mov     ebx, [edi].GLOBAL.ground_alt
    mov     ecx, ebx
    sar     ecx, 16
    add     ax, bx
    adc     edx, ecx
    mov     g_viewAltitude.whole, edx
    mov     g_viewAltitude.fraction, ax
    mov     edi, ImportTable.global.state
    ExpandAltitude
    mov     [edi].GLOBAL.visualAltitude.fraction, ax
    mov     [edi].GLOBAL.visualAltitude.whole, edx

    mov     ebx, [edi].GLOBAL.pcurrent_awind
    mov     g_renderWindow, ebx
    mov     edi, ImportTable.global.state
    mov     ebx, [ebx].AWIND.viewblock
    mov     g_renderView, ebx
    CALL_API memory_copy, ADDR [edi].GLOBAL.visualLatitude, ADDR [ebx].VIEWBLOCK.centerLocation, 2 * SIZEOF Fixed48

    push    matrix
    call    BuildMapMatrix
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.xfrm_zoom_f, Q15_ONE
    CALL_MODULE window, WindowLinkage, scaleViewMatrix, matrix
    pop     edi
    pop     esi
    pop     ebx
    leave
    ret     4
PrepareMapView ENDP

OPTION PROLOGUE:PROLOGUEDEF
OPTION EPILOGUE:EPILOGUEDEF

; Stack input: map window. Saves the renderer's visibility and horizon
; settings across the map pass.
; FUNCTION: SYM_MAPPER 0x20a92da6
DrawMapView PROC USES ebx esi edi, mapWindow:DWORD
    push    ebp
    mov     eax, mapWindow
    mov     g_renderWindow, eax
    CALL_MODULE main, MainLinkage, checkSearchArea, OFFSET g_mapSearchArea

    mov     edi, ImportTable.global.state
    mov     ebx, [edi].GLOBAL.pcurrent_viewblock
    push    mapWindow
    call    UpdateMap
    mov     ax, MAP_VISIBILITY
    xchg    [edi].GLOBAL.filteredVisibility, ax
    push    ax
    push    [edi].GLOBAL.generate_horizon
    mov     al, [edi].GLOBAL.surface_type
    mov     ah, [edi].GLOBAL.surface_condition
    push    ax
    push    edi
    push    mapWindow
    call    RenderMapLayers

    ; Retail reads the new surface bytes into AX and discards the old pair.
    pop     edi
    pop     ax
    mov     ah, [edi].GLOBAL.surface_condition
    mov     al, [edi].GLOBAL.surface_type
    pop     [edi].GLOBAL.generate_horizon
    pop     [edi].GLOBAL.filteredVisibility
    pop     ebp
    ret
DrawMapView ENDP

; Stack input: map window. The actual render target is g_renderWindow.
; Draw terrain in map colors, then the panel shade, grid and airports.
; FUNCTION: SYM_MAPPER 0x20a92e3e
RenderMapLayers PROC USES ebx esi edi, mapWindow:DWORD
    mov     eax, mapWindow
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.c_water_map
    mov     [edi].GLOBAL.watcol, eax
    mov     eax, [edi].GLOBAL.c_ground_map
    mov     [edi].GLOBAL.gndcol, eax
    mov     [edi].GLOBAL.time_of_day, DAYLIGHT
    mov     [edi].GLOBAL.map_view, 1
    push    [edi].GLOBAL.crash_flag
    push    [edi].GLOBAL.ground_texture
    mov     ax, [edi].GLOBAL.map_ground_textures
    mov     [edi].GLOBAL.ground_texture, ax
    CALL_MODULE window, WindowLinkage, drawView, g_renderWindow

    mov     edi, ImportTable.global.state
    pop     [edi].GLOBAL.ground_texture
    call    DrawPanelShade
    mov     edi, ImportTable.global.state
    pop     [edi].GLOBAL.crash_flag
    mov     [edi].GLOBAL.map_view, 0
    mov     esi, [edi].GLOBAL.pcurrent_awind
    push    esi
    call    DrawMapGrid
    push    esi
    call    DrawAirports
    ret
RenderMapLayers ENDP

END
