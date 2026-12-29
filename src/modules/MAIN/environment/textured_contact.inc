; Density and contact at the position of the viewer.

; Sample the cloud texture at the viewer's position. AX selects the layer.
; AH is zero if unavailable. Otherwise AH is one, AL is the density,
; CX the original cell and BX the wind-shifted cell, column in the low byte.
; EDI points to GLOBAL on return. Clobbers EDX.
; FUNCTION: MAIN 0x20939a9f
SampleCloud PROC
    mov     g_textureCloud, ax
    mov     g_textureCommand, OFFSET g_lowerTextureScenery
    mov     g_cellLatitude.whole, LOWER_CLOUD_SCALE
    mov     g_textureOrigin, OFFSET g_lowerCloud
    cmp     ax, UPPER_LAYER
    jne     loadTexture
    mov     g_textureCommand, OFFSET g_upperTextureScenery
    mov     g_cellLatitude.whole, UPPER_CLOUD_SCALE
    mov     g_textureOrigin, OFFSET g_upperCloud

loadTexture:
    ; The scenery selects the texture and sets the availability flag.
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, g_textureCommand
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.texture_avail, ALL_WORD_BITS
    je      unavailable

    ; Divide 256 in Q16 by the layer scale to get the spacing
    ; between texture repeats in whole meters.
    mov     eax, CELL_LONGITUDE
    xor     edx, edx
    div     g_cellLatitude.whole
    mov     g_cellLatitude.whole, eax

    ; Divide the latitude difference in meters by that spacing.
    ; The signed whole part counts repeats. The high fraction byte
    ; selects the row within the 256 by 256 texture.
    mov     ebx, g_textureOrigin
    mov     eax, [edi].GLOBAL.visual_time.lla.lat.whole
    sub     eax, [ebx].LATLONALT.lat.whole
    cdq
    shld    edx, eax, FRACTION_BITS
    shl     eax, FRACTION_BITS
    mov     ebx, g_cellLatitude.whole
    idiv    ebx
    mov     ch, ah
    sar     eax, FRACTION_BITS
    mov     g_textureCell.latitude, ax

    ; Subtract the origin in 48-bit longitude and convert to meters
    ; at the viewer's latitude before selecting the column.
    push    ecx
    mov     ax, [edi].GLOBAL.visual_time.lla.lon.fraction
    mov     cx, WORD PTR [edi].GLOBAL.visual_time.lla.lon.whole
    mov     dx, WORD PTR [edi].GLOBAL.visual_time.lla.lon.whole[2]
    mov     ebx, g_textureOrigin
    sub     ax, [ebx].LATLONALT.lon.fraction
    sbb     cx, WORD PTR [ebx].LATLONALT.lon.whole
    sbb     dx, WORD PTR [ebx].LATLONALT.lon.whole[2]
    mov     g_cloudLatitudeStep.fraction, ax
    mov     WORD PTR g_cloudLatitudeStep.whole, cx
    mov     WORD PTR g_cloudLatitudeStep.whole[2], dx
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, \
                OFFSET g_cloudLatitudeStep, ADDR [edi].GLOBAL.visual_time.lla, OFFSET g_cloudLongitudeStep

    ; Divide the signed Q16 distance by the same spacing as latitude.
    mov     eax, DWORD PTR g_cloudLongitudeStep.fraction
    movsx   edx, WORD PTR g_cloudLongitudeStep.whole[2]
    mov     ebx, g_cellLatitude.whole
    idiv    ebx
    pop     ecx
    mov     cl, ah
    sar     eax, FRACTION_BITS
    mov     g_textureCell.longitude, ax

    ; Callers pass 1 or 2. This test defaults to the upper offset,
    ; whereas the texture selection above defaults to the lower layer.
    movzx   ebx, cx
    cmp     g_textureCloud, LOWER_LAYER
    jne     shiftUpper
    ShiftCloudCell 0
    jmp     readPixel

shiftUpper:
    ShiftCloudCell SIZEOF CloudTextureOffset

readPixel:
    ; The availability test is the only guard. A null result from
    ; lockTexture would be dereferenced here.
    push    ecx
    push    ebx
    CALL_MODULE graphics2d, Graphics2DLinkage, lockTexture, [edi].GLOBAL.txtr_seg, 0, 0
    add     ebx, eax
    mov     al, [ebx]
    mov     ah, 1
    push    eax
    CALL_MODULE graphics2d, Graphics2DLinkage, unlockTexture, [edi].GLOBAL.txtr_seg, 0
    pop     eax
    pop     ebx
    pop     ecx
    ret

unavailable:
    xor     ax, ax
    ret
