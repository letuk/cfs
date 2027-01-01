INCLUDE module\common.inc

HandleNotification PROTO :DWORD, :DWORD

.data

PUBLIC g_linkPadding, g_padding, g_offsetEast, g_offsetNorth, g_weight, g_otherWeight
PUBLIC g_factor, g_relativeLongitude, g_relativeLatitude, g_altitudeSpan
PUBLIC g_temperatureBase, g_pressure, g_altitude, g_pressureBase, g_pressureLast
PUBLIC g_pressureTarget, g_pressureCurrent, g_pressurePhase, g_pressureAreas
PUBLIC g_shiftCount, g_minuteScale, g_hourScale, g_position, g_pressureFactor
PUBLIC g_temperatureLow, g_temperatureHigh, g_surfaceToggle, g_cloudPosition
PUBLIC g_cloudLatitude, g_temperatureCurve, g_pressureTable, g_pressureCurve
PUBLIC g_loopCounter

; Padding between the linkage object's data and the first data item of this
; object. Retail has four zero bytes at 0x20ac509c. The linker aligns this
; object's data to four bytes, so the item is part of the object.
; GLOBAL: WEATHERM 0x20ac509c
g_linkPadding DD 0

; The linker aligns the next object's data to 8 bytes. These two dwords are
; never read.
; GLOBAL: WEATHERM 0x20ac50a0
g_padding DD 0, 0

; Offset of the current position from the centre of the selected local area.
; East and north are whole meters; the two words at +4 of each FIXED48 carry
; the fractions.
; GLOBAL: WEATHERM 0x20ac50a8
g_offsetEast DD 0
; GLOBAL: WEATHERM 0x20ac50ac
g_offsetNorth DD 0

; Weights of the two arrays of InterpolateWords. g_otherWeight is 4000h minus
; g_weight.
; GLOBAL: WEATHERM 0x20ac50b0
g_weight DW 0
; GLOBAL: WEATHERM 0x20ac50b2
g_otherWeight DW 0

; Interpolation parameter of the temperature layers.
; GLOBAL: WEATHERM 0x20ac50b4
g_factor DD 0

; Coordinates of the current position relative to the local area centre.
; GLOBAL: WEATHERM 0x20ac50b8
g_relativeLongitude DD 0
; GLOBAL: WEATHERM 0x20ac50bc
g_relativeLatitude DD 0

; State used by the temperature and pressure calculation in ComputePressure.
; g_altitudeSpan is the current altitude minus the surface altitude.
; g_temperatureBase is the temperature of the current layer. g_pressure is the
; barometric pressure used to scale the standard atmosphere.
; GLOBAL: WEATHERM 0x20ac50c0
g_altitudeSpan DW 0
; GLOBAL: WEATHERM 0x20ac50c2
g_temperatureBase DW 0
; GLOBAL: WEATHERM 0x20ac50c4
g_pressure DW 0
; GLOBAL: WEATHERM 0x20ac50c6
g_altitude DW 0

; The three pressure areas: global, local 1 and local 2. Each keeps the base,
; last, target, current and fractional step of its barometric drift.
; GLOBAL: WEATHERM 0x20ac50c8
g_pressureBase DW 0, 0, 0
; GLOBAL: WEATHERM 0x20ac50ce
g_pressureLast DW 0, 0, 0
; GLOBAL: WEATHERM 0x20ac50d4
g_pressureTarget DW 0, 0, 0
; GLOBAL: WEATHERM 0x20ac50da
g_pressureCurrent DW 0, 0, 0
; GLOBAL: WEATHERM 0x20ac50e0
g_pressurePhase DW 0, 0, 0
; GLOBAL: WEATHERM 0x20ac50e6
g_pressureAreas DD 0, 0, 0

; Shift counter of DivideFixed.
; GLOBAL: WEATHERM 0x20ac50f2
g_shiftCount DB 0
; Time of day is scaled by 45 per minute and 2730 per hour to get the
; temperature variation of the day.
; GLOBAL: WEATHERM 0x20ac50f3
g_minuteScale DB 45
; GLOBAL: WEATHERM 0x20ac50f4
g_hourScale DW 0aaah

; Position that the weather is calculated for. It is either plane0time.llapbh
; of GLOBAL or the position passed to UpdateWeatherAt.
; GLOBAL: WEATHERM 0x20ac50f6
g_position DD 0

; Pressure scaling factor and the two words that hold the 32-bit result of
; TemperatureCurve.
; GLOBAL: WEATHERM 0x20ac50fa
g_pressureFactor DD 0
; GLOBAL: WEATHERM 0x20ac50fe
g_temperatureLow DW 0
; GLOBAL: WEATHERM 0x20ac5100
g_temperatureHigh DW 0

; Incremented whenever the surface wind layer is selected. Bit 0 of the
; counter selects the magnetic variation direction in UpdateWindAtAltitude.
; GLOBAL: WEATHERM 0x20ac5102
g_surfaceToggle DB 0

; Scratch values for the cloud update: the position returned by G3D getPosition
; and the latitude converted from it.
; GLOBAL: WEATHERM 0x20ac5103
g_cloudPosition DQ 0.0
; GLOBAL: WEATHERM 0x20ac510b
g_cloudLatitude FIXED48 <>

; Curve of the standard atmosphere used by TemperatureCurve, indexed by an
; angle of 65536 steps. The entries are signed 16-bit values.
; GLOBAL: WEATHERM 0x20ac5113
g_temperatureCurve DW 8001h, 0e9d2h, 0ef5dh, 0f29ch, 0f4e9h, 0f6b2h, 0f827h, 0f963h
    DW 0fa74h, 0fb66h, 0fc3dh, 0fd01h, 0fdb3h, 0fe57h, 0feefh, 0ff7ch
    DW 0, 7ch, 0f1h, 160h, 1c9h, 22dh, 28ch, 2e7h, 33eh
    DW 392h, 3e2h, 430h, 47ah, 4c2h, 507h, 54bh, 58ch

; Table of the pressure at altitude, indexed by (2 - layer) * 4. Each entry
; holds a 16.16 value in its high and low word.
; GLOBAL: WEATHERM 0x20ac5155
g_pressureTable DD 15e60014h, 63990007h, 0b7e10002h, 00000001h, 5e2d0000h
    DD 22a50000h, 0cbf0000h, 04b00000h, 01ba0000h, 00a20000h
    DD 003c0000h, 00160000h, 00080000h, 00030000h, 00010000h

; Curve of the pressure factor used by PressureCurve, indexed like
; g_temperatureCurve.
; GLOBAL: WEATHERM 0x20ac5191
g_pressureCurve DW 5e2dh, 612bh, 6440h, 676fh, 6ab7h, 6e1bh, 7199h, 7535h
    DW 78edh, 7cc4h, 80bah, 84d0h, 8907h, 8d60h, 91ddh, 967fh
    DW 9b46h, 0a033h, 0a549h, 0aa88h, 0aff2h, 0b588h, 0bb4bh, 0c13dh
    DW 0c75fh, 0cdb4h, 0d43bh, 0daf8h, 0e1ebh, 0e917h, 0f07dh, 0f820h
    DW 0ffffh

; Loop counter of MergeTemperature. It occupies the word before the padding
; that aligns the next object's data.
; GLOBAL: WEATHERM 0x20ac51d3
g_loopCounter DW 0

.code

; FUNCTION: WEATHERM 0x20ac1020
ModuleInit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET WeatherTick
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_NOTIFICATION, OFFSET HandleNotification
    mov     edi, ImportTable.global.state
    lea     eax, [edi].GLOBAL.global_temp_pres.tmp_up_alt
    mov     DWORD PTR g_pressureAreas, eax
    lea     eax, [edi].GLOBAL.local1_temp_pres.tmp_up_alt
    mov     DWORD PTR g_pressureAreas[4], eax
    lea     eax, [edi].GLOBAL.local2_temp_pres.tmp_up_alt
    mov     DWORD PTR g_pressureAreas[8], eax
    mov     [edi].GLOBAL.local1_area_def.local_active, 0
    mov     [edi].GLOBAL.local2_area_def.local_active, 0
    ret
ModuleInit ENDP

; FUNCTION: WEATHERM 0x20ac10b2
ModuleDeinit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_1_HZ, OFFSET WeatherTick
    ret
ModuleDeinit ENDP

