; Functions for other modules, and the separate DME transmitter.

; Write the signed BAM16 deviation for receiver 1 or 2. Return zero in EAX on success.
; An invalid receiver returns -1 and leaves the destination intact.
; FUNCTION: MAIN 0x209459da
GetNavDeviation PROC USES ebx esi edi, receiver:DWORD, deviationOut:DWORD
    cmp     receiver, NAV1_RECEIVER
    jne     checkNav2
    mov     ebx, deviationOut
    mov     ax, g_nav1Deviation
    mov     [ebx], ax
    jmp     success

checkNav2:
    cmp     receiver, NAV2_RECEIVER
    jne     invalidReceiver
    mov     ebx, deviationOut
    mov     ax, g_nav2Deviation
    mov     [ebx], ax
    jmp     success

invalidReceiver:
    mov     eax, -1
    jmp     done

success:
    mov     eax, 0

done:
    ret
GetNavDeviation ENDP

; Look up a VOR at the BCD frequency and LATLONALT position without retuning NAV.
; Return zero in EAX or clear the result and return -1. Clobbers ECX and EDX.
; FUNCTION: MAIN 0x20945a1b
FindVorStation PROC USES ebx esi edi, frequency:DWORD, position:DWORD, infoOut:DWORD
    LOCAL stationRecord[STATION_BUFFER_SIZE]:BYTE

    ALIGN_STACK
    lea     eax, stationRecord
    push    eax
    push    position
    PushWordSlot WORD PTR frequency
    CALL_LINK facilities, FacilityLinkage, findVorStation
    RESTORE_STACK
    or      eax, eax
    je      clearResult

    ; The query table ends at the glide slope. The DME fields stay zero.
    UnpackStation ADDR stationRecord, g_foundVorFields
    CALL_API memory_copy, infoOut, OFFSET g_foundVor, SIZEOF VorInfo
    mov     eax, 0
    jmp     done

clearResult:
    CALL_API memory_set, infoOut, 0, SIZEOF VorInfo
    mov     eax, -1

done:
    ret
FindVorStation ENDP

; Look up an NDB at the BCD frequency and extension for the LATLONALT position.
; Return zero in EAX or clear the result and return -1. Clobbers ECX and EDX.
; FUNCTION: MAIN 0x20945aff
FindNdbStation PROC USES ebx esi edi, frequency:DWORD, extension:DWORD, position:DWORD, infoOut:DWORD
    LOCAL stationRecord[STATION_BUFFER_SIZE]:BYTE

    ; Only the low byte of the packed extension is significant.
    mov     cx, WORD PTR extension
    PackAdfExtension
    ALIGN_STACK
    lea     eax, stationRecord
    push    eax
    push    position
    mov     al, cl
    push    eax
    PushWordSlot WORD PTR frequency
    CALL_LINK facilities, FacilityLinkage, findNdbStation
    RESTORE_STACK
    or      eax, eax
    je      clearResult
    UnpackStation ADDR stationRecord, g_foundNdbFields
    CALL_API memory_copy, infoOut, OFFSET g_foundNdb, SIZEOF AdfInfo
    mov     eax, 0
    jmp     done

clearResult:
    CALL_API memory_set, infoOut, 0, SIZEOF AdfInfo
    mov     eax, -1

done:
    ret
FindNdbStation ENDP

; Measure the slant distance in meters to a separate DME transmitter if AX bit 0 is set.
; ECX points to the packed position and EDI to GLOBAL. Clobbers EAX, EBX, ECX, EDX.
; With the bit clear the last station distance remains in use.
; FUNCTION: MAIN 0x20945bf2
UpdateDmeDistance PROC
    LOCAL delta:StationOffset

    test    ax, DME_SEPARATE_POSITION
    je      done
    ExpandPosition ecx, OFFSET g_dmePosition
    lea     ebx, g_dmePosition
    lea     ecx, [edi].GLOBAL.plane0time.lla
    lea     eax, delta
    MeasureOffset eax
    mov     g_stationDistance, eax

done:
    ret
UpdateDmeDistance ENDP
