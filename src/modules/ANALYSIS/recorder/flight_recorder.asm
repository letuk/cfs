; Flight recording and course display share one retail object. The three event
; handlers run on the sampling, crash and scenery chains respectively.

INCLUDE module\common.inc

FlightSample STRUCT
    status DB 0
    padding DB 3 DUP (0)
    position LATLONALT <>
FlightSample ENDS

SAMPLE_CAPACITY EQU 1000
SAMPLE_BYTES EQU SAMPLE_CAPACITY * SIZEOF FlightSample
HEAP_RETRY EQU 1 ; Host allocation policy with retry on failure
SAMPLE_AIRBORNE EQU 81h
GROUND_BIT EQU 2
ANALYSIS_OFF EQU 0
ANALYSIS_LANDING EQU 1
ANALYSIS_COURSE EQU 2
ANALYSIS_MANEUVER EQU 3
SYSMODE_ANALYSIS EQU 200h

CHAIN_SAMPLE EQU 5
CHAIN_CRASH EQU 12
CHAIN_SCENERY EQU 14
CRASH_EVENT EQU 1002bh
LAST_CRASH_STEP EQU 4
LANDING_TICKS EQU 2 ; Reload value, so the next sample is three ticks away.
ARM_HEIGHT EQU 34 ; Whole meters above ground
START_HEIGHT EQU 30
START_FRACTION EQU 7ae5h ; 16-bit fraction of a meter
HEIGHT_LIMIT EQU 0ffh ; Redundant upper limit on the whole meters
MAX_LANDING_SPEED EQU 0c7fh ; Raw true airspeed

; Scenery commands use packed words. The origin carries three 48-bit
; coordinates without the padding words in LATLONALT. The precise
; meanings of the format word and scale are unknown.
PathOrigin STRUCT 1
    opcode DW ?
    formatCode DW ?
    reserved DW 3 DUP (?)
    scaleFactor DD ?
    latFraction DW ?
    latWhole DD ?
    lonFraction DW ?
    lonWhole DD ?
    altFraction DW ?
    altWhole DD ?
PathOrigin ENDS

PathVertex STRUCT
    opcode DW ?
    vertexId DW ?
    coordinates DW 3 DUP (?)
PathVertex ENDS

PathStyle STRUCT
    opcode DW ?
    colorCode DW ?
PathStyle ENDS

PathSegment STRUCT
    opcode DW ?
    vertexId DW ?
PathSegment ENDS

PATH_BYTES EQU 59e4h
PATH_BEGIN EQU 76h
PATH_STYLE EQU 51h
PATH_COLOR EQU 0f00fh
PATH_ORIGIN EQU 2fh
ORIGIN_FORMAT EQU 2eh
ORIGIN_SCALE EQU 200h
PATH_VERTEX EQU 0eh
PATH_MOVE EQU 0fh
PATH_LINE EQU 10h
PATH_END EQU 0

; The recorder itself lives for the module lifetime. The other two handlers
; are installed lazily and their flags track registration across mode changes.
InstallHandler MACRO chain, handler, active
    CALL_MODULE events, EventLinkage, addHandler, chain, OFFSET handler
    IFNB <active>
        mov     active, 1
    ENDIF
ENDM

RemoveHandler MACRO chain, handler, active
    LOCAL done
    IFNB <active>
        cmp     active, 0
        je      done
    ENDIF
    CALL_MODULE events, EventLinkage, removeHandler, chain, OFFSET handler
    IFNB <active>
        mov     active, 0
done:
    ENDIF
ENDM

.data

PUBLIC g_crashed, g_clearRequested, g_emptySample, g_sampleCount, g_currentSample
PUBLIC g_samples, g_crashHandlerActive, g_courseHandlerActive, g_coursePath, g_unusedSample
PUBLIC g_ticksToSample, g_sampleInterval, g_landingPhase, g_courseIntervals, g_courseDepths

; GLOBAL: ANALYSIS 0x20694000
g_crashed DD 0

; GLOBAL: ANALYSIS 0x20694004
g_clearRequested DD 0

; Scratch space for compaction, cleared together with the history.
; GLOBAL: ANALYSIS 0x20694008
g_emptySample FlightSample <>

; GLOBAL: ANALYSIS 0x20694024
g_sampleCount DD 0

; GLOBAL: ANALYSIS 0x20694028
g_currentSample FlightSample <>

; Heap array of SAMPLE_CAPACITY records.
; GLOBAL: ANALYSIS 0x20694044
g_samples DD 0