; FUNCTION: WEATHERM 0x20ac10e2
UpdateWeatherAt PROC USES ebx esi edi, argument1:DWORD
    mov     eax, argument1
    mov     DWORD PTR g_position, eax
    call    UpdateWeatherCore
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.plane0time.llapbh
    mov     DWORD PTR g_position, ebx
    ret
UpdateWeatherAt ENDP

; FUNCTION: WEATHERM 0x20ac110e
UpdateWeather PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.plane0time.llapbh
    mov     DWORD PTR g_position, ebx
    call    UpdateWeatherCore
    CALL_MODULE main, MainLinkage, updateCloudTextures
    ret
UpdateWeather ENDP

; FUNCTION: WEATHERM 0x20ac114e
UpdateWeatherCore PROC USES edi esi ebx
    mov     edi, ImportTable.global.state
    mov     ax, [edi].GLOBAL.local1_area_def.local_active
    or      ax, [edi].GLOBAL.local2_area_def.local_active
    jne     at_20ac1180
    mov     [edi].GLOBAL.local1_area_def.local_global_mix, 4000h
    mov     [edi].GLOBAL.local2_area_def.local_global_mix, 4000h
    call    CopyGlobalWeather
    jmp     at_20ac11ff

at_20ac1180:
    cmp     [edi].GLOBAL.local1_visib.visib, 0
    jne     at_20ac1193
    mov     [edi].GLOBAL.local1_visib.visib, 7fffh

at_20ac1193:
    cmp     [edi].GLOBAL.local2_visib.visib, 0
    jne     at_20ac11a6
    mov     [edi].GLOBAL.local2_visib.visib, 7fffh

at_20ac11a6:
    lea     esi, [edi].GLOBAL.local1_area_def.local_active
    call    PrepareLocalArea
    lea     esi, [edi].GLOBAL.local2_area_def.local_active
    call    PrepareLocalArea
    lea     esi, [edi].GLOBAL.local1_area_def.local_active
    call    MeasureAreaDistance
    call    ComputeAreaWeight
    lea     esi, [edi].GLOBAL.local2_area_def.local_active
    call    MeasureAreaDistance
    call    ComputeAreaWeight
    lea     esi, [edi].GLOBAL.local1_area_def.local_active
    mov     ax, [esi+50h]
    lea     edi, [edi].GLOBAL.local2_area_def.local_active
    mov     bx, [edi+50h]
    cmp     ax, bx
    jle     at_20ac11fa
    mov     esi, edi
    mov     ax, bx

at_20ac11fa:
    call    BlendWeather

at_20ac11ff:
    call    UpdateWind
    call    UpdateClouds
    call    UpdateTemperature
    ret
UpdateWeatherCore ENDP

; FUNCTION: WEATHERM 0x20ac1212
BlendWeather PROC USES edi esi ebx
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.local1_area_def.local_active
    cmp     esi, ebx
    je      at_20ac1233
    lea     esi, [edi].GLOBAL.local2_clouds.up_cloud_top
    lea     ebx, [edi].GLOBAL.local2_clouds_51.up_cloud_type
    jmp     at_20ac123f

at_20ac1233:
    lea     esi, [edi].GLOBAL.local1_clouds.up_cloud_top
    lea     ebx, [edi].GLOBAL.local1_clouds_51.up_cloud_type

at_20ac123f:
    push    ebx
    lea     ebx, [edi].GLOBAL.global_clouds.up_cloud_top
    lea     edi, [edi].GLOBAL.average_clouds.up_cloud_top
    call    MergeCloudLayer
    add     ebx, 2
    add     esi, 2
    add     edi, 2
    call    MergeCloudLayer
    add     ebx, 2
    add     esi, 2
    add     edi, 2
    call    MergeCloudLayer
    add     ebx, 2
    add     esi, 2
    add     edi, 2
    call    MergeTemperature
    call    MixCloudTypeThree
    call    MixCloudTypeThree
    call    MixCloudTypeThree
    mov     cx, 2
    call    MixCloudType
    mov     edi, ImportTable.global.state
    pop     esi
    lea     ebx, [edi].GLOBAL.global_clouds_51.up_cloud_type
    lea     edi, [edi].GLOBAL.average_clouds_51.up_cloud_type
    mov     edx, 4
    mov     ecx, 1
    push    1
    call    InterpolateArrayAt
    mov     edx, 0ah
    push    1
    call    InterpolateArrayAt
    mov     edx, 10h
    push    1
    call    InterpolateArrayAt
    cmp     ax, 2000h
    jae     at_20ac12d7
    mov     ebx, esi

at_20ac12d7:
    mov     dx, [ebx]
    mov     [edi], dx
    mov     dx, [ebx+2]
    mov     [edi+2], dx
    mov     dx, [ebx+6]
    mov     [edi+6], dx
    mov     dx, [ebx+8]
    mov     [edi+8], dx
    mov     dx, [ebx+0ch]
    mov     [edi+0ch], dx
    mov     dx, [ebx+0eh]
    mov     [edi+0eh], dx
    mov     edi, ImportTable.global.state
    add     esi, 12h
    lea     ebx, [edi].GLOBAL.global_visib.visib
    lea     edi, [edi].GLOBAL.average_visib.visib
    mov     edx, 0
    push    1
    call    InterpolateArrayAt
    ret
BlendWeather ENDP

; FUNCTION: WEATHERM 0x20ac132a
MixCloudTypeThree PROC
    mov     ecx, 3
MixCloudTypeThree ENDP

; FUNCTION: WEATHERM 0x20ac132f
MixCloudType PROC
    push    1
    call    InterpolateWords
    mov     ecx, 1
    push    4
    call    InterpolateWords
    mov     ecx, 2
    push    1
    call    InterpolateWords
    ret
MixCloudType ENDP

; FUNCTION: WEATHERM 0x20ac134f
InterpolateArrayAt PROC USES ebx ecx esi edi, argument1:DWORD
    add     esi, edx
    add     ebx, edx
    sub     esp, 2
    push    WORD PTR argument1
    call    InterpolateWords
    ret
InterpolateArrayAt ENDP

; FUNCTION: WEATHERM 0x20ac136e
InterpolateWords PROC USES eax, argument1:DWORD
    mov     WORD PTR g_weight, ax
    mov     dx, 4000h
    sub     dx, ax
    mov     WORD PTR g_otherWeight, dx

at_20ac1386:
    push    ecx
    push    edi
    test    WORD PTR argument1, 4
    jne     at_20ac1404
    test    WORD PTR argument1, 1
    jne     at_20ac13a8
    mov     ax, [esi]
    or      ax, ax
    je      at_20ac13fa
    mov     ax, [ebx]
    or      ax, ax
    je      at_20ac13ff

at_20ac13a8:
    mov     ax, [esi]
    test    WORD PTR argument1, 2
    jne     at_20ac13cc
    mul     WORD PTR g_otherWeight
    mov     cx, ax
    mov     di, dx
    mov     ax, [ebx]
    mul     WORD PTR g_weight
    jmp     at_20ac13e3

at_20ac13cc:
    imul    WORD PTR g_otherWeight
    mov     cx, ax
    mov     di, dx
    mov     ax, [ebx]
    imul    WORD PTR g_weight

at_20ac13e3:
    add     ax, cx
    adc     dx, di
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    mov     ax, dx
    jmp     at_20ac1423

at_20ac13fa:
    mov     ax, [ebx]
    jmp     at_20ac1423

at_20ac13ff:
    mov     ax, [esi]
    jmp     at_20ac1423

at_20ac1404:
    mov     ax, [esi]
    sub     ax, [ebx]
    imul    WORD PTR g_otherWeight
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    mov     ax, [ebx]
    add     ax, dx

at_20ac1423:
    pop     edi
    pop     ecx
    mov     [edi], ax
    add     ebx, 2
    add     esi, 2
    add     edi, 2
    dec     ecx
    jne     at_20ac1386
    ret
InterpolateWords ENDP

; FUNCTION: WEATHERM 0x20ac143d
MergeCloudLayer PROC
    cmp     WORD PTR [esi], 0
    jne     at_20ac146c
    mov     edx, [ebx]
    mov     [edi], edx
    add     edi, 4
    add     ebx, 4
    add     esi, 4
    mov     cx, [esi]
    push    ecx
    mov     WORD PTR [esi], 0
    mov     ecx, 1
    push    1
    call    InterpolateWords
    pop     ecx
    mov     [esi-2], cx
    jmp     at_20ac14b3

