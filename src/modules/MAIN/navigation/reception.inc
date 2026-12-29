; Range of the VOR stations.

; Test reception between two range limits in meters. Each line uses a reference height,
; a Q16 slope and a base range. Height is above the station. Write 0 or 1 to received.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x2094544a
TestReception PROC USES ebx esi edi, \
    nearHeight:DWORD, nearSlope:DWORD, nearBase:DWORD, farHeight:DWORD, farSlope:DWORD, farBase:DWORD, \
    distance:DWORD, height:DWORD, received:DWORD
    LOCAL nearLimit:DWORD
    LOCAL farLimit:DWORD
    LOCAL strength:WORD
    LOCAL unusedWord:WORD

    mov     edi, ImportTable.global.state
    mov     ebx, received
    mov     BYTE PTR [ebx], 1

    ; Compute the near limit. A station inside it is always received.
    mov     eax, height
    sub     eax, nearHeight
    mov     ebx, nearSlope
    imul    ebx
    shl     edx, Q16_BITS
    shr     eax, Q16_BITS
    mov     dx, ax
    add     edx, nearBase
    cmp     edx, distance
    jge     done

    ; The far line may have a different reference height.
    mov     nearLimit, edx
    mov     eax, height
    sub     eax, farHeight
    mov     ebx, farSlope
    imul    ebx
    shl     edx, Q16_BITS
    shr     eax, Q16_BITS
    mov     dx, ax
    add     edx, farBase
    mov     farLimit, edx
    xor     edx, edx

    ; Divide the interval into 256 steps. A zero step leaves the signal intact.
    ; Beyond the far limit the unsigned difference wraps. Only AX survives.
    mov     eax, farLimit
    sub     eax, distance
    mov     ebx, farLimit
    sub     ebx, nearLimit
    shr     ebx, BYTE_BITS
    je      done
    div     ebx
    mov     strength, ax

    ; Bias the random byte by one sixteenth of the strength.
    ; A negative result or a result at most equal to the signed strength keeps reception.
    CALL_MODULE utilities, UtilityLinkage, random
    shr     ax, BYTE_BITS
    mov     dx, strength
    shr     dx, NOISE_BIAS_BITS
    sub     ax, dx
    js      done
    cmp     ax, strength
    jle     done
    mov     ebx, received
    mov     BYTE PTR [ebx], 0

done:
    ret
TestReception ENDP

; Check the service volume by published range in nautical miles, slant distance in meters
; and height above the station in meters. Clear the signal strength on loss.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x209454f7
CheckVorReception PROC USES ebx esi edi, distance:DWORD, station:DWORD, height:DWORD
    LOCAL received:BYTE
    LOCAL unusedBytes[3]:BYTE

    ; At low altitude all stations use the same height-dependent limits.
    cmp     height, LOW_HEIGHT
    jle     lowAltitude
    mov     ebx, station
    cmp     [ebx].VorInfo.rangeMiles, 0
    je      done
    cmp     [ebx].VorInfo.rangeMiles, SHORT_RANGE_MILES
    jbe     shortRange
    cmp     [ebx].VorInfo.rangeMiles, HIGH_RANGE_MILES
    jb      mediumRange

    ; High-range stations have three height bands above the common low band.
    cmp     height, HIGH_BAND_HEIGHT
    jg      highAboveBand
    cmp     distance, HIGH_MIN_RANGE
    jle     done
    TestVolume LOW_HEIGHT, HIGH_LOWER_NEAR_SLOPE, HIGH_MIN_RANGE, \
               FAR_REFERENCE_HEIGHT, HIGH_LOWER_FAR_SLOPE, HIGH_LOWER_FAR_BASE
    jmp     checkSignal

highAboveBand:
    cmp     height, HIGH_CEILING
    jg      highAboveCeiling
    cmp     distance, HIGH_UPPER_MIN_RANGE
    jle     done
    TestVolume HIGH_BAND_HEIGHT, HIGH_MIDDLE_NEAR_SLOPE, HIGH_MIDDLE_NEAR_BASE, \
               HIGH_BAND_HEIGHT, HIGH_MIDDLE_FAR_SLOPE, HIGH_MIDDLE_FAR_BASE
    jmp     checkSignal

highAboveCeiling:
    cmp     distance, HIGH_UPPER_MIN_RANGE
    jle     done
    TestVolume HIGH_CEILING, HIGH_UPPER_NEAR_SLOPE, HIGH_UPPER_NEAR_BASE, \
               HIGH_CEILING, HIGH_UPPER_FAR_SLOPE, HIGH_UPPER_FAR_BASE
    jmp     checkSignal

mediumRange:
    cmp     height, MEDIUM_BAND_HEIGHT
    jg      mediumAboveBand

    ; Retail compares the station address with the minimum distance here and for short range.
    ; The near line in TestReception handles the close stations.
    cmp     ebx, MEDIUM_MIN_RANGE
    jle     done
    TestVolume LOW_HEIGHT, MEDIUM_LOWER_NEAR_SLOPE, MEDIUM_MIN_RANGE, \
               FAR_REFERENCE_HEIGHT, MEDIUM_LOWER_FAR_SLOPE, MEDIUM_MIN_RANGE
    jmp     checkSignal

mediumAboveBand:
    TestVolume MEDIUM_BAND_HEIGHT, MEDIUM_UPPER_NEAR_SLOPE, MEDIUM_UPPER_NEAR_BASE, \
               MEDIUM_BAND_HEIGHT, MEDIUM_UPPER_FAR_SLOPE, MEDIUM_UPPER_FAR_BASE
    jmp     checkSignal

shortRange:
    cmp     height, SHORT_BAND_HEIGHT
    jg      shortAboveBand
    ; This test also uses the station address instead of the distance.
    cmp     ebx, SHORT_MIN_RANGE
    jle     done
    TestVolume LOW_HEIGHT, SHORT_LOWER_NEAR_SLOPE, SHORT_MIN_RANGE, \
               FAR_REFERENCE_HEIGHT, SHORT_LOWER_FAR_SLOPE, SHORT_MIN_RANGE
    jmp     checkSignal

shortAboveBand:
    TestVolume SHORT_BAND_HEIGHT, SHORT_UPPER_NEAR_SLOPE, MEDIUM_MIN_RANGE, \
               SHORT_BAND_HEIGHT, SHORT_UPPER_FAR_SLOPE, HIGH_MIN_RANGE
    jmp     checkSignal

lowAltitude:
    mov     ebx, distance
    cmp     ebx, LOW_MIN_RANGE
    jle     done
    TestVolume 0, LOW_NEAR_SLOPE, 0, \
               0, LOW_FAR_SLOPE, 0

checkSignal:
    cmp     received, 0
    jne     done
    mov     ebx, station
    mov     [ebx].VorInfo.signalStrength, 0

done:
    ret
CheckVorReception ENDP
