; Placement, movement and drawing of the cumulus clouds.

; Classify contact by render bias and aircraft altitude in meters.
; Set the cumulus flags for the closest band. Clobbers EAX, EDI.
; FUNCTION: MAIN 0x209378b7
TestCumulusVisibility PROC
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.rbias
    cmp     eax, g_innerCloudBias
    jae     checkMiddle

    ; Check the band from altitude minus thickness up to altitude.
    mov     ax, [edi].GLOBAL.visual_cloud_cumulus.altitude
    cmp     ax, WORD PTR [edi].GLOBAL.plane0time.lla.alt.whole
    jb      checkMiddle
    sub     ax, [edi].GLOBAL.visual_cloud_cumulus.thick
    cmp     ax, WORD PTR [edi].GLOBAL.plane0time.lla.alt.whole
    ja      checkMiddle
    or      g_skyCloudFlags, FULL_CONTACT
    jmp     done

checkMiddle:
    mov     eax, [edi].GLOBAL.rbias
    cmp     eax, g_middleCloudBias
    jae     checkOuter
    and     g_skyCloudFlags, NOT CONTACT_BANDS
    or      g_skyCloudFlags, INNER_CONTACT
    jmp     done

checkOuter:
    mov     eax, [edi].GLOBAL.rbias
    cmp     eax, g_outerCloudBias
    jae     done
    and     g_skyCloudFlags, NOT CONTACT_BANDS
    or      g_skyCloudFlags, OUTER_CONTACT

done:
    ret
TestCumulusVisibility ENDP

; EDI points to GLOBAL. Rebuild the cumulus grid on a reset or height change.
; Use the previous seeds during a grid delay. Clobbers EAX, EBX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x20937935
ResetCumulus PROC
    cmp     [edi].GLOBAL.visual_cloud_cumulus.active, 0
    je      done
    cmp     [edi].GLOBAL.visual_cloud_cumulus.altitude, 0
    je      done
    cmp     g_cumulusReady, 0
    je      done

    ; A change in the sum of altitude and thickness requests a reset.
    xor     ax, ax
    add     ax, [edi].GLOBAL.visual_cloud_cumulus.altitude
    add     ax, [edi].GLOBAL.visual_cloud_cumulus.thick
    cmp     ax, g_cumulusHeight
    je      checkReset
    mov     g_cumulusHeight, ax
    mov     g_resetCumulus, 1

checkReset:
    cmp     g_resetCumulus, 0
    je      done
    mov     g_resetCumulus, 0

    ; During a delay, refresh the seed but keep the origin.
    mov     ax, [edi].GLOBAL.seed8_lat.fraction
    mov     cx, WORD PTR [edi].GLOBAL.seed8_lat.whole
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lat.whole[2]
    mov     g_cumulusSeed.lat.fraction, ax
    mov     WORD PTR g_cumulusSeed.lat.whole, cx
    mov     WORD PTR g_cumulusSeed.lat.whole[2], dx
    cmp     g_gridDelay, 0
    jne     seedLongitude
    mov     g_cumulusOrigin.lat.fraction, ax
    mov     WORD PTR g_cumulusOrigin.lat.whole, cx
    mov     WORD PTR g_cumulusOrigin.lat.whole[2], dx

seedLongitude:
    mov     ax, [edi].GLOBAL.seed8_lon.fraction
    mov     cx, WORD PTR [edi].GLOBAL.seed8_lon.whole
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lon.whole[2]
    mov     g_cumulusSeed.lon.fraction, ax
    mov     WORD PTR g_cumulusSeed.lon.whole, cx
    mov     WORD PTR g_cumulusSeed.lon.whole[2], dx
    cmp     g_gridDelay, 0
    jne     sizeCloud
    mov     g_cumulusOrigin.lon.fraction, ax
    mov     WORD PTR g_cumulusOrigin.lon.whole, cx
    mov     WORD PTR g_cumulusOrigin.lon.whole[2], dx