at_20ac146c:
    cmp     WORD PTR [ebx], 0
    jne     at_20ac149b
    mov     edx, [esi]
    mov     [edi], edx
    add     edi, 4
    add     ebx, 4
    add     esi, 4
    mov     cx, [ebx]
    push    ecx
    mov     WORD PTR [ebx], 0
    mov     ecx, 1
    push    1
    call    InterpolateWords
    pop     ecx
    mov     [ebx-2], cx
    jmp     at_20ac14b3

at_20ac149b:
    mov     ecx, 2
    push    3
    call    InterpolateWords
    mov     ecx, 1
    push    1
    call    InterpolateWords

at_20ac14b3:
    ret
MergeCloudLayer ENDP

; FUNCTION: WEATHERM 0x20ac14b4
MergeTemperature PROC
    cmp     ax, 0
    je      at_20ac14c0
    cmp     ax, 4000h
    jne     at_20ac14ce

at_20ac14c0:
    mov     ecx, 0ch
    push    3
    call    InterpolateWords
    jmp     at_20ac1509

at_20ac14ce:
    mov     WORD PTR g_loopCounter, 3
    push    eax
    cmp     ax, 2000h
    jl      at_20ac14e4
    mov     ax, 4000h
    jmp     at_20ac14e7

at_20ac14e4:
    xor     ax, ax

at_20ac14e7:
    mov     ecx, 2
    push    3
    call    InterpolateWords
    dec     WORD PTR g_loopCounter
    jns     at_20ac14e7
    mov     ecx, 4
    push    3
    call    InterpolateWords
    pop     eax

at_20ac1509:
    push    edi
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.average_temp_pres.barom_pressure, 34f0h
    jbe     at_20ac1526
    cmp     [edi].GLOBAL.average_temp_pres.barom_pressure, 4a10h
    jb      at_20ac152f

at_20ac1526:
    mov     [edi].GLOBAL.average_temp_pres.barom_pressure, 3f80h

at_20ac152f:
    pop     edi
    ret
MergeTemperature ENDP

; FUNCTION: WEATHERM 0x20ac1531
PrepareLocalArea PROC USES edi esi ebx
    cmp     WORD PTR [esi], 0
    jne     at_20ac153e
    ret

at_20ac153e:
    push    esi
    mov     eax, [esi+8]
    add     eax, [esi+18h]
    rcr     eax, 1
    mov     [esi+3ch], eax
    mov     edx, [esi+10h]
    add     edx, [esi+20h]
    rcr     edx, 1
    mov     [esi+44h], edx
    mov     eax, [esi+8]
    mov     ecx, [esi+10h]
    call    GetRelativePosition
    mov     ecx, DWORD PTR g_relativeLatitude
    mov     edx, eax
    or      edx, ecx
    je      at_20ac157c

at_20ac156c:
    add     eax, eax
    jno     at_20ac1574
    rcr     eax, 1
    jmp     at_20ac157c

at_20ac1574:
    add     ecx, ecx
    jno     at_20ac156c
    rcr     ecx, 1
    sar     eax, 1

at_20ac157c:
    CALL_MODULE utility, UtilityLinkage, vectorAngle, eax, ecx
    push    eax
    call    GetLocalOffset
    pop     eax
    pop     esi
    mov     [esi+48h], ax
    mov     eax, DWORD PTR g_offsetNorth
    add     eax, eax
    mov     [esi+4ch], eax
    ret
PrepareLocalArea ENDP

; FUNCTION: WEATHERM 0x20ac15ba
MeasureAreaDistance PROC USES edi esi
    mov     edi, DWORD PTR g_position
    mov     eax, [edi+4]
    mov     ecx, [edi+0ch]
    call    GetRelativePosition
    push    esi
    mov     ax, [esi+48h]
    call    GetLocalOffset
    pop     esi
    mov     eax, DWORD PTR g_offsetEast
    mov     ebx, DWORD PTR g_offsetNorth
    or      eax, eax
    jns     at_20ac15e9
    neg     eax

at_20ac15e9:
    or      ebx, ebx
    jns     at_20ac15ef
    neg     ebx

at_20ac15ef:
    ret
MeasureAreaDistance ENDP

; FUNCTION: WEATHERM 0x20ac15f2
ComputeAreaWeight PROC USES edi esi ebx
    cmp     WORD PTR [esi], 0
    jne     at_20ac1605
    mov     WORD PTR [esi+50h], 4000h
    ret

at_20ac1605:
    push    ebx
    mov     ebx, 24h
    call    ScaleAreaDistance
    pop     eax
    push    edx
    mov     ebx, 4ch
    call    ScaleAreaDistance
    pop     eax
    cmp     ax, dx
    jge     at_20ac1625
    mov     ax, dx

at_20ac1625:
    mov     [esi+50h], ax
    ret
ComputeAreaWeight ENDP

; FUNCTION: WEATHERM 0x20ac162d
ScaleAreaDistance PROC USES edi esi ebx esi
    mov     edx, [esi+ebx]
    sar     edx, 1
    sub     eax, edx
    xor     dx, dx
    or      eax, eax
    js      at_20ac165a
    mov     ebx, [esi+28h]
    mov     dx, 4000h
    cmp     eax, ebx
    jb      at_20ac164c
    jae     at_20ac165a

at_20ac164c:
    shl     eax, 0eh
    shr     eax, 1
    shr     ebx, 1
    xor     edx, edx
    div     ebx
    mov     dx, ax

at_20ac165a:
    ret
ScaleAreaDistance ENDP

; FUNCTION: WEATHERM 0x20ac165f
GetRelativePosition PROC USES edi esi ebx
    LOCAL local4:DWORD
    LOCAL local6:WORD
    LOCAL local8:WORD
    LOCAL local12:DWORD
    LOCAL local16:DWORD
    sub     eax, [esi+3ch]
    mov     DWORD PTR g_relativeLatitude, eax
    sub     ecx, [esi+44h]
    mov     local4, ecx
    mov     local6, 0
    lea     ebx, [esi+38h]
    push    esi
    CALL_MODULE utility, UtilityLinkage, longitudeToMeters, ADDR local8, ebx, ADDR local16
    pop     esi
    mov     eax, local12
    mov     DWORD PTR g_relativeLongitude, eax
    ret
GetRelativePosition ENDP

; FUNCTION: WEATHERM 0x20ac16b9
GetLocalOffset PROC USES edi esi ebx
    LOCAL local2:WORD
    LOCAL local4:WORD
    mov     bx, ax
    ALIGN_STACK
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    bx
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
    ALIGN_STACK
    push    OFFSET g_offsetNorth
    push    OFFSET g_offsetEast
    sub     esp, 2
    push    local4
    sub     esp, 2
    push    local2
    push    DWORD PTR g_relativeLatitude
    push    DWORD PTR g_relativeLongitude
    CALL_LINK utility, UtilityLinkage, rotatePoint
    RESTORE_STACK
    ret
GetLocalOffset ENDP

; FUNCTION: WEATHERM 0x20ac173f
UpdateClouds PROC USES edi esi ebx
    mov     edi, DWORD PTR g_position
    mov     ax, [edi+14h]
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.average_clouds.up_cloud_top
    lea     edi, [edi].GLOBAL.average_clouds_51.up_cloud_type
    mov     bx, [edi+10h]
    mov     cx, [edi+0eh]
    mov     dx, [edi+0ch]
    cmp     ax, [esi+10h]
    ja      at_20ac1776
    cmp     ax, [esi+12h]
    jae     at_20ac17ad

at_20ac1776:
    mov     bx, [edi+4]
    mov     cx, [edi+2]
    mov     dx, [edi]
    cmp     ax, [esi]
    ja      at_20ac178c
    cmp     ax, [esi+2]
    jae     at_20ac17ad

at_20ac178c:
    mov     bx, [edi+0ah]
    mov     cx, [edi+8]
    mov     dx, [edi+6]
    cmp     ax, [esi+8]
    ja      at_20ac17a4
    cmp     ax, [esi+0ah]
    jae     at_20ac17ad

at_20ac17a4:
    xor     bx, bx
    xor     cx, cx
    xor     dx, dx

