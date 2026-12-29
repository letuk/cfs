; Functions that the scenery commands call to change and restore the rendering state.

; Save filtered visibility and cap it at 8191. Clobbers AX, EDI.
; FUNCTION: MAIN 0x20938c59
LimitCloudVisibility PROC
    SaveVisibility
    cmp     [edi].GLOBAL.average_visib_filtered.visib, CLOUD_VISIBILITY_LIMIT
    jbe     done
    mov     [edi].GLOBAL.average_visib_filtered.visib, CLOUD_VISIBILITY_LIMIT

done:
    ret
LimitCloudVisibility ENDP

; Save filtered visibility and set it to 32767. Clobbers AX, EDI.
; FUNCTION: MAIN 0x20938c81
MaximizeCloudVisibility PROC
    SaveVisibility
    mov     [edi].GLOBAL.average_visib_filtered.visib, MAX_VISIBILITY
    ret
MaximizeCloudVisibility ENDP

; Set all render bias bits. Return the previous bias in EAX and save it.
; Clobbers EDI.
; FUNCTION: MAIN 0x20938c9e
SetFullRenderBias PROC
    mov     eax, ALL_DWORD_BITS

exchangeBias::
    mov     edi, ImportTable.global.state
    xchg    [edi].GLOBAL.rbias, eax
    mov     g_savedRenderBias, eax
    ret
SetFullRenderBias ENDP

; Exchange the current bias with zero. Return and save the old bias in EAX.
; Clobbers EDI.
; FUNCTION: MAIN 0x20938cb5
ClearRenderBias PROC
    xor     eax, eax
    jmp     exchangeBias
ClearRenderBias ENDP

; Swap the current and saved bias. Return the old current bias in EAX.
; Clobbers EDI.
; FUNCTION: MAIN 0x20938cb9
RestoreRenderBias PROC
    mov     eax, g_savedRenderBias
    jmp     exchangeBias
RestoreRenderBias ENDP

; Save filtered visibility. Maximize it for any nonzero cloud region,
; including the clear region above both layers. Clobbers AX, EDI.
; FUNCTION: MAIN 0x20938cc0
SetInsideCloudVisibility PROC
    SaveVisibility
    test    [edi].GLOBAL.inside_clouds, ALL_WORD_BITS
    je      done
    mov     [edi].GLOBAL.average_visib_filtered.visib, MAX_VISIBILITY

done:
    ret
SetInsideCloudVisibility ENDP

; Restore the saved filtered visibility. Clobbers AX, EDI.
; FUNCTION: MAIN 0x20938ce8
RestoreCloudVisibility PROC
    mov     edi, ImportTable.global.state
    mov     ax, g_savedVisibility
    mov     [edi].GLOBAL.average_visib_filtered.visib, ax
    ret
RestoreCloudVisibility ENDP
