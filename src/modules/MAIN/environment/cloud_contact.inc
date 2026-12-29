; Report of the contact with a cloud to the shared state.

; Record contact immediately in cockpit, virtual cockpit and spot views.
; Other views use the delayed altitude test. Clobbers EAX, EBX, EDI.
; FUNCTION: MAIN 0x20938e91
UpdateCloudContact PROC
    mov     edi, ImportTable.global.state
    mov     ebx, [edi].GLOBAL.pcurrent_viewblock
    cmp     [ebx].VIEWBLOCK.view_mode, VIEW_MODE_COCKPIT
    je      recordContact
    cmp     [ebx].VIEWBLOCK.view_mode, VIEW_MODE_VIRTUAL_COCKPIT
    je      recordContact
    cmp     [ebx].VIEWBLOCK.view_mode, VIEW_MODE_SPOT
    jne     delayed

recordContact:
    mov     eax, [edi].GLOBAL.elapsed_seconds.i
    mov     g_contactTime, eax
    mov     ax, g_cumulusFlags
    or      ax, g_skyCloudFlags
    mov     [edi].GLOBAL.inside_a_cloud, ax
    jmp     done

delayed:
    call    CheckDelayedCloudContact

done:
    ret
UpdateCloudContact ENDP

; EDI points to GLOBAL. After ten simulation seconds, test the aircraft
; altitude in meters against the cloud limits. Clobbers EAX, BX.
; FUNCTION: MAIN 0x20938ed6
CheckDelayedCloudContact PROC
    mov     eax, [edi].GLOBAL.elapsed_seconds.i
    sub     eax, g_contactTime
    cmp     eax, CONTACT_DELAY
    jl      done

    ; The lower layer must be active even to reach the upper test.
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      outside
    mov     ax, [edi].GLOBAL.visual_cloud_1.density
    cmp     ax, CONTACT_DENSITY
    jb      checkUpper
    mov     bx, WORD PTR [edi].GLOBAL.plane0time.lla.alt.whole
    mov     g_contactAltitude, bx
    mov     bx, WORD PTR g_lowerCloud.alt.whole
    cmp     g_contactAltitude, bx
    jl      outside
    add     bx, [edi].GLOBAL.visual_cloud_1.height
    cmp     g_contactAltitude, bx
    jle     inside

checkUpper:
    ; The upper test reads the lower density again. A sparse lower
    ; layer therefore rejects both layers before the altitude test.
    cmp     [edi].GLOBAL.visual_cloud_2.active, 0
    je      outside
    mov     ax, [edi].GLOBAL.visual_cloud_1.density
    cmp     ax, CONTACT_DENSITY
    jb      outside
    mov     bx, WORD PTR g_upperCloud.alt.whole
    cmp     g_contactAltitude, bx
    jl      outside
    add     bx, [edi].GLOBAL.visual_cloud_2.height
    cmp     g_contactAltitude, bx
    jg      outside

inside:
    mov     ax, LAYER_CONTACT
    jmp     storeContact

outside:
    xor     ax, ax

storeContact:
    mov     [edi].GLOBAL.inside_a_cloud, ax

done:
    ret
CheckDelayedCloudContact ENDP