at_20ac17ad:
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.in_cloud_turb, bx
    mov     [edi].GLOBAL.in_cloud_charact, cx
    mov     [edi].GLOBAL.in_cloud_type, dx
    mov     ax, [esi]
    add     ax, [esi+2]
    rcr     ax, 1
    mov     [edi].GLOBAL.visual_cloud_2.altitude, ax
    push    ebx
    mov     ax, [esi]
    push    eax
    CALL_MODULE graphics3D, Graphics3DLinkage, queryGround, ADDR [edi].GLOBAL.plane0time.llapbh, OFFSET g_cloudPosition, 0, 0, 1
    CALL_MODULE utility, UtilityLinkage, doubleToLatitude, OFFSET g_cloudPosition, OFFSET g_cloudLatitude
    mov     ebx, DWORD PTR g_cloudLatitude[4]
    pop     eax
    cmp     ax, bx
    jae     at_20ac184f
    xor     eax, eax

at_20ac184f:
    mov     [edi].GLOBAL.visual_cloud_2.active, ax
    sub     ax, [esi+2]
    mov     [edi].GLOBAL.visual_cloud_2.height, ax
    mov     ax, [esi+0eh]
    mul     [edi].GLOBAL.weather_deviation
    add     [edi].GLOBAL.visual_cloud_2.height, dx
    mov     ax, [esi+4]
    mov     [edi].GLOBAL.visual_cloud_2.density, ax
    mov     ax, [esi+8]
    add     ax, [esi+0ah]
    rcr     ax, 1
    add     ebx, 0c8h
    cmp     bx, ax
    jl      at_20ac189c
    mov     eax, ebx
    sub     ebx, 0c8h

at_20ac189c:
    mov     [edi].GLOBAL.visual_cloud_1.altitude, ax
    mov     ax, [esi+8]
    cmp     ax, bx
    jae     at_20ac18ae
    xor     eax, eax

at_20ac18ae:
    mov     [edi].GLOBAL.visual_cloud_1.active, ax
    sub     ax, [esi+0ah]
    mov     [edi].GLOBAL.visual_cloud_1.height, ax
    mov     ax, [esi+0eh]
    mul     [edi].GLOBAL.weather_deviation
    add     [edi].GLOBAL.visual_cloud_1.height, dx
    mov     ax, [esi+0ch]
    mov     [edi].GLOBAL.visual_cloud_1.density, ax
    mov     ax, [esi+10h]
    cmp     ax, bx
    jae     at_20ac18e8
    xor     eax, eax

at_20ac18e8:
    mov     [edi].GLOBAL.visual_cloud_cumulus.active, ax
    pop     ebx
    mov     [edi].GLOBAL.visual_cloud_cumulus.altitude, ax
    mov     ax, [esi+14h]
    mov     [edi].GLOBAL.visual_cloud_cumulus.density, ax
    mov     ax, [esi+10h]
    sub     ax, [esi+12h]
    mov     [edi].GLOBAL.visual_cloud_cumulus.thick, ax
    ret
UpdateClouds ENDP

; FUNCTION: WEATHERM 0x20ac1915
UpdateTemperature PROC USES edi esi ebx
    LOCAL local2:WORD
    LOCAL local4:WORD
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.average_temp_pres.tmp_surf_alt, 0d8f1h
    jne     at_20ac1941
    mov     [edi].GLOBAL.average_temp_pres.tmp_surf_alt, 0
    mov     [edi].GLOBAL.average_temp_pres.tmp_surf_temp, 0f00h

at_20ac1941:
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    mov     dx, 1aah
    imul    dx
    mov     al, ah
    mov     ah, dl
    mov     dl, dh
    add     ax, [edi].GLOBAL.average_temp_pres.tmp_surf_temp
    mov     bx, ax
    mov     WORD PTR g_temperatureBase, bx
    neg     bx
    movsx   ebx, bx
    mov     DWORD PTR g_factor, ebx
    movsx   ebx, [edi].GLOBAL.average_temp_pres.tmp_surf_temp
    add     DWORD PTR g_factor, ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    mov     WORD PTR g_altitude, dx
    mov     WORD PTR g_altitudeSpan, dx
    xor     dx, dx
    mov     cx, [edi].GLOBAL.average_temp_pres.barom_pressure
    mov     WORD PTR g_pressure, cx
    call    ComputePressure
    mov     cx, ax
    mov     WORD PTR g_pressure, cx
    mov     bx, [edi].GLOBAL.average_temp_pres.tmp_surf_temp
    mov     WORD PTR g_temperatureBase, bx
    mov     edi, DWORD PTR g_position
    mov     ax, [edi+14h]
    mov     WORD PTR g_altitude, ax
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.average_temp_pres.tmp_surf_alt, 0d8f1h
    je      at_20ac1a44
    cmp     ax, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    jg      at_20ac1a44
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    sub     ax, WORD PTR g_altitude
    mov     dx, 1aah
    imul    dx
    mov     al, ah
    mov     ah, dl
    mov     dl, dh
    movsx   eax, ax
    mov     DWORD PTR g_factor, eax
    add     ax, [edi].GLOBAL.average_temp_pres.tmp_surf_temp
    mov     bx, ax
    push    ebx
    mov     dx, WORD PTR g_altitude
    sub     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    mov     WORD PTR g_altitudeSpan, dx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    call    ComputePressure
    mov     cx, ax
    pop     ebx
    jmp     at_20ac1c94

at_20ac1a44:
    mov     cx, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    cmp     [edi].GLOBAL.average_temp_pres.tmp_low_alt, 0d8f1h
    je      at_20ac1c01
    cmp     ax, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    jg      at_20ac1a8c
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_low_temp
    call    InterpolateTemperature
    push    ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    call    ComputePressure
    mov     cx, ax
    pop     ebx
    jmp     at_20ac1c94

at_20ac1a8c:
    push    eax
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_low_temp
    push    eax
    push    eax
    mov     WORD PTR g_altitude, cx
    call    InterpolateTemperature
    pop     ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_surf_alt
    call    ComputePressure
    mov     cx, ax
    mov     WORD PTR g_pressure, cx
    pop     ebx
    mov     WORD PTR g_temperatureBase, bx
    pop     eax
    mov     WORD PTR g_altitude, ax
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    cmp     [edi].GLOBAL.average_temp_pres.tmp_mid_alt, 0d8f1h
    je      at_20ac1c01
    cmp     ax, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    jg      at_20ac1b17
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_mid_temp
    mov     bx, [edi].GLOBAL.average_temp_pres.tmp_low_temp
    mov     cx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    call    InterpolateTemperature
    push    ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    call    ComputePressure
    mov     cx, ax
    pop     ebx
    jmp     at_20ac1c94

at_20ac1b17:
    push    eax
    mov     cx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_mid_temp
    push    eax
    push    eax
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    mov     WORD PTR g_altitude, cx
    call    InterpolateTemperature
    pop     ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_low_alt
    call    ComputePressure
    mov     cx, ax
    mov     WORD PTR g_pressure, cx
    pop     ebx
    mov     WORD PTR g_temperatureBase, bx
    pop     eax
    mov     WORD PTR g_altitude, ax
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    cmp     [edi].GLOBAL.average_temp_pres.tmp_up_alt, 0d8f1h
    je      at_20ac1c01
    cmp     ax, [edi].GLOBAL.average_temp_pres.tmp_up_alt
    jg      at_20ac1bb0
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_up_temp
    mov     bx, [edi].GLOBAL.average_temp_pres.tmp_mid_temp
    mov     cx, [edi].GLOBAL.average_temp_pres.tmp_up_alt
    call    InterpolateTemperature
    push    ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    call    ComputePressure
    mov     cx, ax
    pop     ebx
    jmp     at_20ac1c94

at_20ac1bb0:
    push    eax
    mov     ax, [edi].GLOBAL.average_temp_pres.tmp_up_temp
    push    eax
    push    eax
    mov     cx, [edi].GLOBAL.average_temp_pres.tmp_up_alt
    mov     WORD PTR g_altitude, cx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    call    InterpolateTemperature
    pop     ebx
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_mid_alt
    call    ComputePressure
    mov     cx, ax
    mov     WORD PTR g_pressure, cx
    pop     ebx
    mov     WORD PTR g_temperatureBase, bx
    pop     eax
    mov     WORD PTR g_altitude, ax
    mov     dx, [edi].GLOBAL.average_temp_pres.tmp_up_alt

