; Movement of the layers with the wind.

; EDI points to GLOBAL. Set the lower texture origin in Q16 units. Clobbers EAX.
; FUNCTION: MAIN 0x20938a38
SelectLowerCloudTexture PROC
    mov     eax, g_layerOffsets.x
    mov     [edi].GLOBAL.texture_ix, eax
    mov     eax, g_layerOffsets.z
    mov     [edi].GLOBAL.texture_iz, eax
    ret
SelectLowerCloudTexture ENDP

; Set the cloud rendering scale and enable fog. Clobbers EAX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x20938a4f
SetCloudScale PROC
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.scale_factor, CLOUD_RENDER_SCALE
    CALL_MODULE graphics2d, Graphics2DLinkage, setFog, 1
    ret
SetCloudScale ENDP

; Set the upper texture origin in Q16 units. Clobbers EAX, EDI.
; FUNCTION: MAIN 0x20938a87
SelectUpperCloudTexture PROC
    mov     edi, ImportTable.global.state
    mov     eax, g_layerOffsets[SIZEOF CloudTextureOffset].x
    mov     [edi].GLOBAL.texture_ix, eax
    mov     eax, g_layerOffsets[SIZEOF CloudTextureOffset].z
    mov     [edi].GLOBAL.texture_iz, eax
    ret
SelectUpperCloudTexture ENDP

; AX supplies altitude in meters, CX the Q16 layer scale. Add one frame
; of wind to the texture origin. Clobbers EAX, EBX, EDX, EDI, BP.
; FUNCTION: MAIN 0x20938aa4
MoveCloudTexture PROC
    push    ecx
    call    GetCloudWind
    pop     ecx

    ; Convert the two signed displacements to texture units.
    movzx   edx, cx
    imul    edx
    shrd    eax, edx, FRACTION_BITS
    add     g_textureOffset.z, eax
    mov     eax, ebx
    movzx   edx, cx
    imul    edx
    shrd    eax, edx, FRACTION_BITS
    add     g_textureOffset.x, eax
    ret
MoveCloudTexture ENDP

; AX supplies altitude in meters. Return the east and north drift for one
; frame in EBX and EAX respectively, in Q16 meters. Clobbers ECX, EDX, EDI, BP.
; FUNCTION: MAIN 0x20938acc
GetCloudWind PROC
    mov     edi, ImportTable.global.state

    ; The first band containing the altitude wins, including both endpoints.
    SelectWind up, checkMiddleWind

checkMiddleWind:
    SelectWind mid, checkLowWind

checkLowWind:
    SelectWind low, calm

calm:
    xor     bp, bp
    xor     bx, bx

applyWind:
    ; Scale the wind speed by the simulation rate with eight fraction bits.
    mov     ax, bp
    mul     [edi].GLOBAL.sim_speed
    mov     al, ah
    mov     ah, dl
    mov     bp, ax
    push    ebp

    ; Reuse the seasonal sine and cosine as scratch. Daylight refreshes
    ; both after cloud motion.
    AngleSinCos g_seasonSine, g_seasonCosine
    mov     ax, g_seasonSine
    mov     cx, g_seasonCosine
    pop     ebp

    ; The wind direction gives the source. Reverse it for the drift.
    neg     ax
    neg     cx
    MultiplyFraction bp
    mov     ax, dx
    imul    [edi].GLOBAL.frame_fract
    shl     edx, FRACTION_BITS
    mov     dx, ax
    mov     ebx, edx
    mov     ax, cx
    MultiplyFraction bp
    mov     ax, dx
    imul    [edi].GLOBAL.frame_fract
    shl     eax, FRACTION_BITS
    shrd    eax, edx, FRACTION_BITS
    ret
GetCloudWind ENDP

; Advance both active texture origins by the local wind.
; Clobbers EAX, EBX, ECX, EDX, EDI, BP.
; FUNCTION: MAIN 0x20938bce
AdvanceCloudTextures PROC
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      advanceUpper
    AdvanceTexture g_layerOffsets, visual_cloud_1, LOWER_CLOUD_SCALE

advanceUpper:
    cmp     [edi].GLOBAL.visual_cloud_2.active, 0
    je      done
    AdvanceTexture g_layerOffsets[SIZEOF CloudTextureOffset], visual_cloud_2, UPPER_CLOUD_SCALE

done:
    ret
AdvanceCloudTextures ENDP
