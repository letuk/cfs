; Origin of the cloud layers on the grid of the scenery.

; The 1 Hz handler updates the layer seeds and cumulus grid.
; Both event DWORDs are unused. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x209382db
UpdateCloudSeeds PROC USES ebx esi edi ebp, eventValue:DWORD, eventData:DWORD
    mov     eax, eventValue
    mov     eax, eventData
    call    SeedCloudGrid
    call    UpdateCumulusGrid
    ret
UpdateCloudSeeds ENDP

; Locate the level 8 cell under the aircraft. Update the scale, ground
; height and layer origins. Clobbers EAX, EBX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x209382fa
SeedCloudGrid PROC
    FindCell <[edi].GLOBAL.plane0time.lla.lat.whole>, seed8_lat, latitudeToCell, cellToLatitude
    FindCell <[edi].GLOBAL.plane0time.lla.lon.whole>, seed8_lon, longitudeToCell, cellToLongitude

    ; Convert one cell of longitude to meters. The shared scratch
    ; fraction is left over from the preceding conversion.
    mov     g_cloudLatitudeStep.whole, CELL_LONGITUDE
    mov     edi, ImportTable.global.state
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, \
                OFFSET g_cloudLatitudeStep, ADDR [edi].GLOBAL.seed8_lat.filler, OFFSET g_cloudLongitudeStep
    mov     eax, CELL_LONGITUDE
    cdq
    idiv    g_cloudLongitudeStep.whole
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.seed8_scale, eax

    ; Shift the ground height by eight bits, preserving the outer bytes.
    mov     eax, [edi].GLOBAL.ground_alt
    mov     DWORD PTR [edi].GLOBAL.seed8_alt.fraction[1], eax
    mov     g_cumulusReady, 1

    ; Consume one synchronization bit and copy the seed if set.
    shr     [edi].GLOBAL.synchronize_clouds, 1
    jae     checkCell
    mov     eax, [edi].GLOBAL.seed8_lat.whole
    mov     g_lowerCloud.lat.whole, eax
    mov     g_upperCloud.lat.whole, eax
    mov     eax, [edi].GLOBAL.seed8_lon.whole
    mov     g_lowerCloud.lon.whole, eax
    mov     g_upperCloud.lon.whole, eax

checkCell:
    ; Compare longitude first. Only an unchanged longitude allows the
    ; latitude cache to update. The latitude key uses bits 8 through 23.
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lon.whole[2]
    mov     ax, dx
    xchg    g_lastLongitude, ax
    cmp     ax, dx
    jne     snapLayers
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lat.whole[1]
    mov     ax, dx
    xchg    g_lastLatitude, ax
    cmp     ax, dx
    je      done

snapLayers:
    SnapLayer g_lowerCloud, LOWER_CLOUD_SCALE
    SnapLayer g_upperCloud, UPPER_CLOUD_SCALE

done:
    ret
SeedCloudGrid ENDP

; EBX supplies the layer scale in Q16 meters per unit. Set the latitude
; spacing in meters and longitude spacing in BAM32. Clobbers EAX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x209384e1
SetCloudSpacing PROC
    mov     eax, CELL_LONGITUDE
    xor     edx, edx
    div     ebx
    mov     g_latitudeSpacing.whole, eax
    mov     edi, ImportTable.global.state
    CALL_MODULE utilities, UtilityLinkage, metersToLongitude, \
                OFFSET g_latitudeSpacing, ADDR [edi].GLOBAL.plane0time.lla, OFFSET g_longitudeSpacing
    ret
SetCloudSpacing ENDP

; Snap EAX to the longitude grid in BAM32. Return the nearest seed in EAX.
; Clobbers EBX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x20938529
SnapLongitude PROC
    mov     edi, ImportTable.global.state
    mov     ebx, [edi].GLOBAL.seed8_lon.whole
    mov     ecx, g_longitudeSpacing.whole
    call    NearestSeed
    ret
SnapLongitude ENDP

; Snap EAX to the latitude grid in meters. Return the nearest seed in EAX.
; Clobbers EBX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x20938541
SnapLatitude PROC
    mov     edi, ImportTable.global.state
    mov     ebx, [edi].GLOBAL.seed8_lat.whole
    mov     ecx, g_latitudeSpacing.whole
    call    NearestSeed
    ret
SnapLatitude ENDP

; EAX is the starting coordinate, EBX the target and ECX the spacing.
; Return the closest seed in EAX. Clobbers EDX.
; FUNCTION: MAIN 0x20938559
NearestSeed PROC
    ; Walk forward until the distance stops decreasing. Reverse once
    ; and return the last seed before the distance stopped decreasing.
    mov     g_seedDistance, MAX_SEED_DISTANCE

stepForward:
    add     eax, ecx
    call    ApproachingSeed
    jl      stepForward

stepBack:
    sub     eax, ecx
    call    ApproachingSeed
    jl      stepBack
    add     eax, ecx
    ret
NearestSeed ENDP

; Compare the distance from EAX to EBX with the previous distance.
; Return signed less-than flags for a closer seed. Clobbers EDX.
; FUNCTION: MAIN 0x20938578
ApproachingSeed PROC
    mov     edx, eax
    sub     edx, ebx
    jns     compareDistance
    neg     edx

compareDistance:
    cmp     edx, g_seedDistance
    mov     g_seedDistance, edx
    ret
ApproachingSeed ENDP