at_20ac1c01:
    cmp     dx, 2af8h
    jge     at_20ac1c7b
    cmp     WORD PTR g_altitude, 2af8h
    jl      at_20ac1c24
    mov     ax, WORD PTR g_altitude
    push    eax
    mov     ax, 2af8h
    mov     WORD PTR g_altitude, ax

at_20ac1c24:
    sub     ax, dx
    mov     WORD PTR g_altitudeSpan, ax
    mov     dx, 0fe56h
    imul    dx
    mov     al, ah
    mov     ah, dl
    mov     dl, dh
    movsx   eax, ax
    mov     DWORD PTR g_factor, eax
    add     ax, WORD PTR g_temperatureBase
    mov     bx, ax
    push    ebx
    call    ComputePressure
    mov     cx, ax
    mov     WORD PTR g_pressure, cx
    pop     ebx
    mov     WORD PTR g_temperatureBase, bx
    cmp     WORD PTR g_altitude, 2af8h
    jl      at_20ac1c94
    pop     edx
    mov     WORD PTR g_altitude, dx
    mov     dx, 2af8h

at_20ac1c7b:
    mov     DWORD PTR g_factor, 0
    call    ComputePressure
    mov     cx, ax
    mov     bx, WORD PTR g_temperatureBase

at_20ac1c94:
    mov     [edi].GLOBAL.ambient_pres_mbar, cx
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    bx
    call    UpdateTemperatureVariation
    mov     ax, local2
    mov     [edi].GLOBAL.ambient_temp_degC, ax
    ret
UpdateTemperature ENDP

; FUNCTION: WEATHERM 0x20ac1cbd
UpdatePressureDrift PROC USES ebx esi edi, argument1:DWORD
    mov     ebx, argument1
    cmp     ebx, 3
    jae     at_20ac1dd5
    shl     ebx, 2
    mov     esi, DWORD PTR g_pressureAreas[ebx]
    cmp     WORD PTR [esi+16h], 0
    je      at_20ac1dd5
    shr     ebx, 2
    mov     ax, [esi+14h]
    cmp     ax, WORD PTR g_pressureLast[ebx]
    je      at_20ac1d0c
    mov     WORD PTR g_pressureBase[ebx], ax
    mov     WORD PTR g_pressureTarget[ebx], 0
    mov     WORD PTR g_pressureCurrent[ebx], 0

at_20ac1d0c:
    mov     ax, WORD PTR g_pressureCurrent[ebx]
    cmp     ax, WORD PTR g_pressureTarget[ebx]
    jne     at_20ac1d52
    CALL_MODULE utility, UtilityLinkage, random
    sar     ax, 8
    mov     WORD PTR g_pressureTarget[ebx], ax
    mov     WORD PTR g_pressurePhase[ebx], 0

at_20ac1d52:
    CALL_MODULE utility, UtilityLinkage, random
    and     ax, 1ffh
    mov     edi, ImportTable.global.state
    mul     [edi].GLOBAL.sim_speed
    shrd    ax, dx, 8
    add     WORD PTR g_pressurePhase[ebx], ax
    jae     at_20ac1dbc
    mov     WORD PTR g_pressurePhase[ebx], 0
    mov     ax, WORD PTR g_pressureTarget[ebx]
    sub     ax, WORD PTR g_pressureCurrent[ebx]
    sar     ax, 10h
    shl     ax, 1
    add     ax, 1
    add     WORD PTR g_pressureCurrent[ebx], ax

at_20ac1dbc:
    mov     ax, WORD PTR g_pressureCurrent[ebx]
    add     ax, WORD PTR g_pressureBase[ebx]
    mov     [esi+14h], ax
    mov     WORD PTR g_pressureLast[ebx], ax

at_20ac1dd5:
    ret
UpdatePressureDrift ENDP

; FUNCTION: WEATHERM 0x20ac1ddc
UpdateTemperatureVariation PROC USES ebx esi edi, argument1:DWORD, argument2:DWORD, argument3:DWORD
    LOCAL local2:WORD
    LOCAL local4:WORD
    mov     edi, ImportTable.global.state
    mov     bx, WORD PTR argument1
    push    ebx
    xor     dx, dx
    test    [edi].GLOBAL.average_temp_pres.tmp_variation, 0ffffh
    je      at_20ac1e6b
    mov     al, [edi].GLOBAL.clock_hour
    xor     ah, ah
    mul     WORD PTR g_hourScale
    mov     bx, ax
    mov     al, [edi].GLOBAL.clock_minute
    mul     BYTE PTR g_minuteScale
    add     bx, ax
    sub     bx, 5550h
    ALIGN_STACK
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    bx
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
    mov     ax, local2
    sar     ax, 1
    sub     ax, 3fffh
    imul    [edi].GLOBAL.average_temp_pres.tmp_range
    add     ax, ax
    adc     dx, dx

at_20ac1e6b:
    mov     ebx, argument3
    mov     [ebx], dx
    pop     ebx
    add     dx, bx
    mov     ebx, argument2
    mov     [ebx], dx
    ret
UpdateTemperatureVariation ENDP

; FUNCTION: WEATHERM 0x20ac1e82
UpdateWind PROC USES edi esi ebx
    mov     edi, DWORD PTR g_position
    mov     ax, [edi+14h]
    mov     edi, ImportTable.global.state
    sub     ax, WORD PTR [edi].GLOBAL.ground_alt[1]
    call    UpdateWindAtAltitude
    mov     ax, di
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.ambient_winde, ax
    mov     [edi].GLOBAL.ambient_winda, dx
    mov     [edi].GLOBAL.ambient_windn, cx
    mov     [edi].GLOBAL.weather_turb, bh
    ret
UpdateWind ENDP

; FUNCTION: WEATHERM 0x20ac1ec6
UpdateWindAtAltitude PROC
    LOCAL local2:WORD
    LOCAL local4:WORD
    mov     edi, ImportTable.global.state
    cmp     ax, [edi].GLOBAL.average_winds.wnd_surf_depth
    jb      at_20ac1f60
    add     ax, WORD PTR [edi].GLOBAL.ground_alt[1]
    cmp     ax, [edi].GLOBAL.average_winds.wnd_low_bot
    jb      at_20ac1ef5
    cmp     ax, [edi].GLOBAL.average_winds.wnd_low_top
    jb      at_20ac1f4b

at_20ac1ef5:
    cmp     ax, [edi].GLOBAL.average_winds.wnd_mid_bot
    jb      at_20ac1f07
    cmp     ax, [edi].GLOBAL.average_winds.wnd_mid_top
    jb      at_20ac1f36

at_20ac1f07:
    cmp     ax, [edi].GLOBAL.average_winds.wnd_up_bot
    jb      at_20ac1f19
    cmp     ax, [edi].GLOBAL.average_winds.wnd_up_top
    jb      at_20ac1f21

at_20ac1f19:
    xor     bx, bx
    xor     cx, cx
    jmp     at_20ac1f79

at_20ac1f21:
    mov     bx, [edi].GLOBAL.average_winds.wnd_up_dir
    mov     cl, BYTE PTR [edi].GLOBAL.average_winds.wnd_up_vel
    mov     ch, BYTE PTR [edi].GLOBAL.average_winds.wnd_up_turb
    jmp     at_20ac1f79

at_20ac1f36:
    mov     bx, [edi].GLOBAL.average_winds.wnd_mid_dir
    mov     cl, BYTE PTR [edi].GLOBAL.average_winds.wnd_mid_vel
    mov     ch, BYTE PTR [edi].GLOBAL.average_winds.wnd_mid_turb
    jmp     at_20ac1f79

at_20ac1f4b:
    mov     bx, [edi].GLOBAL.average_winds.wnd_low_dir
    mov     cl, BYTE PTR [edi].GLOBAL.average_winds.wnd_low_vel
    mov     ch, BYTE PTR [edi].GLOBAL.average_winds.wnd_low_turb
    jmp     at_20ac1f79

at_20ac1f60:
    mov     bx, [edi].GLOBAL.average_winds.wnd_surf_dir
    mov     cl, BYTE PTR [edi].GLOBAL.average_winds.wnd_surf_vel
    mov     ch, BYTE PTR [edi].GLOBAL.average_winds.wnd_surf_turb
    inc     BYTE PTR g_surfaceToggle