; GLOBAL: ANALYSIS 0x20694048
g_crashHandlerActive DD 0

; GLOBAL: ANALYSIS 0x2069404c
g_courseHandlerActive DD 0

; Heap buffer for the scenery command stream, allocated on first draw.
; GLOBAL: ANALYSIS 0x20694050
g_coursePath DD 0

; GLOBAL: ANALYSIS 0x20694054
g_unusedSample FlightSample <>

; GLOBAL: ANALYSIS 0x20694070
g_ticksToSample DB 0

; GLOBAL: ANALYSIS 0x20694071
g_sampleInterval DB 1

; GLOBAL: ANALYSIS 0x20694072
g_landingPhase DB 0

; Reload values at six Hz give intervals of one, two and a half, and five seconds.
; GLOBAL: ANALYSIS 0x20694073
g_courseIntervals DB 5, 14, 29

; Maximum number of points, stored without DWORD alignment.
; GLOBAL: ANALYSIS 0x20694076
g_courseDepths DD 50, 250, 500

.code

; Allocate the history and start the six Hz clock. No register result.
; FUNCTION: ANALYSIS 0x20691020
ModuleInit PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    CALL_API memory_alloc, HEAP_RETRY, SAMPLE_BYTES, OFFSET g_samples, 0
    call    ClearSamples
    InstallHandler CHAIN_SAMPLE, RecordFlight
    ret
ModuleInit ENDP

; Stop callbacks before releasing their buffers. No register result.
; FUNCTION: ANALYSIS 0x2069108e
ModuleDeinit PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    RemoveHandler CHAIN_SAMPLE, RecordFlight
    RemoveHandler CHAIN_CRASH, HandleCrash, g_crashHandlerActive
    RemoveHandler CHAIN_SCENERY, DrawCoursePath, g_courseHandlerActive

    cmp     g_coursePath, 0
    je      releaseSamples
    CALL_API memory_free, OFFSET g_coursePath

releaseSamples:
    cmp     g_samples, 0
    je      resetMode
    CALL_API memory_free, OFFSET g_samples

resetMode:
    and     [edi].GLOBAL.sysmode_bitmap, NOT SYSMODE_ANALYSIS
    mov     [edi].GLOBAL.analysis_mode, ANALYSIS_OFF
    ret
ModuleDeinit ENDP

; Reserved linkage slot. No inputs or results.
; FUNCTION: ANALYSIS 0x206911b2
Unused18 PROC USES ebx esi edi
    ret
Unused18 ENDP

; The accessors accept any allocated slot, even beyond the recorded count.
; Stack arguments give the index and destination. No register result.
; FUNCTION: ANALYSIS 0x206911b9
GetSample PROC USES ebx esi edi eax edx, sampleIndex:DWORD, destination:DWORD
    cmp     sampleIndex, SAMPLE_CAPACITY
    jae     done
    push    SIZEOF FlightSample
    push    0
    push    destination
    push    sampleIndex
    call    CopySampleField
done:
    ret
GetSample ENDP

; Copy only the position, including the fixed-point padding words.
; FUNCTION: ANALYSIS 0x206911e2
GetSamplePosition PROC USES ebx esi edi, sampleIndex:DWORD, destination:DWORD
    cmp     sampleIndex, SAMPLE_CAPACITY
    jae     done
    push    SIZEOF LATLONALT
    push    FlightSample.position
    push    destination
    push    sampleIndex
    call    CopySampleField
done:
    ret
GetSamplePosition ENDP

; Copy the status byte alone.
; FUNCTION: ANALYSIS 0x20691207
GetSampleStatus PROC USES ebx esi edi, sampleIndex:DWORD, destination:DWORD
    cmp     sampleIndex, SAMPLE_CAPACITY
    jae     done
    push    SIZEOF BYTE
    push    FlightSample.status
    push    destination
    push    sampleIndex
    call    CopySampleField
done:
    ret
GetSampleStatus ENDP

; Replace a slot without changing the count. No register result.
; FUNCTION: ANALYSIS 0x2069122c
SetSample PROC USES ebx esi edi, sampleIndex:DWORD, source:DWORD
    cmp     sampleIndex, SAMPLE_CAPACITY
    jae     done
    push    source
    push    sampleIndex
    call    StoreSample
done:
    ret
SetSample ENDP

; Returns the recorded count in EAX.
; FUNCTION: ANALYSIS 0x2069124d
GetSampleCount PROC USES ebx esi edi
    mov     eax, g_sampleCount
    ret
GetSampleCount ENDP

