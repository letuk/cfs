; View from inside of a cloud and at its edge.

; Test the textured layers or the untextured densities. Queue a cloud fill
; or wisps and report contact. BX and CX may carry distances in meters
; from the caller. Clobbers EAX, EBX, ECX, EDX, EDI and contact test registers.
; FUNCTION: MAIN 0x209370f3
UpdateCloudVisibility PROC
    mov     g_nearCloud.lower, 0
    mov     g_nearCloud.upper, 0
    test    g_skyCloudFlags, INSIDE_CUMULUS
    je      checkLayers
    and     g_skyCloudFlags, NOT INSIDE_CUMULUS
    mov     g_cloudColor, COLOR_CUMULUS_FILL
    jmp     checkThickness

checkLayers:
    mov     g_cloudColor, COLOR_WISP
    mov     g_cumulusFlags, INNER_CONTACT
    mov     edi, ImportTable.global.state

    ; Move the fill 16 meters north of the aircraft.
    mov     ax, [edi].GLOBAL.plane0time.lla.lat.fraction
    mov     cx, WORD PTR [edi].GLOBAL.plane0time.lla.lat.whole
    mov     dx, WORD PTR [edi].GLOBAL.plane0time.lla.lat.whole[2]
    add     cx, VIEW_OFFSET
    adc     dx, 0
    mov     g_cloudView.lat.fraction, ax
    mov     WORD PTR g_cloudView.lat.whole, cx
    mov     WORD PTR g_cloudView.lat.whole[2], dx
    mov     ax, [edi].GLOBAL.plane0time.lla.lon.fraction
    mov     g_cloudView.lon.fraction, ax
    mov     eax, [edi].GLOBAL.plane0time.lla.lon.whole
    mov     g_cloudView.lon.whole, eax
    mov     ax, [edi].GLOBAL.plane0time.lla.alt.fraction
    mov     g_cloudView.alt.fraction, ax
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    mov     g_cloudView.alt.whole, eax

    ; An untextured thin layer keeps the contact flags and skips the fill.
    test    [edi].GLOBAL.sky_textured, ALL_DWORD_BITS
    jne     checkNearLayers
    cmp     [edi].GLOBAL.inside_clouds, IN_LOWER_CLOUD
    jne     checkUpperDensity
    cmp     [edi].GLOBAL.visual_cloud_1.density, OVERCAST_DENSITY
    jae     checkThickness
    jmp     reportContact

checkUpperDensity:
    cmp     [edi].GLOBAL.inside_clouds, IN_UPPER_CLOUD
    jne     skipWisps
    cmp     [edi].GLOBAL.visual_cloud_2.density, OVERCAST_DENSITY
    jae     checkThickness
    jmp     reportContact

skipWisps:
    jmp     clearFlags

checkNearLayers:
    mov     edi, ImportTable.global.state

    ; Mark each active layer within 1500 meters. BX is positive below
    ; the base, zero inside and negative above the top.
    cmp     [edi].GLOBAL.cloud_thickness, 0
    je      checkUpper
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      checkUpper
    mov     edi, ImportTable.global.state
    mov     bx, WORD PTR [edi].GLOBAL.visual_time.lla.alt.whole
    mov     ax, WORD PTR g_lowerCloud.alt.whole
    cmp     bx, ax
    jle     belowLower
    add     ax, [edi].GLOBAL.visual_cloud_1.height
    cmp     bx, ax
    jae     aboveLower
    jmp     insideLower

aboveLower:
    sub     bx, ax
    neg     bx
    jmp     checkLowerRange

belowLower:
    sub     bx, ax
    neg     bx
    jmp     checkLowerRange

insideLower:
    xor     bx, bx

checkLowerRange:
    or      bx, bx
    je      nearLower
    cmp     bx, -NEAR_DISTANCE
    jle     checkUpper
    cmp     bx, NEAR_DISTANCE
    jge     checkUpper

nearLower:
    mov     g_nearCloud.lower, 1

checkUpper:
    test    [edi].GLOBAL.cloud_thickness, ALL_WORD_BITS
    je      testContact
    test    [edi].GLOBAL.visual_cloud_2.active, ALL_WORD_BITS
    je      testContact
    mov     edi, ImportTable.global.state
    mov     bx, WORD PTR [edi].GLOBAL.visual_time.lla.alt.whole
    mov     ax, WORD PTR g_upperCloud.alt.whole
    cmp     bx, ax
    jle     belowUpper
    add     ax, [edi].GLOBAL.visual_cloud_2.height
    cmp     bx, ax
    jae     aboveUpper
    jmp     insideUpper