SampleCloud ENDP

; Test the viewer's altitude against the sampled cloud. AX selects the layer.
; On contact AX is one and BX is the byte offset of the top in g_cloudAltitudes.
; On a miss AX is zero and BX is the signed gap in meters, positive below
; the cloud, negative above and zero when no cloud was sampled.
; CX retains the original cell on a valid sample. The wisp test can use it
; as a distance after a lower-layer hit. EDI points to GLOBAL. Clobbers EDX.
; FUNCTION: MAIN 0x20939c83
TestCloudContact PROC
    push    eax
    push    eax
    call    SetCloudThreshold
    pop     eax

    ; Keep the layer on the stack for the sample after computing the cuts.
    cmp     ax, UPPER_LAYER
    mov     edi, ImportTable.global.state
    mov     ax, [edi].GLOBAL.visual_cloud_1.altitude
    mov     bx, [edi].GLOBAL.visual_cloud_1.height
    jne     setAltitudes
    mov     ax, [edi].GLOBAL.visual_cloud_2.altitude
    mov     bx, [edi].GLOBAL.visual_cloud_2.height

setAltitudes:
    ; Halving and doubling an odd height drops one meter from the top.
    ; The drawing code uses the full layer height.
    shr     bx, 1
    sub     ax, bx
    mov     g_cloudAltitudes, ax
    mov     g_cloudAltitudes[TYPE g_cloudAltitudes], ax
    mov     g_cloudAltitudes[2 * TYPE g_cloudAltitudes], ax
    mov     g_cloudAltitudes[3 * TYPE g_cloudAltitudes], ax
    shl     bx, 1
    add     ax, bx
    mov     g_cloudAltitudes[HEIGHT_COUNT * TYPE g_cloudAltitudes], ax
    sub     ax, g_cloudAltitudes

    ; Use the high word of the Q31 third. The low product shift is lost
    ; on restoring AX. The rotate wraps the sign bit into the low bit.
    push    eax
    imul    WORD PTR g_heightFraction[2]
    shl     ax, 1
    rol     dx, 1
    pop     eax
    sub     ax, dx
    add     g_cloudAltitudes[TYPE g_cloudAltitudes], dx
    add     g_cloudAltitudes[2 * TYPE g_cloudAltitudes], dx
    add     g_cloudAltitudes[3 * TYPE g_cloudAltitudes], dx
    cwd
    idiv    WORD PTR g_heightDivisor
    add     g_cloudAltitudes[2 * TYPE g_cloudAltitudes], ax
    shl     ax, 1
    add     g_cloudAltitudes[3 * TYPE g_cloudAltitudes], ax

    pop     eax
    call    SampleCloud
    or      ah, ah
    je      noCloud
    cmp     al, g_cloudThreshold.contact
    jb      noCloud

    ; Skip the base entry. Both boundaries count as contact.
    CloudLevel g_cloudThreshold.contact
    inc     ax
    add     ax, ax
    movzx   ebx, ax
    mov     ax, WORD PTR [edi].GLOBAL.visual_time.lla.alt.whole
    cmp     ax, g_cloudAltitudes
    jb      belowCloud
    cmp     ax, g_cloudAltitudes[ebx]
    ja      aboveCloud
    mov     ax, 1
    ret

aboveCloud:
    sub     ax, g_cloudAltitudes[ebx]

returnDistance:
    neg     ax
    mov     bx, ax
    xor     ax, ax
    ret

belowCloud:
    sub     ax, g_cloudAltitudes
    jmp     returnDistance

noCloud:
    xor     ax, ax
    jmp     returnDistance
TestCloudContact ENDP

; G3D calls this empty callback when the scaled position fails.
; With zero range and radius in the normal view, the scaled position
; can still overflow. The caller goes on to read the old points.
; No inputs or results. Preserves all registers.
; FUNCTION: MAIN 0x20939d8e
FinishCloudTransform PROC
    ret
FinishCloudTransform ENDP

; Resolve the first cloud color to a palette index for drawing and contact.
; No inputs. Writes both thresholds and leaves the index in AL.
; Clobbers EAX, ECX and EDX.
; FUNCTION: MAIN 0x20939d8f
SetCloudThreshold PROC
    CALL_MODULE graphics2d, Graphics2DLinkage, getColorEntry, CLOUD_COLOR_BASE, OFFSET g_paletteEntry
    mov     al, BYTE PTR g_paletteEntry[TYPE BYTE]
    mov     g_cloudThreshold.drawing, al
    mov     g_cloudThreshold.contact, al
    ret
SetCloudThreshold ENDP