; The full capacity is excluded. No register result.
; FUNCTION: ANALYSIS 0x20691259
SetSampleCount PROC USES ebx esi edi eax, count:DWORD
    mov     eax, count
    cmp     eax, SAMPLE_CAPACITY
    jae     done
    mov     g_sampleCount, eax
done:
    ret
SetSampleCount ENDP

; Latch a crash for the next maneuver sample. The data argument points to
; the tested DWORD. EAX is incidental and CHAIN ignores it.
; FUNCTION: ANALYSIS 0x20691277
HandleCrash PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_MANEUVER
    jne     done
    mov     eax, eventData
    cmp     DWORD PTR [eax], 0
    jne     done
    cmp     eventValue, CRASH_EVENT
    jne     done
    mov     g_crashed, 1
done:
    ret
HandleCrash ENDP

; Six Hz event. EAX returns the event data, ignored by CHAIN.
; FUNCTION: ANALYSIS 0x206912ae
RecordFlight PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    mov     edi, ImportTable.global.state
    cmp     g_clearRequested, 0
    jne     clearHistory
    cmp     [edi].GLOBAL.analysis_course_clear, 0
    je      checkMode
clearHistory:
    call    ClearSamples

checkMode:
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_OFF
    je      done

    ; The first four crash steps can finish an analysis even while paused.
    cmp     [edi].GLOBAL.crash_seq, 0
    je      checkPause
    cmp     [edi].GLOBAL.crash_seq, LAST_CRASH_STEP
    ja      checkPause
    cmp     g_sampleCount, 0
    je      done
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_MANEUVER
    je      finishManeuver
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_LANDING
    je      finishLanding

checkPause:
    cmp     [edi].GLOBAL.pause_flag, 0
    jne     done
    mov     eax, [edi].GLOBAL.analysis_mode
    cmp     eax, ANALYSIS_LANDING
    je      checkApproach
    cmp     eax, ANALYSIS_MANEUVER
    jb      checkCourse
    je      watchCrashes
    jmp     tick

watchCrashes:
    cmp     g_crashHandlerActive, 0
    jne     tick
    InstallHandler CHAIN_CRASH, HandleCrash, g_crashHandlerActive
    jmp     tick

checkCourse:
    cmp     [edi].GLOBAL.analysis_course_display, 0
    je      checkRecording
    cmp     g_courseHandlerActive, 0
    jne     checkRecording
    InstallHandler CHAIN_SCENERY, DrawCoursePath, g_courseHandlerActive
checkRecording:
    cmp     [edi].GLOBAL.analysis_course_record, 0
    je      done
    jmp     tick

checkApproach:
    cmp     [edi].GLOBAL.fs_clamp, 0
    jne     done
    ; Subtract the 24.8 ground altitude from the 32.16 aircraft altitude.
    ; SAR replaces the borrow from SUB with bit 7 of the ground altitude.
    mov     edx, [edi].GLOBAL.planePosition.alt.whole
    mov     ax, [edi].GLOBAL.planePosition.alt.fraction
    mov     ebx, [edi].GLOBAL.ground_alt
    sub     ah, bl
    sar     ebx, 8
    sbb     edx, ebx

    ; Arm above the threshold, then wait for the descent into the landing window.
    cmp     g_landingPhase, 1
    ja      tick
    je      checkDescent
    cmp     edx, ARM_HEIGHT
    jb      done
    inc     g_landingPhase
checkDescent:
    cmp     edx, HEIGHT_LIMIT
    ja      done
    cmp     edx, START_HEIGHT
    ja      done
    jb      startLanding
    cmp     ax, START_FRACTION
    ja      done
startLanding:
    inc     g_landingPhase
    call    ClearSamples

tick:
    ; The signed countdown fires on underflow. Clearing the history leaves
    ; both the countdown and the maneuver interval intact.
    dec     g_ticksToSample
    jns     done
    mov     al, LANDING_TICKS
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_COURSE
    jb      sample
    je      courseInterval
    mov     al, g_sampleInterval
    jmp     sample
courseInterval:
    mov     ebx, [edi].GLOBAL.analysis_course_resolution
    mov     al, g_courseIntervals[ebx]
sample:
    mov     g_ticksToSample, al
    call    AddSample

    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_COURSE
    je      done
    jb      checkTouchdown
    cmp     g_crashed, 0
    jne     finishManeuver
    mov     al, [edi].GLOBAL.crash_seq
    or      al, al
    je      done
    cmp     al, LAST_CRASH_STEP
    ja      done

