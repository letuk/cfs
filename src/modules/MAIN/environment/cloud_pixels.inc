; Generation of the cloud textures from the density.

; Convert clouds.r8 into cloud1.r8 or cloud2.r8 in the locked texture.
; AX selects the layer and BX supplies unsigned Q16 density. CF clear
; means success. EDI returns GLOBAL, except on a failed output operation.
; Clobbers EAX, EBX, ECX, EDX, ESI and BP.
; FUNCTION: MAIN 0x209374b8
GenerateCloudTexture PROC
    mov     g_textureLayer, al
    mov     g_cloudDensity, bx
    mov     g_textureShift, WISP_SHIFT
    mov     g_textureBase, WISP_BASE
    mov     g_denseCloud, 0
    cmp     bx, OVERCAST_DENSITY
    jb      chooseTexture
    mov     g_textureBase, DENSE_BASE
    mov     g_textureShift, DENSE_SHIFT
    mov     g_denseCloud, 1

chooseTexture:
    mov     g_scenery, OFFSET g_lowerTextureScenery
    cmp     ax, UPPER_LAYER
    jne     loadTexture
    mov     g_scenery, OFFSET g_upperTextureScenery

loadTexture:
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, g_scenery
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.texture_avail, ALL_WORD_BITS
    je      failed
    CloudPath g_cloudSource

    ; The source open and read results are ignored.
    CALL_API file_open, OFFSET g_cloudFile, OFFSET g_cloudPath, TYPE_R8, OPEN_READ
    mov     edi, ImportTable.global.state
    CALL_MODULE graphics2d, Graphics2DLinkage, lockTexture, [edi].GLOBAL.txtr_seg, 0, 0
    mov     edi, eax
    CALL_API file_read, g_cloudFile, edi, CLOUD_PIXELS, OFFSET g_cloudBytes
    CALL_API file_close, g_cloudFile
    xor     esi, esi

    ; The 16-bit pixel counter wraps through all 65536 entries.
    xor     bp, bp

    ; Use the high byte of density. The gain 237/256 sets coverage.
    ; Force the midpoint when the high byte is greater than 224.
    mov     bl, BYTE PTR g_cloudDensity[1]
    mov     bh, OVERCAST_DENSITY SHR 8
    cmp     bl, bh
    ja      overcast
    mov     al, COVERAGE_FACTOR
    mul     bl
    mov     bl, ah
    cmp     bl, HALF_COVERAGE
    jae     denseDensity

    ; Sparse coverage removes the low intensities. BL is the width
    ; of the ramp and BH its starting intensity.
    add     bl, bl
    mov     bh, bl
    not     bh

sparsePixel:
    xor     al, al
    mov     ah, [esi+edi]
    sub     ah, bh
    jb      storeSparse

    ; An input of 255 overflows the byte quotient. COMBATFS.EXE
    ; continues with 255. The supplied clouds.r8 peaks at 252.
    ; A zero width also faults if the input reaches the threshold.
    div     bl

storeSparse:
    StorePixel
    jne     sparsePixel
    jmp     saveTexture

denseDensity:
    ; Dense coverage compresses the ramp and saturates its upper end.
    sub     bl, HALF_COVERAGE
    add     bl, bl
    mov     bh, bl
    not     bh

densePixel:
    xor     al, al
    mov     ah, [esi+edi]
    cmp     ah, bh
    jae     saturate
    div     bh
    jmp     storeDense

saturate:
    mov     al, MAX_INTENSITY

storeDense:
    StorePixel
    jne     densePixel
    jmp     saveTexture

overcast:
    mov     bl, HALF_COVERAGE
    jmp     denseDensity

saveTexture:
    ; Use the layer digit in the output stem and clear the read-only bit.
    mov     al, g_textureLayer
    add     al, '0'
    mov     g_cloudTarget.digit, al
    CloudPath g_cloudTarget
    CALL_API file_attributes_get, OFFSET g_cloudAttributes, OFFSET g_cloudPath, TYPE_R8
    and     g_cloudAttributes, NOT READ_ONLY_FILE
    CALL_API file_attributes_set, g_cloudAttributes, OFFSET g_cloudPath, TYPE_R8

    ; Open or write failure leaves the texture locked and EDI pointing
    ; to pixels. The caller treats them as GLOBAL. A failed write also
    ; leaves the file open.
    CALL_API file_open, OFFSET g_cloudFile, OFFSET g_cloudPath, TYPE_R8, OPEN_READ_WRITE
    cmp     eax, 0
    jne     failed
    CALL_API file_write, g_cloudFile, edi, CLOUD_PIXELS, OFFSET g_cloudBytes
    cmp     eax, 0
    jne     failed
    CALL_API file_close, g_cloudFile
    mov     edi, ImportTable.global.state
    CALL_MODULE graphics2d, Graphics2DLinkage, unlockTexture, [edi].GLOBAL.txtr_seg, UPDATE_TEXTURE
    clc
    ret

failed:
    stc
    ret
GenerateCloudTexture ENDP
