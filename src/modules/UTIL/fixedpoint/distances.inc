; Rotation of vectors, distance and bearing of positions

; Rotate a vector around z by angles.y, around x by angles.x and around y by angles.z.
; FUNCTION: UTIL 0x20aa5eee
RotateVector PROC USES eax ebx ecx edx esi edi, angles:DWORD, vector:DWORD, rotated:DWORD
    LOCAL sine:WORD, cosine:WORD, firstX:DWORD, firstY:DWORD, secondZ:DWORD

    mov     ebx, angles
    mov     ecx, vector

    ; firstX = x * cos(angles.y) - y * sin(angles.y)
    ; firstY = y * cos(angles.y) + x * sin(angles.y)
    movsx   edx, [ebx].VECTOR16.y
    INVOKE  SinCos, dx, ADDR sine, ADDR cosine
    movsx   eax, sine
    movsx   edx, [ecx].VECTOR16.y
    imul    edx
    mov     esi, eax
    movsx   eax, [ecx].VECTOR16.x
    movsx   edx, cosine
    push    edx
    imul    edx
    sub     eax, esi
    add     eax, eax
    mov     firstX, eax
    movsx   eax, [ecx].VECTOR16.y
    pop     edx
    imul    edx
    mov     esi, eax
    movsx   eax, [ecx].VECTOR16.x
    movsx   edx, sine
    imul    edx
    add     eax, esi
    add     eax, eax
    mov     firstY, eax

    ; secondZ = z * cos(angles.x) + firstY * sin(angles.x)
    ; rotated.y = firstY * cos(angles.x) - z * sin(angles.x)
    movsx   edx, [ebx].VECTOR16.x
    INVOKE  SinCos, dx, ADDR sine, ADDR cosine
    movsx   eax, sine
    imul    firstY
    shld    edx, eax, 10h
    mov     esi, edx
    movsx   eax, [ecx].VECTOR16.z
    movsx   edx, cosine
    imul    edx
    add     eax, esi
    add     eax, eax
    mov     secondZ, eax
    movsx   eax, [ecx].VECTOR16.z
    movsx   edx, sine
    imul    edx
    mov     esi, eax
    movsx   eax, cosine
    imul    firstY
    shld    edx, eax, 10h
    sub     edx, esi
    add     edx, edx
    push    edx

    ; rotated.z = secondZ * cos(angles.z) - firstX * sin(angles.z)
    ; rotated.x = firstX * cos(angles.z) + secondZ * sin(angles.z)
    movsx   edx, [ebx].VECTOR16.z
    INVOKE  SinCos, dx, ADDR sine, ADDR cosine
    movsx   eax, sine
    imul    firstX
    mov     ebx, edx
    mov     esi, eax
    movsx   eax, cosine
    imul    secondZ
    sub     eax, esi
    sbb     edx, ebx
    TAKE_PRODUCT
    push    edx
    movsx   eax, sine
    imul    secondZ
    mov     ebx, edx
    mov     esi, eax
    movsx   eax, cosine
    imul    firstX
    add     eax, esi
    add     edx, ebx ; Retail ignores the carry here.
    TAKE_PRODUCT

    mov     ebx, rotated
    mov     [ebx].VECTOR32.x, edx
    pop     edx
    mov     [ebx].VECTOR32.z, edx
    pop     edx
    mov     [ebx].VECTOR32.y, edx
    ret
RotateVector ENDP

