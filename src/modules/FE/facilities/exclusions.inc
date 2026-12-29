; AX holds the exclusion mask, EDI points to a MapPoint. Carry is set on exclusion.
; FUNCTION: FE 0x207354a7
IsPointExcluded PROC
    push    esi
    mov     ecx, [edi].MapPoint.latitude
    mov     edx, [edi].MapPoint.longitude
    jmp     excludedByEarlierArea
IsPointExcluded ENDP

; AX holds the mask, EDI points to a StationPosition. Carry is set on exclusion.
; Shared entry from IsPointExcluded takes latitude in ECX and longitude in EDX.
; FUNCTION: FE 0x207354af
IsStationExcluded PROC USES esi
    mov     ecx, [edi].StationPosition.latitude
    mov     edx, [edi].StationPosition.longitude

excludedByEarlierArea::
    mov     g_exclusionPoint.latitude, ecx
    mov     g_exclusionPoint.longitude, edx
    mov     g_exclusionFlag, ax

    ; Start at the base of the file array, skipping the entire current area.
    mov     ecx, g_currentArea
    mov     ebx, [ecx].SceneryArea.files

previousFile:
    sub     ebx, SIZEOF SceneryFile
    cmp     ebx, [ecx].SceneryArea.files
    jae     testFlags

previousArea:
    sub     ecx, SIZEOF SceneryArea
    cmp     ecx, g_areas
    jb      notExcluded

    ; Start at the last file of the preceding nonempty area.
    mov     eax, SIZEOF SceneryFile
    cmp     [ecx].SceneryArea.fileCount, 0
    je      previousArea
    mul     [ecx].SceneryArea.fileCount
    lea     ebx, [eax-SIZEOF SceneryFile]
    add     ebx, [ecx].SceneryArea.files

testFlags:
    mov     ax, [ebx].SceneryFile.exclusionFlags
    or      ax, ax
    je      previousFile
    and     ax, g_exclusionFlag
    je      previousFile

    ; Copy the packed bounds for PointInBounds.
    mov     eax, [ebx].SceneryFile.exclusionBounds.N
    mov     g_exclusionBounds.N, eax
    mov     eax, [ebx].SceneryFile.exclusionBounds.S
    mov     g_exclusionBounds.S, eax
    mov     eax, [ebx].SceneryFile.exclusionBounds.E
    mov     g_exclusionBounds.E, eax
    mov     eax, [ebx].SceneryFile.exclusionBounds.W
    mov     g_exclusionBounds.W, eax

    mov     esi, OFFSET g_exclusionBounds
    mov     edi, OFFSET g_exclusionPoint
    push    ebx
    push    ecx
    call    PointInBounds
    pop     ecx
    pop     ebx
    jb      previousFile
    stc
    jmp     done

notExcluded:
    clc

done:
    ret
IsStationExcluded ENDP

; BL holds the object type. Carry is set on exclusion.
; The position in g_record must match exactly. AL holds the size byte on a hit.
; FUNCTION: FE 0x2073555b
IsObjectExcluded PROC
    mov     esi, g_exclusions
    xor     ecx, ecx
    mov     cx, g_exclusionCount
    or      ecx, ecx
    je      notExcluded

testPosition:
    push    ecx
    mov     eax, (MapPoint PTR g_record.payload).latitude
    sub     eax, [esi].ObjectExclusion.position.latitude
    or      eax, eax
    jne     nextEntry

    mov     eax, (MapPoint PTR g_record.payload).longitude
    sub     eax, [esi].ObjectExclusion.position.longitude
    or      eax, eax
    jne     nextEntry

    ; Each group has its own enable bit and ID byte.
    cmp     bl, OBJECT_GROUP3
    jl      testGroup1
    cmp     bl, OBJECT_GROUP3 + OBJECT_GROUP_SIZE - 1
    jg      testGroup1
    mov     al, [esi].ObjectExclusion.flags
    test    al, EXCLUDE_GROUP3
    jne     matchGroup3

testGroup1:
    cmp     bl, OBJECT_GROUP1
    jl      testGroup2
    cmp     bl, OBJECT_GROUP1 + OBJECT_GROUP_SIZE - 1
    jg      testGroup2
    mov     al, [esi].ObjectExclusion.flags
    test    al, EXCLUDE_GROUP1
    jne     matchGroup1

testGroup2:
    cmp     bl, OBJECT_GROUP2
    jl      nextEntry
    cmp     bl, OBJECT_GROUP2 + OBJECT_GROUP_SIZE - 1
    jg      nextEntry
    mov     al, [esi].ObjectExclusion.flags
    test    al, EXCLUDE_GROUP2
    jne     matchGroup2
    jmp     nextEntry

matchGroup1:
    ; All three size checks normalize BL even if the comparison fails.
    call    GetObjectSize
    cmp     al, [esi].ObjectExclusion.ids
    jne     nextEntry
    jmp     excluded

matchGroup2:
    call    GetObjectSize
    cmp     al, [esi].ObjectExclusion.ids+1
    jne     nextEntry
    jmp     excluded

matchGroup3:
    call    GetObjectSize
    cmp     al, [esi].ObjectExclusion.ids+2
    jne     nextEntry

excluded:
    pop     ecx
    stc
    jmp     done

nextEntry:
    add     esi, SIZEOF ObjectExclusion
    pop     ecx
    dec     ecx
    jne     testPosition

notExcluded:
    clc

done:
    ret
IsObjectExcluded ENDP

; Restart the database search under the lock. No register result or carry status.
; FUNCTION: FE 0x207355eb
UpdateDatabase PROC USES ebx esi edi
    LOCK_DATABASE
    call    BeginSearch
    UNLOCK_DATABASE
    ret
UpdateDatabase ENDP