sizeCloud:
    ; Compute the Q16 reciprocal of the cumulus scale.
    mov     ebx, g_cumulusScale
    xor     eax, eax
    mov     edx, 1
    div     ebx
    mov     g_cumulusSpacing, eax

    ; Set the depth and half width of the rectangular cloud face.
    mov     ax, [edi].GLOBAL.visual_cloud_cumulus.thick
    shr     ax, FACE_SHIFT
    neg     ax
    mov     g_cumulusCorners[0 * SIZEOF BglVertex].z, ax
    mov     g_cumulusCorners[1 * SIZEOF BglVertex].z, ax
    mov     ax, [edi].GLOBAL.visual_cloud_cumulus.thick
    mov     dx, WIDTH_RATIO
    mul     dx
    add     dx, 0
    mov     ax, dx
    shr     ax, FACE_SHIFT
    mov     g_cumulusCorners[1 * SIZEOF BglVertex].x, ax
    mov     g_cumulusCorners[2 * SIZEOF BglVertex].x, ax
    neg     ax
    mov     g_cumulusCorners[0 * SIZEOF BglVertex].x, ax
    mov     g_cumulusCorners[3 * SIZEOF BglVertex].x, ax

    ; Use the unquartered width for the three contact bands.
    mov     cx, dx
    SetCloudBias g_innerCloudBias, INNER_RATIO
    SetCloudBias g_middleCloudBias, MIDDLE_RATIO
    SetCloudBias g_outerCloudBias, OUTER_RATIO

    mov     cx, CUMULUS_COUNT
    xor     edi, edi
    xor     esi, esi

placeCloud:
    push    ecx
    cmp     g_gridDelay, 0
    je      newSeeds
    PlaceCumulus
    jmp     setAltitude

newSeeds:
    CALL_MODULE utilities, UtilityLinkage, random
    mov     g_cloudSeedPairs[esi].latitude, ax
    call    SetCumulusLatitude
    CALL_MODULE utilities, UtilityLinkage, random
    mov     g_cloudSeedPairs[esi].longitude, ax
    call    SetCumulusLongitude

setAltitude:
    mov     ebx, ImportTable.global.state
    mov     ax, [ebx].GLOBAL.visual_cloud_cumulus.altitude
    mov     WORD PTR g_cumulusPositions[edi].alt.whole, ax
    CopyDrawingAltitude
    add     edi, SIZEOF LATLONALT
    add     esi, SIZEOF CloudSeedPair
    pop     ecx
    dec     cx
    jne     placeCloud

done:
    ret
ResetCumulus ENDP

; AX is a signed seed and EDI a byte offset into both position arrays.
; Return the whole latitude in meters in EAX. Clobbers EDX.
; FUNCTION: MAIN 0x20937bba
SetCumulusLatitude PROC
    movsx   eax, ax
    imul    g_cumulusSpacing
    shrd    eax, edx, FRACTION_BITS
    add     eax, g_cumulusOrigin.lat.whole
    mov     g_cumulusPositions[edi].lat.whole, eax
    mov     g_cumulusDrawings[edi].lat.whole, eax
    ret
SetCumulusLatitude ENDP

; AX is a signed seed and EDI a byte offset into both position arrays.
; Return the longitude in BAM32 in EAX. Clobbers EDX.
; FUNCTION: MAIN 0x20937bda
SetCumulusLongitude PROC USES ebx ecx
    movsx   eax, ax
    imul    g_cumulusSpacing
    mov     cx, ax
    shr     eax, FRACTION_BITS
    push    esi
    push    edi
    ConvertToLongitude OFFSET g_cumulusOrigin
    pop     edi
    pop     esi
    xchg    ax, cx
    shl     eax, FRACTION_BITS
    shrd    eax, edx, FRACTION_BITS
    add     eax, g_cumulusOrigin.lon.whole
    mov     g_cumulusPositions[edi].lon.whole, eax
    mov     g_cumulusDrawings[edi].lon.whole, eax
    ret
SetCumulusLongitude ENDP

; Turn the cloud faces toward the view and apply a frame of wind drift.
; Clobbers EAX, EBX, ECX, EDX, ESI, EDI, BP.
; FUNCTION: MAIN 0x20937c66
MoveCumulus PROC
    RequireCumulus done
    call    ResetCumulus
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.visual_time.pbh.heading
    mov     g_cumulusAttitude.heading, eax
    mov     WORD PTR g_cumulusAttitude.pitch[2], -BAM_QUARTER_TURN

    mov     ax, [edi].GLOBAL.visual_cloud_cumulus.altitude
    call    GetCloudWind
    mov     g_windLongitude, ebx
    mov     g_windLatitude, eax

    ; Convert the eastward drift in meters to a longitude increment.
    mov     eax, g_windLongitude
    cdq
    mov     cx, ax
    shr     eax, FRACTION_BITS
    push    edi
    ConvertToLongitude OFFSET g_cumulusOrigin
    pop     edi
    mov     WORD PTR g_windLongitude, ax
    mov     WORD PTR g_windLongitude[2], cx
    movsx   edx, dx
    mov     g_windLongitudeHigh, edx
    mov     cx, CUMULUS_COUNT
    xor     edi, edi
    mov     ebx, ImportTable.global.state