aboveUpper:
    sub     bx, ax
    neg     bx
    jmp     checkUpperRange

belowUpper:
    sub     bx, ax
    neg     bx
    jmp     checkUpperRange

insideUpper:
    xor     bx, bx

checkUpperRange:
    or      bx, bx
    je      nearUpper
    cmp     bx, -NEAR_DISTANCE
    jle     testContact
    cmp     bx, NEAR_DISTANCE
    jge     testContact

nearUpper:
    mov     g_nearCloud.upper, 1

testContact:
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      clearFlags

    ; Test the lower texture first. Only test the upper one on a miss.
    mov     ax, LOWER_LAYER
    call    TestCloudContact
    or      ax, ax
    jne     checkThickness
    cmp     [edi].GLOBAL.visual_cloud_2.active, 0
    je      testRemainingDistance
    push    bx
    mov     ax, UPPER_LAYER
    call    TestCloudContact
    pop     cx
    or      ax, ax
    je      testLastDistance

checkThickness:
    cmp     [edi].GLOBAL.cloud_thickness, 0
    je      testLastDistance
    call    DrawInsideCloud
    jmp     done

testLastDistance:
    ; Without thickness, contact reaches this test with leftover registers.
    ; Lower texture hit: BX is the height offset, CX the sampled cell.
    ; Dense untextured layer: BX is half the upper height from WINDOW.DLL,
    ; CX is the low word of the latitude plus 16 meters. Cumulus leaves
    ; the same BX and usually CX = 0 after DrawCumulus.
    CheckWispDistance tryPrevious

tryPrevious:
    mov     bx, cx

testRemainingDistance:
    CheckWispDistance outsideRange

outsideRange:
    jmp     clearFlags

checkDenseAbove:
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.cloud_thickness, 0
    jne     thickDenseLimit

    ; The dense band spans half the wisp range.
    cmp     bx, FLAT_DENSE_GAP

denseAboveLimit:
    ja      faintWisps
    jmp     denseWisps

thickDenseLimit:
    cmp     bx, THICK_DENSE_GAP
    jmp     denseAboveLimit

checkDenseBelow:
    cmp     bx, BELOW_DENSE_GAP
    ja      faintWisps
    jmp     denseWisps

faintWisps:
    ; Faint wisps appear only on a flash. Dense wisps change color.
    SampleFlicker
    je      clearFlags
    jmp     showWisps

denseWisps:
    SampleFlicker
    je      showWisps
    mov     g_fillColor.value, COLOR_WISP

showWisps:
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.cloud_whisping, ALL_WORD_BITS
    je      clearFlags
    call    DrawCloudWisps
    jmp     done

clearFlags:
    mov     g_cumulusFlags, 0

reportContact:
    call    UpdateCloudContact

done:
    mov     g_skyCloudFlags, 0
    ret
UpdateCloudVisibility ENDP

; Fill the view and mark full cloud contact. Clobbers EAX, EBX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x20937422
DrawInsideCloud PROC
    mov     edi, ImportTable.global.state
    mov     g_nearCloud.lower, 0
    mov     g_nearCloud.upper, 0
    mov     g_cumulusFlags, FULL_CONTACT
    mov     ax, g_cloudColor
    mov     g_fillColor.value, ax
    test    [edi].GLOBAL.g2d_flags, FIXED_PALETTE
    je      drawFill
    mov     BYTE PTR g_fillColor.value[1], COLOR_FAINT_WISP SHR 8

drawFill:
    call    DrawCloudWisps
    ret
DrawInsideCloud ENDP

; Apply the strobe flash and queue the fill before updating contact.
; Clobbers EAX, EBX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x20937468
DrawCloudWisps PROC
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.brightness, FLASH_LIMIT
    ja      queueWisps
    cmp     [edi].GLOBAL.strobe_flash, 0
    je      queueWisps
    mov     BYTE PTR g_fillColor.value, COLOR_WISP AND 0ffh

queueWisps:
    CALL_MODULE graphics3d, Graphics3DLinkage, queueObject, OFFSET g_insideCloudScenery, 0
    call    UpdateCloudContact
    ret
DrawCloudWisps ENDP