finishManeuver:
    mov     g_crashed, 0
    RemoveHandler CHAIN_CRASH, HandleCrash, g_crashHandlerActive
    call    ShowCourseAnalysis
    jmp     stopAnalysis

checkTouchdown:
    cmp     [edi].GLOBAL.airspeed_true, MAX_LANDING_SPEED
    ja      done
    cmp     [edi].GLOBAL.sim_on_ground, 0
    je      done
finishLanding:
    mov     g_landingPhase, 0
    call    ShowLandingAnalysis
    call    ClearSamples

stopAnalysis:
    mov     [edi].GLOBAL.analysis_mode, ANALYSIS_OFF
    and     [edi].GLOBAL.sysmode_bitmap, NOT SYSMODE_ANALYSIS
    call    ClearSamples
done:
    mov     eax, eventValue
    mov     eax, eventData
    ret
RecordFlight ENDP

; Append only when the position changes. Clobbers EAX, EBX, ECX and EDX.
; FUNCTION: ANALYSIS 0x2069153b
AddSample PROC USES edi esi
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.planePosition
    lea     edi, g_currentSample.position
    ; Retail sets CX alone. In flat mode CMPSW consumes the full ECX.
    mov     cx, SIZEOF LATLONALT / 2
    repe    cmpsw
    je      done

    mov     edi, ImportTable.global.state
    CALL_API memory_copy, OFFSET g_currentSample.position, ADDR [edi].GLOBAL.planePosition, \
        SIZEOF LATLONALT
    mov     al, SAMPLE_AIRBORNE
    cmp     [edi].GLOBAL.sim_on_ground, 0
    je      saveSample
    or      al, GROUND_BIT
saveSample:
    mov     g_currentSample.status, al
    push    OFFSET g_currentSample
    push    g_sampleCount
    call    StoreSample
    inc     g_sampleCount
    cmp     g_sampleCount, SAMPLE_CAPACITY
    jb      done
    call    ThinSamples
done:
    ret
AddSample ENDP

; Intended to keep slots 0, 2, ... 998. EBX walks the old history.
; ECX holds the destination and final count, but the host copies can
; overwrite it. The interval rotates at 128.
; FUNCTION: ANALYSIS 0x206915cd
ThinSamples PROC
    mov     ebx, 2
    mov     ecx, 1
keepSample:
    push    SIZEOF FlightSample
    push    0
    push    OFFSET g_emptySample
    push    ebx
    call    CopySampleField
    push    OFFSET g_emptySample
    push    ecx
    call    StoreSample
    add     ebx, 2
    inc     ecx
    cmp     ebx, SAMPLE_CAPACITY
    jb      keepSample

    mov     g_sampleCount, ecx
    rol     g_sampleInterval, 1
    ret
ThinSamples ENDP

; Scenery event. Draw the history even when course recording is suspended.
; EAX returns the event data, ignored by CHAIN.
; FUNCTION: ANALYSIS 0x2069160a
DrawCoursePath PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.analysis_course_display, 0
    je      done
    cmp     [edi].GLOBAL.analysis_mode, ANALYSIS_COURSE
    jne     done
    call    BuildCoursePath
    CALL_MODULE graphics3D, Graphics3DLinkage, drawScenery, g_coursePath
done:
    mov     eax, eventValue
    mov     eax, eventData
    ret
DrawCoursePath ENDP

; Rebuild the command stream from newest to oldest. EDX is the cursor,
; preserved on return. EAX and EDI are scratch registers.
; FUNCTION: ANALYSIS 0x20691662
BuildCoursePath PROC USES edx
    LOCAL remaining:DWORD, sampleIndex:DWORD, vertexId:DWORD

    cmp     g_coursePath, 0
    jne     beginPath
    CALL_API memory_alloc, HEAP_RETRY, PATH_BYTES, OFFSET g_coursePath, 0
    CALL_API memory_set, g_coursePath, 0, PATH_BYTES

beginPath:
    mov     edx, g_coursePath
    mov     WORD PTR [edx], PATH_BEGIN
    add     edx, SIZEOF WORD
    mov     eax, g_sampleCount
    mov     sampleIndex, eax
    cmp     sampleIndex, 2
    jb      endPath

    dec     sampleIndex
    mov     vertexId, 0
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.analysis_course_depth
    mov     eax, g_courseDepths[eax * SIZEOF DWORD]
    mov     remaining, eax

    ; The first point sets the pen position and consumes one depth slot.
    mov     [edx].PathStyle.opcode, PATH_STYLE
    mov     [edx].PathStyle.colorCode, PATH_COLOR
    add     edx, SIZEOF PathStyle
    push    edx
    push    sampleIndex
    push    vertexId
    call    AddPathPoint
    mov     edx, eax
    mov     [edx].PathSegment.opcode, PATH_MOVE
    mov     eax, vertexId
    mov     [edx].PathSegment.vertexId, ax
    add     edx, SIZEOF PathSegment
    jmp     nextPoint