; Expand the packed position of a scenery record. The latitude has 24 bits in units of two
; meters, the longitude 24 bits for a full turn, the altitude 16 bits in meters.
; FUNCTION: UTIL 0x20aa6005
ConvertPosition24 PROC USES eax ecx esi, source:DWORD, target:DWORD
    mov     ecx, source
    mov     esi, target
    xor     eax, eax
    mov     [esi].POSITION.latitude.fraction, ax
    mov     [esi].POSITION.longitude.fraction, ax
    mov     [esi].POSITION.altitude.fraction, ax
    mov     eax, DWORD PTR [ecx+PACKED_LATITUDE]
    shl     eax, 8
    sar     eax, 7
    mov     [esi].POSITION.latitude.whole, eax
    mov     eax, DWORD PTR [ecx+PACKED_LONGITUDE]
    shl     eax, 8
    mov     [esi].POSITION.longitude.whole, eax
    movsx   eax, WORD PTR [ecx+PACKED_ALTITUDE]
    mov     [esi].POSITION.altitude.whole, eax
    ret
ConvertPosition24 ENDP

; EDX:AX = difference of one coordinate
SUBTRACT_COORDINATE MACRO coordinate
    mov     ax, [ecx].POSITION.coordinate.fraction
    mov     edx, [ecx].POSITION.coordinate.whole
    sub     ax, [esi].POSITION.coordinate.fraction
    sbb     edx, [esi].POSITION.coordinate.whole
ENDM

; Distance and bearing of the position to from the position from. With COMPARE_PRECISE
; differences below 32768 meters are shifted by 16 bits. Every shifted coordinate decrements
; the value stored in scale from 3, so 0 means that all of them and the distance have 16
; fraction bits. Retail does not equalize the scales in between.
; FUNCTION: UTIL 0x20aa6041
ComparePositions PROC USES eax ebx ecx edx esi, from:DWORD, to:DWORD, options:BYTE, \
        distance:DWORD, bearing:DWORD, scale:DWORD
    LOCAL east:DWORD, up:DWORD, north:DWORD, wholeEast:DWORD, wholeNorth:DWORD
    LOCAL longitudes:FIXED48, meters:FIXED48, square:FIXED64, unscaled:BYTE, selection:BYTE

    mov     esi, from
    mov     ecx, to
    mov     bh, options
    mov     selection, bh
    mov     unscaled, 3

    SUBTRACT_COORDINATE latitude
    mov     wholeNorth, edx
    test    selection, COMPARE_PRECISE
    je      storeNorth
    shld    ebx, edx, 10h
    or      bx, bx
    je      smallNorth
    cmp     bx, -1
    jne     storeNorth

smallNorth:
    ; The upper word must also agree with the new sign bit.
    shld    ebx, edx, 10h
    xor     bx, dx
    js      storeNorth
    shl     edx, 10h
    mov     dx, ax
    dec     unscaled

storeNorth:
    mov     north, edx
    test    selection, COMPARE_LEVEL
    jne     compareEast
    SUBTRACT_COORDINATE altitude
    test    selection, COMPARE_PRECISE
    je      storeUp
    shld    ebx, edx, 10h
    or      bx, bx
    je      smallUp
    cmp     bx, -1
    jne     storeUp

smallUp:
    shld    ebx, edx, 10h
    xor     bx, dx
    js      storeUp
    dec     unscaled
    shl     edx, 10h
    mov     dx, ax

storeUp:
    mov     up, edx

compareEast:
    SUBTRACT_COORDINATE longitude
    mov     longitudes.whole, edx
    mov     longitudes.fraction, ax
    lea     ebx, [esi].POSITION.latitude
    INVOKE  LongitudeToMeters, ADDR longitudes, ebx, ADDR meters
    mov     edx, meters.whole
    mov     ax, meters.fraction
    mov     wholeEast, edx
    test    selection, COMPARE_PRECISE
    je      storeEast
    shld    esi, edx, 10h
    or      si, si
    je      smallEast
    cmp     si, -1
    jne     storeEast

smallEast:
    shld    ebx, edx, 10h
    xor     bx, dx
    js      storeEast
    shl     edx, 10h
    mov     dx, ax
    dec     unscaled

storeEast:
    mov     east, edx
    xor     eax, eax
    test    selection, COMPARE_DISTANCE
    je      distanceKnown
    mov     eax, east
    imul    eax
    mov     square.highPart, edx
    mov     square.lowPart, eax
    test    selection, COMPARE_LEVEL
    jne     addNorth
    mov     eax, up
    imul    eax
    add     square.lowPart, eax
    adc     square.highPart, edx

