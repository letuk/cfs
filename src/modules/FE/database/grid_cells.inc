; Find the latitude cell in EAX. Each bit beyond eight halves the band height.
; FUNCTION: FE 0x2073324a
LatitudeToCell PROC USES ebx esi edi, latitude:DWORD, bits:DWORD
    LOCAL height:DWORD

    mov     ebx, latitude
    mov     ecx, DWORD PTR [ebx]
    or      ecx, ecx
    pushf
    jns     absoluteLatitude
    neg     ecx

absoluteLatitude:
    ; The table counts 1/128 meters from the equator.
    shl     ecx, BAND_FRACTION_BITS
    xor     ebx, ebx
    mov     esi, OFFSET g_latitudeBands + TYPE g_latitudeBands

findBand:
    mov     eax, DWORD PTR [esi]
    sub     eax, ecx
    jns     foundBand
    inc     ebx
    add     esi, TYPE g_latitudeBands
    jmp     findBand

foundBand:
    ; Start with the lower border and the height of the enclosing band.
    mov     di, WORD PTR bits
    sub     di, BAND_BITS
    sub     esi, TYPE g_latitudeBands
    mov     eax, DWORD PTR [esi + TYPE g_latitudeBands]
    sub     eax, DWORD PTR [esi]
    mov     height, eax
    mov     eax, DWORD PTR [esi]

bisect:
    ; Keep the lower border in EAX and append one bit to the cell number.
    dec     di
    js      applySign
    add     ebx, ebx
    shr     height, 1
    add     eax, height
    sub     ecx, eax
    js      lowerHalf
    inc     ebx
    add     ecx, eax
    jmp     bisect

lowerHalf:
    add     ecx, eax
    sub     eax, height
    jmp     bisect

applySign:
    ; Complement the cell number south of the equator. The first cell is -1.
    popf
    jns     done
    not     ebx

done:
    mov     eax, ebx
    ret
LatitudeToCell ENDP

; Latitude of the border between cell index - 1 and cell index.
; FUNCTION: FE 0x207332b6
CellToLatitude PROC USES ebx esi edi, index:DWORD, bits:DWORD, latitude:DWORD
    mov     ax, WORD PTR index
    or      ax, ax
    jns     absoluteIndex
    neg     ax

absoluteIndex:
    mov     cx, WORD PTR bits
    sub     cx, BAND_BITS
    xor     ebx, ebx
    mov     bx, ax
    shr     bx, cl
    mov     edx, ebx
    add     ebx, ebx
    add     ebx, ebx
    shl     dx, cl
    sub     ax, dx

    ; Express the position within the band as a fraction scaled by 32768.
    mov     cx, 15 + BAND_BITS
    sub     cx, WORD PTR bits
    shl     ax, cl
    xor     ecx, ecx
    mov     cx, ax

    ; Interpolate between the two borders, then convert to fixed point meters.
    mov     eax, g_latitudeBands[ebx + TYPE g_latitudeBands]

    ; The preceding shift clears carry for the subtraction.
    sbb     eax, g_latitudeBands[ebx]
    xor     edx, edx
    mul     ecx
    add     eax, eax
    adc     edx, edx
    xor     ecx, ecx
    mov     cx, (WordPair PTR g_latitudeBands[ebx]).lowPart
    shl     ecx, 16
    add     eax, ecx
    adc     dx, (WordPair PTR g_latitudeBands[ebx]).highPart
    shld    edx, eax, 16 - BAND_FRACTION_BITS
    shl     eax, 16 - BAND_FRACTION_BITS

    ; Restore the sign of the original index.
    mov     di, WORD PTR index
    or      di, di
    jns     storeLatitude
    neg     eax
    not     edx
    sbb     edx, -1

storeLatitude:
    mov     ebx, latitude
    mov     [ebx].SIF48.i, edx
    shr     eax, 16
    mov     [ebx].SIF48.f, ax
    ret
CellToLatitude ENDP

; Use the leading bits of the unsigned 32-bit longitude to number columns.
; FUNCTION: FE 0x20733348
LongitudeToCell PROC USES ebx esi edi, longitude:DWORD, bits:DWORD
    mov     ebx, longitude
    xor     eax, eax
    mov     ax, [ebx].WordPair.highPart
    mov     cx, LONGITUDE_BITS
    sub     cx, WORD PTR bits
    shr     ax, cl
    ret
LongitudeToCell ENDP

; Return the western border of the column as a fraction of a turn.
; FUNCTION: FE 0x20733369
CellToLongitude PROC USES ebx esi edi, index:DWORD, bits:DWORD, longitude:DWORD
    mov     cx, LONGITUDE_BITS
    sub     cx, WORD PTR bits
    xor     eax, eax
    mov     ax, WORD PTR index
    shl     ax, cl
    shl     eax, 16
    mov     ebx, longitude
    mov     [ebx].ANGL48.hi, eax
    xor     ax, ax
    mov     [ebx].ANGL48.lo, ax
    ret
CellToLongitude ENDP

; Bounds of the square with the given radius in meters around a position.
; FUNCTION: FE 0x20733397
SetSearchBounds PROC USES ebx esi edi, position:DWORD, radius:DWORD, bounds:DWORD
    LOCAL distance:SIF48

    mov     edi, bounds
    mov     esi, position
    mov     eax, [esi].LATLONALT.lat.i
    push    eax
    add     eax, radius
    mov     [edi].BOUNDBOX.N, eax
    pop     eax
    sub     eax, radius
    mov     [edi].BOUNDBOX.S, eax

    ; Convert the radius to a longitude span at the given latitude.
    lea     edx, [esi]
    mov     distance.f, 0
    mov     eax, radius
    mov     distance.i, eax
    push    edi
    push    esi
    CALL_UTILITY metersToLongitude, ADDR distance, edx, OFFSET g_commandLongitude
    pop     esi
    pop     edi
    mov     eax, [esi].LATLONALT.lon.hi
    push    eax
    add     eax, g_commandLongitude.hi
    mov     [edi].BOUNDBOX.E, eax
    pop     eax
    sub     eax, g_commandLongitude.hi
    mov     [edi].BOUNDBOX.W, eax
    ret
SetSearchBounds ENDP