at_20ac1f79:
    mov     [edi].GLOBAL.ambient_wind_dir, bx
    mov     BYTE PTR [edi].GLOBAL.ambient_wind_vel, cl
    push    ecx
    shr     BYTE PTR g_surfaceToggle, 1
    jae     at_20ac1f9c
    mov     edi, ImportTable.global.state
    add     bx, [edi].GLOBAL.magvar

at_20ac1f9c:
    ALIGN_STACK
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    bx
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
    mov     ax, local2
    imul    [edi].GLOBAL.ambient_wind_vel
    mov     al, ah
    mov     ah, dl
    mov     dx, 0fef8h
    imul    dx
    mov     al, ah
    mov     ah, dl
    mov     di, ax
    mov     ax, local4
    push    edi
    mov     edi, ImportTable.global.state
    imul    [edi].GLOBAL.ambient_wind_vel
    mov     al, ah
    mov     ah, dl
    mov     dx, 0fef8h
    imul    dx
    mov     al, ah
    mov     ah, dl
    mov     cx, ax
    mov     ah, [edi].GLOBAL.wind_updraft
    xor     al, al
    mov     dx, ax
    pop     edi
    pop     ebx
    ret
UpdateWindAtAltitude ENDP

; FUNCTION: WEATHERM 0x20ac201b
CreateWeather PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.global_auto_clouds, 0ffh
    je      at_20ac2084
    mov     [edi].GLOBAL.global_clouds.up_cloud_cover, 0
    mov     [edi].GLOBAL.global_clouds.low_cloud_top, 7d0h
    mov     [edi].GLOBAL.global_clouds.low_cloud_bot, 5dch
    CALL_MODULE utility, UtilityLinkage, random
    cmp     ax, 0d000h
    jb      at_20ac2074
    mov     ax, 0d000h

at_20ac2074:
    mov     [edi].GLOBAL.global_clouds.low_cloud_cover, ax
    mov     [edi].GLOBAL.global_clouds.thunder_cover, 0

at_20ac2084:
    test    [edi].GLOBAL.global_auto_winds, 0ffh
    je      at_20ac213c
    mov     [edi].GLOBAL.global_winds.wnd_up_top, 2710h
    mov     [edi].GLOBAL.global_winds.wnd_up_bot, 7d0h
    mov     [edi].GLOBAL.global_winds.wnd_up_vel, 0ah
    mov     [edi].GLOBAL.global_winds.wnd_up_dir, 4000h
    mov     [edi].GLOBAL.global_winds.wnd_up_turb, 0
    mov     [edi].GLOBAL.global_winds.wnd_mid_top, 7d0h
    mov     [edi].GLOBAL.global_winds.wnd_mid_bot, 3e8h
    mov     [edi].GLOBAL.global_winds.wnd_mid_vel, 0fh
    mov     [edi].GLOBAL.global_winds.wnd_mid_dir, 4000h
    mov     [edi].GLOBAL.global_winds.wnd_mid_turb, 0
    mov     [edi].GLOBAL.global_winds.wnd_low_top, 3e8h
    mov     [edi].GLOBAL.global_winds.wnd_low_bot, 32h
    mov     [edi].GLOBAL.global_winds.wnd_low_vel, 5
    mov     [edi].GLOBAL.global_winds.wnd_low_dir, 4000h
    mov     [edi].GLOBAL.global_winds.wnd_low_turb, 0
    mov     [edi].GLOBAL.global_winds.wnd_surf_depth, 32h
    mov     [edi].GLOBAL.global_winds.wnd_surf_vel, 0
    mov     [edi].GLOBAL.global_winds.wnd_surf_dir, 0
    mov     [edi].GLOBAL.global_winds.wnd_surf_turb, 0

at_20ac213c:
    mov     al, [edi].GLOBAL.global_auto_clouds
    or      al, [edi].GLOBAL.global_auto_winds
    je      at_20ac21b6
    mov     [edi].GLOBAL.global_temp_pres.tmp_up_alt, 2ee0h
    mov     [edi].GLOBAL.global_temp_pres.tmp_up_temp, 0c900h
    mov     [edi].GLOBAL.global_temp_pres.tmp_mid_alt, 0bb8h
    mov     [edi].GLOBAL.global_temp_pres.tmp_mid_temp, 0fc00h
    mov     [edi].GLOBAL.global_temp_pres.tmp_low_alt, 1f4h
    mov     [edi].GLOBAL.global_temp_pres.tmp_low_temp, 0c00h
    mov     [edi].GLOBAL.global_temp_pres.tmp_surf_alt, 0b4h
    mov     [edi].GLOBAL.global_temp_pres.tmp_surf_temp, 1100h
    mov     [edi].GLOBAL.global_temp_pres.tmp_variation, 0
    mov     [edi].GLOBAL.global_temp_pres.tmp_range, 0
    mov     [edi].GLOBAL.global_temp_pres.barom_pressure, 3f50h
    mov     [edi].GLOBAL.global_temp_pres.barom_drift, 0

at_20ac21b6:
    test    [edi].GLOBAL.local1_area_def.local_auto_clouds, 0ffffh
    je      at_20ac2214
    mov     [edi].GLOBAL.local1_clouds.up_cloud_cover, 0
    mov     [edi].GLOBAL.local1_clouds.low_cloud_top, 7d0h
    mov     [edi].GLOBAL.local1_clouds.low_cloud_bot, 5dch
    CALL_MODULE utility, UtilityLinkage, random
    and     ax, 0ffh
    xchg    al, ah
    mov     [edi].GLOBAL.local1_clouds.low_cloud_cover, ax
    mov     [edi].GLOBAL.local1_clouds.thunder_cover, 0

at_20ac2214:
    test    [edi].GLOBAL.local1_area_def.local_auto_winds, 0ffffh
    je      at_20ac22ce
    mov     [edi].GLOBAL.local1_winds.wnd_up_top, 2710h
    mov     [edi].GLOBAL.local1_winds.wnd_up_bot, 7d0h
    mov     [edi].GLOBAL.local1_winds.wnd_up_vel, 0ah
    mov     [edi].GLOBAL.local1_winds.wnd_up_dir, 4000h
    mov     [edi].GLOBAL.local1_winds.wnd_up_turb, 0
    mov     [edi].GLOBAL.local1_winds.wnd_mid_top, 7d0h
    mov     [edi].GLOBAL.local1_winds.wnd_mid_bot, 3e8h
    mov     [edi].GLOBAL.local1_winds.wnd_mid_vel, 0fh
    mov     [edi].GLOBAL.local1_winds.wnd_mid_dir, 4000h
    mov     [edi].GLOBAL.local1_winds.wnd_mid_turb, 0
    mov     [edi].GLOBAL.local1_winds.wnd_low_top, 3e8h
    mov     [edi].GLOBAL.local1_winds.wnd_low_bot, 32h
    mov     [edi].GLOBAL.local1_winds.wnd_low_vel, 5
    mov     [edi].GLOBAL.local1_winds.wnd_low_dir, 4000h
    mov     [edi].GLOBAL.local1_winds.wnd_low_turb, 0
    mov     [edi].GLOBAL.local1_winds.wnd_surf_depth, 32h
    mov     [edi].GLOBAL.local1_winds.wnd_surf_vel, 0
    mov     [edi].GLOBAL.local1_winds.wnd_surf_dir, 0
    mov     [edi].GLOBAL.local1_winds.wnd_surf_turb, 0

at_20ac22ce:
    test    [edi].GLOBAL.local2_area_def.local_auto_clouds, 0ffffh
    je      at_20ac232c
    mov     [edi].GLOBAL.local2_clouds.up_cloud_cover, 0
    mov     [edi].GLOBAL.local2_clouds.low_cloud_top, 7d0h
    mov     [edi].GLOBAL.local2_clouds.low_cloud_bot, 5dch
    CALL_MODULE utility, UtilityLinkage, random
    and     ax, 0ffh
    xchg    al, ah
    mov     [edi].GLOBAL.local2_clouds.low_cloud_cover, ax
    mov     [edi].GLOBAL.local2_clouds.thunder_cover, 0