driftCloud:
    push    cx
    CopyDrawingAltitude

    mov     eax, g_windLongitude
    mov     edx, g_windLongitudeHigh
    DriftCumulus lon

    mov     eax, g_windLatitude
    cdq
    DriftCumulus lat
    pop     cx
    add     edi, SIZEOF LATLONALT
    dec     cx
    jne     driftCloud

done:
    ret
MoveCumulus ENDP

; Reposition the clouds outside the view and clear the visibility marks.
; Clobbers EAX, EBX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x20937dbe
UpdateCumulusGrid PROC
    RequireCumulus done
    mov     g_gridUpdated, 0
    xor     ecx, ecx
    xor     edi, edi
    xor     esi, esi

checkVisible:
    cmp     g_cumulusVisible[ecx * SIZEOF WORD], 0
    jne     nextCloud
    cmp     g_gridUpdated, 0
    jne     reposition
    mov     g_gridUpdated, 1

    ; Only the first hidden cloud triggers a grid update. The cell
    ; spacing is one quarter of the cumulus spacing.
    mov     ebx, g_cumulusSpacing
    shr     ebx, GRID_SHIFT
    mov     eax, ImportTable.global.state
    mov     eax, [eax].GLOBAL.plane0time.lla.lat.whole
    sub     eax, g_cumulusSeed.lat.whole
    cdq
    idiv    ebx
    cmp     ax, g_lastCumulusLatitude
    je      updateLongitude
    mov     g_lastCumulusLatitude, ax
    cmp     g_gridDelay, 0
    jne     updateLongitude
    imul    ebx
    add     eax, g_cumulusSeed.lat.whole
    mov     g_cumulusOrigin.lat.whole, eax

updateLongitude:
    push    esi
    push    edi
    push    ecx
    mov     edi, ImportTable.global.state
    mov     eax, g_cumulusSpacing
    shr     eax, GRID_SHIFT

    ; The high word of the spacing goes into both halves of the
    ; longitude conversion input. The low word is lost.
    shld    edx, eax, FRACTION_BITS
    shr     eax, FRACTION_BITS
    xor     cx, cx
    ConvertToLongitude ADDR [edi].GLOBAL.plane0time.lla

    ; Discard the fraction and use the whole longitude step.
    mov     ax, cx
    shl     eax, FRACTION_BITS
    shrd    eax, edx, FRACTION_BITS
    mov     ebx, eax
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.plane0time.lla.lon.whole
    sub     eax, g_cumulusSeed.lon.whole
    cdq
    idiv    ebx
    pop     ecx
    pop     edi
    pop     esi
    cmp     ax, g_lastCumulusLongitude
    je      reposition
    mov     g_lastCumulusLongitude, ax
    cmp     g_gridDelay, 0
    jne     reposition
    imul    ebx
    add     eax, g_cumulusSeed.lon.whole
    mov     g_cumulusOrigin.lon.whole, eax

reposition:
    PlaceCumulus

nextCloud:
    add     edi, SIZEOF LATLONALT
    add     esi, SIZEOF CloudSeedPair
    inc     cx
    cmp     cx, CUMULUS_COUNT
    jb      checkVisible
    mov     eax, CUMULUS_COUNT - 1

clearVisible:
    mov     g_cumulusVisible[eax * SIZEOF WORD], 0
    dec     eax
    jns     clearVisible
    cmp     g_gridDelay, 0
    je      done
    dec     g_gridDelay

done:
    ret
UpdateCumulusGrid ENDP

; Queue a drawing and a visibility test for each cloud selected by density.
; Clobbers EAX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x20937f66
DrawCumulus PROC
    RequireCumulus done

    ; Convert Q16 density to a cloud count with a 1/16-slot bias.
    movzx   ecx, [edi].GLOBAL.visual_cloud_cumulus.density
    imul    ecx, ecx, CUMULUS_COUNT
    add     ecx, DENSITY_ROUNDING
    shr     ecx, FRACTION_BITS
    or      ecx, ecx
    je      done
    xor     esi, esi

queueCloud:
    push    ecx
    push    esi
    mov     eax, g_cumulusScenery[esi].position
    CALL_MODULE graphics3d, Graphics3DLinkage, queueObject, eax, 0
    mov     eax, g_cumulusScenery[esi].drawing
    CALL_MODULE graphics3d, Graphics3DLinkage, queueObject, eax, 0
    pop     esi
    pop     ecx
    add     esi, SIZEOF CumulusScenery
    dec     ecx
    jne     queueCloud

done:
    ret
DrawCumulus ENDP