addNorth:
    mov     eax, north
    imul    eax
    add     square.lowPart, eax
    adc     square.highPart, edx
    INVOKE  SquareRoot64, ADDR square

distanceKnown:
    push    eax
    xor     eax, eax
    test    selection, COMPARE_BEARING
    je      bearingKnown
    mov     ebx, north
    mov     edx, east
    mov     ecx, ebx
    or      ecx, edx
    je      getAngle

    ; Double small differences for more precision. Retail leaves the loop if a value is at
    ; most 4000h instead of at least, which excludes the small ones.
double:
    shld    esi, ebx, 10h
    cmp     si, 0c000h
    jle     getAngle
    cmp     si, 4000h
    jle     getAngle
    shld    esi, edx, 10h
    cmp     si, 0c000h
    jle     getAngle
    cmp     si, 4000h
    jle     getAngle
    add     ebx, ebx
    add     edx, edx
    jmp     double

getAngle:
    INVOKE  VectorAngle, edx, ebx

bearingKnown:
    pop     edx
    mov     esi, distance
    mov     DWORD PTR [esi], edx
    mov     esi, bearing
    mov     WORD PTR [esi], ax
    mov     esi, scale
    mov     bl, unscaled
    mov     BYTE PTR [esi], bl
    ret
ComparePositions ENDP

; The same for points in meters with 8 fraction bits. The distance is in whole meters.
; FUNCTION: UTIL 0x20aa61c9
ComparePoints PROC USES eax ebx ecx edx esi, from:DWORD, to:DWORD, options:BYTE, \
        distance:DWORD, bearing:DWORD
    LOCAL east:DWORD, up:DWORD, north:DWORD, square:FIXED64, selection:BYTE

    mov     esi, from
    mov     ecx, to
    mov     bh, options
    mov     selection, bh
    mov     ebx, [ecx].POINT32.east
    sub     ebx, [esi].POINT32.east
    mov     east, ebx
    test    selection, COMPARE_LEVEL
    jne     compareNorth
    mov     edx, [ecx].POINT32.altitude
    sub     edx, [esi].POINT32.altitude
    mov     up, edx

compareNorth:
    mov     edx, [ecx].POINT32.north
    sub     edx, [esi].POINT32.north
    mov     north, edx
    test    selection, COMPARE_BEARING
    jne     getBearing
    xor     eax, eax
    jmp     bearingKnown

getBearing:
    mov     esi, ebx
    or      esi, edx
    je      getAngle
    shld    ecx, ebx, 10h
    cmp     cx, 0c000h
    jle     getAngle
    cmp     cx, 4000h
    jge     getAngle
    shld    esi, edx, 10h
    cmp     si, 0c000h
    jle     getAngle
    cmp     si, 4000h
    jge     getAngle
    add     ebx, ebx
    add     edx, edx

getAngle:
    INVOKE  VectorAngle, ebx, edx

bearingKnown:
    mov     cx, ax
    xor     eax, eax
    test    selection, COMPARE_DISTANCE
    je      distanceKnown
    mov     eax, east
    imul    eax
    mov     square.highPart, edx
    mov     square.lowPart, eax
    test    selection, COMPARE_LEVEL
    jne     addNorth
    mov     eax, up
    imul    eax
    add     square.lowPart, eax
    adc     square.highPart, edx

addNorth:
    mov     eax, north
    imul    eax
    add     square.lowPart, eax
    adc     square.highPart, edx
    INVOKE  SquareRoot64, ADDR square
    add     eax, 80h
    shr     eax, 8

distanceKnown:
    mov     esi, distance
    mov     DWORD PTR [esi], eax
    mov     esi, bearing
    mov     WORD PTR [esi], cx
    ret
ComparePoints ENDP