drawLine:
    ; Alternate between two vertex slots. The largest depth gives 499 lines.
    xor     vertexId, 1
    push    edx
    push    sampleIndex
    push    vertexId
    call    AddPathPoint
    mov     edx, eax
    mov     [edx].PathSegment.opcode, PATH_LINE
    mov     eax, vertexId
    mov     [edx].PathSegment.vertexId, ax
    add     edx, SIZEOF PathSegment
nextPoint:
    dec     sampleIndex
    js      endPath
    dec     remaining
    jne     drawLine

endPath:
    mov     WORD PTR [edx], PATH_END
    ret
BuildCoursePath ENDP

; Stack arguments select the vertex, sample and write cursor. Each point
; defines its own origin and a vertex at zero offset. EAX returns the cursor.
; FUNCTION: ANALYSIS 0x20691773
AddPathPoint PROC USES ecx edx, slot:DWORD, sampleIndex:DWORD, cursor:DWORD
    LOCAL location:LATLONALT

    lea     eax, location
    push    eax
    push    sampleIndex
    call    GetSamplePosition

    mov     edx, cursor
    mov     [edx].PathOrigin.opcode, PATH_ORIGIN
    mov     [edx].PathOrigin.formatCode, ORIGIN_FORMAT
    mov     [edx].PathOrigin.reserved[0], 0
    mov     [edx].PathOrigin.reserved[2], 0
    mov     [edx].PathOrigin.reserved[4], 0
    mov     [edx].PathOrigin.scaleFactor, ORIGIN_SCALE

    mov     ax, location.lat.fraction
    mov     [edx].PathOrigin.latFraction, ax
    mov     eax, location.lat.whole
    mov     [edx].PathOrigin.latWhole, eax
    mov     ax, location.lon.fraction
    mov     [edx].PathOrigin.lonFraction, ax
    mov     eax, location.lon.whole
    mov     [edx].PathOrigin.lonWhole, eax
    mov     ax, location.alt.fraction
    mov     [edx].PathOrigin.altFraction, ax
    mov     eax, location.alt.whole
    mov     [edx].PathOrigin.altWhole, eax
    add     edx, SIZEOF PathOrigin

    mov     [edx].PathVertex.opcode, PATH_VERTEX
    mov     eax, slot
    mov     [edx].PathVertex.vertexId, ax
    mov     [edx].PathVertex.coordinates[0], 0
    mov     [edx].PathVertex.coordinates[2], 0
    mov     [edx].PathVertex.coordinates[4], 0
    add     edx, SIZEOF PathVertex
    mov     eax, edx
    ret
AddPathPoint ENDP

; Consume the clear requests and erase the history. The last position
; remains available for duplicate detection. EDI returns the shared state.
; FUNCTION: ANALYSIS 0x20691804
ClearSamples PROC
    mov     edi, ImportTable.global.state
    CALL_API memory_set, OFFSET g_emptySample, 0, SIZEOF FlightSample
    CALL_API memory_set, g_samples, 0, SAMPLE_BYTES
    mov     [edi].GLOBAL.analysis_course_clear, 0
    mov     g_clearRequested, 0
    mov     g_sampleCount, 0
    ret
ClearSamples ENDP

; Caller supplies a valid slot and byte range. Preserve EAX and EDX,
; with no register result. ThinSamples also relies on the host preserving ECX.
; FUNCTION: ANALYSIS 0x20691889
CopySampleField PROC USES eax edx, sampleIndex:DWORD, destination:DWORD, fieldOffset:DWORD, byteCount:DWORD
    mov     eax, SIZEOF FlightSample
    mul     sampleIndex
    add     eax, g_samples
    add     eax, fieldOffset
    CALL_API memory_copy, destination, eax, byteCount
    ret
CopySampleField ENDP

; Store one complete record at the caller's index. No register result.
; FUNCTION: ANALYSIS 0x206918d1
StoreSample PROC USES eax edx, sampleIndex:DWORD, source:DWORD
    mov     eax, SIZEOF FlightSample
    mul     sampleIndex
    add     eax, g_samples
    CALL_API memory_copy, eax, source, SIZEOF FlightSample
    ret
StoreSample ENDP

END