at_20ac232c:
    test    [edi].GLOBAL.local2_area_def.local_auto_winds, 0ffffh
    je      at_20ac23e6
    mov     [edi].GLOBAL.local2_winds.wnd_up_top, 2710h
    mov     [edi].GLOBAL.local2_winds.wnd_up_bot, 7d0h
    mov     [edi].GLOBAL.local2_winds.wnd_up_vel, 0ah
    mov     [edi].GLOBAL.local2_winds.wnd_up_dir, 4000h
    mov     [edi].GLOBAL.local2_winds.wnd_up_turb, 0
    mov     [edi].GLOBAL.local2_winds.wnd_mid_top, 7d0h
    mov     [edi].GLOBAL.local2_winds.wnd_mid_bot, 3e8h
    mov     [edi].GLOBAL.local2_winds.wnd_mid_vel, 0fh
    mov     [edi].GLOBAL.local2_winds.wnd_mid_dir, 4000h
    mov     [edi].GLOBAL.local2_winds.wnd_mid_turb, 0
    mov     [edi].GLOBAL.local2_winds.wnd_low_top, 3e8h
    mov     [edi].GLOBAL.local2_winds.wnd_low_bot, 32h
    mov     [edi].GLOBAL.local2_winds.wnd_low_vel, 5
    mov     [edi].GLOBAL.local2_winds.wnd_low_dir, 4000h
    mov     [edi].GLOBAL.local2_winds.wnd_low_turb, 0
    mov     [edi].GLOBAL.local2_winds.wnd_surf_depth, 32h
    mov     [edi].GLOBAL.local2_winds.wnd_surf_vel, 0
    mov     [edi].GLOBAL.local2_winds.wnd_surf_dir, 0
    mov     [edi].GLOBAL.local2_winds.wnd_surf_turb, 0

at_20ac23e6:
    ret
CreateWeather ENDP

; FUNCTION: WEATHERM 0x20ac23ea
CopyGlobalWeather PROC USES edi esi ebx
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.global_clouds.up_cloud_top
    lea     edi, [edi].GLOBAL.average_clouds.up_cloud_top
    mov     ecx, 18h
    rep movsb
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.global_temp_pres.tmp_up_alt
    lea     edi, [edi].GLOBAL.average_temp_pres.tmp_up_alt
    mov     ecx, 18h
    rep movsb
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.global_winds.wnd_up_top
    lea     edi, [edi].GLOBAL.average_winds.wnd_up_top
    mov     ecx, 2eh
    rep movsb
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.global_clouds_51.up_cloud_type
    lea     edi, [edi].GLOBAL.average_clouds_51.up_cloud_type
    mov     ecx, 12h
    rep movsb
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.global_visib.visib
    lea     edi, [edi].GLOBAL.average_visib.visib
    mov     ecx, 2
    rep movsb
    ret
CopyGlobalWeather ENDP

; FUNCTION: WEATHERM 0x20ac246e
ApplyWeatherEffect PROC USES ebx esi edi, argument1:DWORD
    mov     ebx, argument1
    mov     al, [ebx+1]
    mov     cx, [ebx+2]
    mov     dx, [ebx+4]
    add     argument1, 8
    cmp     al, 1
    jne     at_20ac2496
    call    SetUpdraft
    ret

at_20ac2496:
    cmp     al, 2
    jne     at_20ac24a6
    call    SetTurbulence
    ret

at_20ac24a6:
    cmp     al, 3
    jne     at_20ac24b6
    call    SetTurbulence
    ret

at_20ac24b6:
    cmp     al, 4
    jne     at_20ac24bf
    call    SetUpdraftByHour

at_20ac24bf:
    ret
ApplyWeatherEffect ENDP

; FUNCTION: WEATHERM 0x20ac24c6
SetUpdraft PROC USES edi esi ebx
    call    ComputeWindFactor
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.wind_updraft, dl
    ret
SetUpdraft ENDP

; FUNCTION: WEATHERM 0x20ac24de
SetTurbulence PROC USES edi esi ebx
    call    ComputeWindFactor
    or      dl, dl
    jns     at_20ac24ec
    xor     dl, dl

at_20ac24ec:
    cmp     dl, 0ah
    jle     at_20ac24f3
    mov     dl, 0ah

at_20ac24f3:
    mov     al, 19h
    mul     dl
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.weather_turb, al
    ret
SetTurbulence ENDP

; FUNCTION: WEATHERM 0x20ac2507
ComputeWindFactor PROC USES edi esi ebx
    LOCAL local2:WORD
    LOCAL local4:WORD
    mov     edi, ImportTable.global.state
    mov     bx, [edi].GLOBAL.average_winds.wnd_surf_dir
    sub     bx, cx
    cmp     bx, 3fffh
    jg      at_20ac258d
    cmp     bx, 0c001h
    jl      at_20ac258d

at_20ac252e:
    push    edx
    ALIGN_STACK
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    bx
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
    pop     eax
    mov     cx, local4
    or      cx, cx
    js      at_20ac258d
    imul    cx
    add     ax, ax
    adc     dx, dx
    xor     ah, ah
    mov     edi, ImportTable.global.state
    mov     al, BYTE PTR [edi].GLOBAL.average_winds.wnd_surf_vel
    imul    dx
    add     ax, ax
    adc     dx, dx
    ret

at_20ac258d:
    cmp     al, 3
    jne     at_20ac2598
    add     bx, 8000h
    jmp     at_20ac252e

at_20ac2598:
    xor     dx, dx
    ret
ComputeWindFactor ENDP

; FUNCTION: WEATHERM 0x20ac25a0
SetUpdraftByHour PROC USES edi esi ebx
    mov     edi, ImportTable.global.state
    mov     al, [edi].GLOBAL.clock_hour
    sub     al, 6
    js      at_20ac25c1
    cmp     al, 6
    jbe     at_20ac25c3
    mov     al, 12h
    sub     al, [edi].GLOBAL.clock_hour
    jns     at_20ac25c3

at_20ac25c1:
    xor     eax, eax

at_20ac25c3:
    mov     [edi].GLOBAL.wind_updraft, al
    ret
SetUpdraftByHour ENDP

; FUNCTION: WEATHERM 0x20ac25cd
InterpolateTemperature PROC USES edi esi
    movsx   eax, ax
    movsx   ebx, bx
    movsx   ecx, cx
    movsx   edx, dx
    push    ebx
    push    edx
    mov     ebx, eax
    sub     ecx, edx
    mov     WORD PTR g_altitudeSpan, cx
    movsx   edx, WORD PTR g_altitude
    pop     eax
    sub     edx, eax
    sar     edx, 1
    xor     eax, eax
    test    ecx, ecx
    je      at_20ac2612
    idiv    ecx

at_20ac25fc:
    xchg    eax, ebx
    pop     ecx
    sub     eax, ecx
    mov     DWORD PTR g_factor, eax
    imul    ebx
    shl     eax, 1
    rcl     edx, 1
    add     edx, ecx
    mov     ebx, edx
    ret

at_20ac2612:
    xor     eax, eax
    jmp     at_20ac25fc
InterpolateTemperature ENDP

; FUNCTION: WEATHERM 0x20ac2616
ComputePressure PROC USES edi esi ebx
    LOCAL local4:DWORD
    LOCAL local6:WORD
    LOCAL local8:WORD
    LOCAL local12:DWORD
    LOCAL local16:DWORD
    cmp     DWORD PTR g_factor, 0
    je      at_20ac2727
    push    ebx
    mov     ebx, DWORD PTR g_factor
    neg     ebx
    movsx   eax, WORD PTR g_altitudeSpan
    cdq
    shl     eax, 10h
    call    MultiplyFixed
    shl     edx, 10h
    mov     dx, ax
    mov     local4, edx
    mov     local6, cx
    CALL_MODULE utility, UtilityLinkage, multiplyFixed48, ADDR local8, 23h, ADDR local16
    mov     eax, local12
    shl     eax, 10h
    mov     edi, local16
    shr     edi, 10h
    mov     ax, di
    sar     eax, 3
    mov     DWORD PTR g_pressureFactor, eax
    movsx   ebx, WORD PTR g_temperatureBase
    add     ebx, 11126h
    pop     eax
    cwde
    add     eax, 11126h
    xor     edx, edx
    call    MultiplyFixed
    mov     dx, ax
    mov     ax, cx
    call    TemperatureCurve
    mov     WORD PTR g_temperatureLow, ax
    mov     WORD PTR g_temperatureHigh, dx
    shl     edx, 10h
    mov     dx, ax
    mov     eax, DWORD PTR g_pressureFactor
    imul    edx
    shr     eax, 10h
    call    PressureCurve
    shl     edx, 10h
    mov     dx, ax
    mov     local4, edx
    mov     local6, 0
    ALIGN_STACK
    lea     eax, local16
    push    eax
    sub     esp, 2
    push    WORD PTR g_pressure
    lea     eax, local8
    push    eax
    CALL_LINK utility, UtilityLinkage, multiplyFixed48
    RESTORE_STACK
    mov     eax, local12
    sar     eax, 1
    jmp     at_20ac27a5

at_20ac2727:
    push    edx
    movsx   eax, WORD PTR g_temperatureBase
    add     eax, 11126h
    mov     ebx, 75h
    mul     ebx
    shr     eax, 2
    mov     ebx, eax
    pop     eax
    sub     ax, WORD PTR g_altitude
    cwde
    cdq
    shl     eax, 8
    call    MultiplyFixed
    mov     dx, ax
    mov     ax, cx
    call    PressureCurve
    shl     edx, 10h
    mov     dx, ax
    mov     local4, edx
    mov     local6, 0
    ALIGN_STACK
    lea     eax, local16
    push    eax
    sub     esp, 2
    push    WORD PTR g_pressure
    lea     eax, local8
    push    eax
    CALL_LINK utility, UtilityLinkage, multiplyFixed48
    RESTORE_STACK
    mov     eax, local12
    sar     eax, 1

at_20ac27a5:
    ret
ComputePressure ENDP

; FUNCTION: WEATHERM 0x20ac27aa
TemperatureCurve PROC USES edi esi ebx ebx
    cmp     dx, 2
    jl      at_20ac27be
    mov     dx, 1
    mov     ax, 0ffffh
    jmp     at_20ac27ca

at_20ac27be:
    cmp     dx, 0
    jge     at_20ac27ca
    xor     dx, dx
    xor     ax, ax

at_20ac27ca:
    shr     dx, 1
    rcr     ax, 1
    mov     esi, OFFSET g_temperatureCurve
    call    LookupCurve
    cwd
    shl     ax, 1
    rcl     dx, 1
    shl     ax, 1
    rcl     dx, 1
    shl     ax, 1
    rcl     dx, 1
    shl     ax, 1
    rcl     dx, 1
    shl     ax, 1
    rcl     dx, 1
    ret
TemperatureCurve ENDP

; FUNCTION: WEATHERM 0x20ac27ff
PressureCurve PROC USES ebx
    push    edx
    mov     esi, OFFSET g_pressureCurve
    call    LookupCurve
    mov     cx, ax
    pop     eax
    sub     ax, 2
    neg     ax
    shl     ax, 1
    shl     ax, 1
    cmp     ax, 0
    je      at_20ac2834
    jg      at_20ac282a
    mov     ax, 0
    jmp     at_20ac2834

at_20ac282a:
    cmp     ax, 38h
    jle     at_20ac2834
    mov     ax, 38h

at_20ac2834:
    xor     esi, esi
    mov     si, ax
    mov     dx, WORD PTR g_pressureTable[esi]
    mov     ax, WORD PTR g_pressureTable[esi][2]
    mov     bx, dx
    mul     cx
    mov     di, dx
    xchg    ax, bx
    mul     cx
    add     ax, di
    mov     di, bx
    adc     dx, 0
    mov     di, bx
    ret
PressureCurve ENDP

; FUNCTION: WEATHERM 0x20ac2864
MultiplyFixed PROC
    mov     ecx, edx
    xor     ecx, ebx
    push    ecx
    or      edx, edx
    jns     at_20ac2874
    neg     eax
    not     edx
    sbb     edx, -1

at_20ac2874:
    or      ebx, ebx
    jns     at_20ac287a
    neg     ebx

at_20ac287a:
    add     eax, eax
    adc     edx, edx
    call    DivideFixed
    push    ecx
    call    DivideFixed
    mov     eax, ecx
    pop     edx
    pop     ecx
    or      ecx, ecx
    jns     at_20ac2898
    neg     eax
    not     edx
    sbb     edx, -1

at_20ac2898:
    mov     bx, ax
    shld    ecx, eax, 10h
    mov     ax, dx
    shr     edx, 10h
    ret
MultiplyFixed ENDP

; FUNCTION: WEATHERM 0x20ac28a6
DivideFixed PROC
    mov     BYTE PTR g_shiftCount, 20h

at_20ac28ad:
    sub     edx, ebx
    jae     at_20ac28c2
    add     edx, ebx
    add     ecx, ecx
    add     eax, eax
    adc     edx, edx
    dec     BYTE PTR g_shiftCount
    jne     at_20ac28ad
    ret

at_20ac28c2:
    stc
    adc     ecx, ecx
    add     eax, eax
    adc     edx, edx
    dec     BYTE PTR g_shiftCount
    jne     at_20ac28ad
    ret
DivideFixed ENDP

; FUNCTION: WEATHERM 0x20ac28d2
LookupCurve PROC
    xor     ebx, ebx
    mov     bl, ah
    shr     bl, 1
    shr     bl, 1
    and     bx, 3eh
    mov     cx, [esi+ebx]
    mov     dx, [esi+ebx+2]
    sub     dx, cx
    and     ax, 7ffh
    shl     ax, 1
    jmp     at_20ac2911
    xor     ebx, ebx
    mov     bl, ah
    shr     bl, 1
    shr     bl, 1
    shr     bl, 1
    and     bx, 1eh
    mov     cx, [esi+ebx]
    mov     dx, [esi+ebx+2]
    sub     dx, cx
    and     ax, 0fffh

at_20ac2911:
    shl     ax, 1
    shl     ax, 1
    shl     ax, 1
    imul    dx
    shl     ax, 1
    rcl     dx, 1
    add     cx, dx
    mov     ax, cx
    ret
LookupCurve ENDP

; FUNCTION: WEATHERM 0x20ac292a
WeatherTick PROC USES ebx esi edi, argument1:DWORD, argument2:DWORD
    LOCAL local4:DWORD
    mov     eax, argument1
    mov     eax, argument2
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.wind_updraft, 0
    mov     eax, [edi].GLOBAL.weather_ptr
    or      eax, eax
    je      at_20ac2978
    mov     local4, eax
    CALL_MODULE graphics3D, Graphics3DLinkage, getPosition, local4

at_20ac2978:
    mov     edi, ImportTable.global.state
    xor     eax, eax
    mov     [edi].GLOBAL.weather_ptr, eax
    mov     [edi].GLOBAL.weather_window, al
    lea     esi, [edi].GLOBAL.local1_area_def.local_active
    call    DriftClouds
    lea     esi, [edi].GLOBAL.local2_area_def.local_active
    call    DriftClouds
    mov     ebx, 0
    push    ebx
    call    UpdatePressureDrift
    mov     ebx, 1
    push    ebx
    call    UpdatePressureDrift
    mov     ebx, 2
    push    ebx
    call    UpdatePressureDrift
    ret
WeatherTick ENDP

; FUNCTION: WEATHERM 0x20ac29ca
DriftClouds PROC
    LOCAL local2:WORD
    LOCAL local4:WORD
    LOCAL local8:DWORD
    LOCAL local12:DWORD
    LOCAL local14:WORD
    LOCAL local16:WORD
    LOCAL local20:DWORD
    LOCAL local22:WORD
    LOCAL local24:WORD
    movzx   eax, WORD PTR [esi+2eh]
    or      eax, eax
    je      at_20ac2a92
    imul    eax, eax, 1ffh
    movzx   edx, [edi].GLOBAL.sim_speed
    mul     edx
    shrd    eax, edx, 8
    mov     local8, eax
    ALIGN_STACK
    lea     eax, local4
    push    eax
    lea     eax, local2
    push    eax
    sub     esp, 2
    push    WORD PTR [esi+2ch]
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
    movsx   eax, local4
    imul    local8
    shr     eax, 10h
    add     [esi+6], ax
    adc     [esi+8], edx
    add     [esi+16h], ax
    adc     [esi+18h], edx
    movsx   eax, local2
    imul    local8
    shr     eax, 10h
    mov     local14, ax
    mov     local12, edx
    CALL_MODULE utility, UtilityLinkage, metersToLongitude, ADDR local16, ADDR [edi].GLOBAL.plane0time.llapbh, ADDR local24
    mov     ax, local22
    mov     edx, local20
    add     [esi+0eh], ax
    adc     [esi+10h], edx
    add     [esi+1eh], ax
    adc     [esi+20h], edx

at_20ac2a92:
    ret
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
    int 3
DriftClouds ENDP

END
