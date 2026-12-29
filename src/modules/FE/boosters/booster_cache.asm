; Performance boosters. This is an object of its own in retail.

INCLUDE module\common.inc

PUBLIC g_boosters, g_boostersSize, g_currentBooster, g_boosterIndex, g_boosterCount
PUBLIC g_boosterCachePath, g_boosterInfoPath, g_shortSourcePath, g_boosterInfoFile
PUBLIC g_boosterInfoName, g_boosterName, g_boosterPosition, g_boosterTitleOffset
PUBLIC g_boosterTitle, g_boosterInfoByte, g_boosterBytesRead, g_boosterMessageShown

.data
; Base of the packed BoosterEntry array.
; GLOBAL: FE 0x20741880
g_boosters DD 0
; Size of the list in bytes.
; GLOBAL: FE 0x20741884
g_boostersSize DD 0
; Cached entry and its index. The index is also the insertion slot while loading.
; GLOBAL: FE 0x20741888
g_currentBooster DD 0
; GLOBAL: FE 0x2074188c
g_boosterIndex DD 0
; -1 while the list is loading.
; GLOBAL: FE 0x20741890
g_boosterCount DD -1
; Full path of the booster file in the cache directory.
; GLOBAL: FE 0x20741894
g_boosterCachePath DB 256 DUP (0)
; Scratch path for BSTINFO in either directory.
; GLOBAL: FE 0x20741994
g_boosterInfoPath DB 256 DUP (0)
; GLOBAL: FE 0x20741a94
g_shortSourcePath DB 256 DUP (0)
; GLOBAL: FE 0x20741b94
g_boosterInfoFile DD 0
; GLOBAL: FE 0x20741b98
g_boosterInfoName DB 'bstinfo', 0
; GLOBAL: FE 0x20741ba0
g_boosterName DB 'booster', 0
; GLOBAL: FE 0x20741ba8
g_boosterPosition MapPoint <>
; Offset of the title in BSTINFO. The high word stays zero.
; GLOBAL: FE 0x20741bb0
g_boosterTitleOffset DD 0
; Leave the last byte clear for the terminator.
; GLOBAL: FE 0x20741bb4
g_boosterTitle DB 60 DUP (0)
; GLOBAL: FE 0x20741bf0
g_boosterInfoByte DB 0
; GLOBAL: FE 0x20741bf1
g_boosterBytesRead DD 0
; Set while the message about a missing cache directory is shown.
; GLOBAL: FE 0x20741bf5
g_boosterMessageShown DB 0

.code

; Starts and stops the boosters for the position of the aircraft once per second.
; Skip the list while it is being loaded. ESI holds the current booster.
; FUNCTION: FE 0x20736070
HandleBoosterTimer PROC USES ebx esi edi, value:DWORD, data:DWORD
    LOCAL sourceFile:DWORD

    mov     eax, value
    mov     eax, data
    mov     g_boosterIndex, -1
    mov     eax, g_boosters
    or      eax, eax
    je      done
    mov     ecx, g_boosterCount
    or      ecx, ecx
    js      done

    ; Use the integer parts of the aircraft coordinates.
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.plane0time.lla.lat.i
    mov     g_boosterPosition.latitude, eax
    mov     eax, [edi].GLOBAL.plane0time.lla.lon.hi
    mov     g_boosterPosition.longitude, eax

    ; The loop counter is only CX. An empty list takes 65536 passes.
nextEntry:
    push    ecx
    call    NextBooster
    jb      advance
    cmp     [esi].BoosterEntry.disabled, 1
    je      advance
    cmp     [esi].BoosterEntry.failed, 1
    jne     checkBounds
    mov     [esi].BoosterEntry.disabled, 1
    call    StopBooster
    jmp     advance

    ; Stop a running booster when the aircraft leaves its area.
checkBounds:
    push    OFFSET g_boosterPosition
    lea     eax, [esi].BoosterEntry.bounds
    push    eax
    call    BoundsContain
    cmp     eax, 1
    je      checkStarted
    call    StopBooster
    jmp     advance

checkStarted:
    cmp     [esi].BoosterEntry.started, 0
    jne     advance

    ; Look for BSTINFO on the source disc.
probeSource:
    CALL_API file_path_make, OFFSET g_boosterInfoPath, 0, ADDR [esi].BoosterEntry.sourcePath, \
        OFFSET g_boosterInfoName
    CALL_API file_open, ADDR sourceFile, OFFSET g_boosterInfoPath, TYPE_NONE, OPEN_READ
    cmp     eax, 0
    jne     readTitle
    CALL_API file_close, sourceFile
    jmp     startEntry

    ; Use the cache copy for the prompt. Only the low word of the title offset is read.
readTitle:
    CALL_API file_path_make, OFFSET g_boosterInfoPath, 0, ADDR [esi].BoosterEntry.cachePath, \
        OFFSET g_boosterInfoName
    CALL_API file_open, OFFSET g_boosterInfoFile, OFFSET g_boosterInfoPath, TYPE_NONE, OPEN_READ
    cmp     eax, 0
    jne     usePath
    CALL_API file_position_set, g_boosterInfoFile, BSTINFO_TITLE_OFFSET, POSITION_BEGINNING
    CALL_API file_read, g_boosterInfoFile, OFFSET g_boosterTitleOffset, 2, OFFSET g_boosterBytesRead
    CALL_API file_position_set, g_boosterInfoFile, g_boosterTitleOffset, POSITION_BEGINNING
    CALL_API file_read, g_boosterInfoFile, OFFSET g_boosterTitle, SIZEOF g_boosterTitle - 1, \
        OFFSET g_boosterBytesRead
    mov     g_boosterInfoByte, 0
    CALL_API file_close, g_boosterInfoFile
    mov     eax, OFFSET g_boosterTitle
    jmp     promptRetry

    ; Fall back to a shortened source path if the cache is missing.
usePath:
    lea     eax, [esi].BoosterEntry.sourcePath
    CALL_API string_shrink, OFFSET g_shortSourcePath, ADDR [esi].BoosterEntry.sourcePath, \
        SHORT_PATH_LENGTH
    mov     eax, OFFSET g_shortSourcePath

    ; Declining the retry disables this entry for the session.
promptRetry:
    CALL_UTILITY message, SOURCE_PROMPT, 2, eax, IDS_MISSING_SOURCE, 0, 0, 0, 1
    cmp     eax, MESSAGE_RETRY
    je      probeSource
    mov     [esi].BoosterEntry.disabled, 1
    jmp     advance

    ; The cache path also identifies the scenery area.
startEntry:
    CALL_API file_path_make, OFFSET g_boosterCachePath, 0, ADDR [esi].BoosterEntry.cachePath, \
        OFFSET g_boosterName
    lea     eax, [esi].BoosterEntry.cachePath
    push    eax
    call    FindAreaByPath
    cmp     eax, -1
    je      advance
    CALL_MODULE boosters, BoosterLinkage, start, esi, eax
    mov     [esi].BoosterEntry.started, 1

advance:
    pop     ecx
    dec     cx
    jne     nextEntry

done:
    ret
HandleBoosterTimer ENDP

; No caller is known.
; Stop each running entry unless the list is loading. CF is set on an empty list.
; FUNCTION: FE 0x20736434
StopBoosters PROC USES ebx esi edi
    mov     ecx, g_boosterCount
    or      ecx, ecx
    js      done
    mov     g_boosterIndex, -1

nextEntry:
    push    ecx
    call    NextBooster
    pop     ecx
    jb      done
    push    ecx
    call    StopBooster
    pop     ecx
    dec     ecx
    jne     nextEntry

done:
    ret
StopBoosters ENDP

; Reads the booster list at a position of the opened world file.
; Return the base of the new list in EAX. Publish the count after the last entry.
; FUNCTION: FE 0x20736462
LoadBoosters PROC USES ebx esi edi, position:DWORD
    sub     esp, 2
    push    WORD PTR position
    call    SeekWorldFile
    CALL_API memory_alloc, 1, BOOSTER_GROWTH, OFFSET g_boosters, 1
    mov     g_boostersSize, BOOSTER_GROWTH

    ; The timer ignores a negative count while the list is being built.
    mov     g_boosterCount, -1
    mov     g_boosterIndex, 0
    call    ReadBoosters
    mov     eax, g_boosterIndex
    mov     g_boosterCount, eax
    mov     eax, g_boosters
    ret
LoadBoosters ENDP

; Stops all boosters and replaces the list. Position 0 stands for a world without
; boosters.
; Stop each running entry before freeing its storage.
; FUNCTION: FE 0x207364e0
ReloadBoosters PROC USES ebx esi edi, position:DWORD
    mov     cx, WORD PTR position
    push    ecx
    mov     g_boosterIndex, -1

stopNext:
    call    NextBooster
    jb      freeList
    call    StopBooster
    jmp     stopNext

    ; The zero-offset return clears only AX.
freeList:
    CALL_API memory_free, OFFSET g_boosters
    pop     ecx
    or      cx, cx
    jne     reload
    xor     ax, ax
    ret

reload:
    sub     esp, 2
    push    WORD PTR position
    call    LoadBoosters
    ret
ReloadBoosters ENDP

; Read the world file at its current position. g_boosterIndex counts active entries.
; Returns the list in EAX at end of table. CF is clear, including on reentry.
; FUNCTION: FE 0x20736550
ReadBoosters PROC
    cmp     g_boosterMessageShown, 0
    je      nextRecord
    ret

    ; A missing-cache prompt can reenter the loader.
nextRecord:
    call    ReadWorldByte
    cmp     al, BOOSTER_RECORD
    je      checkActive
    mov     eax, g_boosters
    ret

    ; Skip two words and two strings for an inactive entry.
checkActive:
    call    ReadWorldByte
    or      al, al
    jne     reserveEntry
    call    ReadWorldShort
    call    ReadWorldShort
    xor     cl, cl
    call    SkipWorldText
    call    SkipWorldText
    jmp     nextRecord

    ; Growing the table may invalidate ESI.
reserveEntry:
    call    GetCurrentBooster
    mov     eax, SIZEOF BoosterEntry
    mul     g_boosterIndex
    cmp     eax, g_boostersSize
    jl      readOptions
    add     g_boostersSize, BOOSTER_GROWTH
    CALL_API memory_realloc, 1, g_boostersSize, OFFSET g_boosters
    call    GetCurrentBooster

    ; The cache size is in kilobytes. The next word holds flush policy and active flag.
readOptions:
    call    ReadWorldShort
    mov     [esi].BoosterEntry.cacheSize, ax
    call    ReadWorldShort
    mov     WORD PTR [esi].BoosterEntry.flushPolicy, ax
    xor     ebx, ebx

    ; EBX counts the bytes including the terminator. Trim the final backslash.
readSource:
    call    ReadWorldByte
    mov     [esi+ebx].BoosterEntry.sourcePath, al
    inc     ebx
    or      al, al
    jne     readSource
    cmp     [esi+ebx].BoosterEntry.sourcePath[-2], '\'
    jne     startCache
    mov     [esi+ebx].BoosterEntry.sourcePath[-2], 0

    ; The scratch copy keeps the backslash for building the BSTINFO path.
startCache:
    xor     ebx, ebx

readCache:
    call    ReadWorldByte
    mov     [esi+ebx].BoosterEntry.cachePath, al
    mov     g_boosterInfoPath[ebx], al
    inc     ebx
    or      al, al
    jne     readCache
    cmp     [esi+ebx].BoosterEntry.cachePath[-2], '\'
    jne     openInfo
    mov     [esi+ebx].BoosterEntry.cachePath[-2], 0

    ; Disable entries with missing cache information for this session.
openInfo:
    CALL_API file_path_make, OFFSET g_boosterInfoPath, 0, OFFSET g_boosterInfoPath, \
        OFFSET g_boosterInfoName
    CALL_API file_open, OFFSET g_boosterInfoFile, OFFSET g_boosterInfoPath, TYPE_NONE, OPEN_READ
    cmp     eax, 0
    je      readBounds
    mov     g_boosterMessageShown, 1
    CALL_UTILITY message, 1, 2, ADDR [esi].BoosterEntry.cachePath, IDS_MISSING_CACHE, 0, 0, 0, 1
    mov     g_boosterMessageShown, 0
    mov     [esi].BoosterEntry.disabled, 1
    jmp     finishEntry

    ; The first 16 bytes of BSTINFO give the four limits.
readBounds:
    xor     ebx, ebx

nextByte:
    call    ReadBoosterInfoByte
    mov     BYTE PTR [esi+ebx].BoosterEntry.bounds, al
    inc     ebx
    cmp     ebx, SIZEOF BOUNDBOX
    jne     nextByte
    CALL_API file_close, g_boosterInfoFile
    mov     [esi].BoosterEntry.failed, 0
    mov     [esi].BoosterEntry.disabled, 0

finishEntry:
    mov     [esi].BoosterEntry.started, 0
    inc     g_boosterIndex
    jmp     nextRecord
ReadBoosters ENDP

; The entry is returned in ESI, the carry flag is set at the end of the list.
; Advance the index and fall through to GetCurrentBooster on success.
; FUNCTION: FE 0x2073675b
NextBooster PROC
    inc     g_boosterIndex
    mov     eax, g_boosterIndex
    cmp     eax, g_boosterCount
    jae     noBooster
NextBooster ENDP

; The entry is returned in ESI.
; Use the unchecked index. EAX and ESI receive the entry and CF clears.
; FUNCTION: FE 0x2073676e
GetCurrentBooster PROC
    mov     eax, SIZEOF BoosterEntry
    mul     g_boosterIndex
    add     eax, g_boosters
    mov     g_currentBooster, eax
    mov     esi, eax
    clc
    ret

    ; End of list from NextBooster.
noBooster::
    stc
    ret
GetCurrentBooster ENDP

; ESI holds the entry.
; Clear started before calling BOOSTER.DLL. CF clears if already stopped,
; otherwise it comes from stack restoration.
; FUNCTION: FE 0x2073678a
StopBooster PROC
    xor     ax, ax
    xchg    [esi].BoosterEntry.started, ax
    or      ax, ax
    je      done
    CALL_MODULE boosters, BoosterLinkage, stop, esi

done:
    ret
StopBooster ENDP

; Read a little-endian word into EAX. CF is clear.
; FUNCTION: FE 0x207367ba
ReadWorldShort PROC USES ebx
    call    ReadWorldByte
    push    eax
    call    ReadWorldByte

    ; The second byte becomes the high byte.
    mov     ah, al
    pop     ebx
    mov     al, bl
    ret
ReadWorldShort ENDP

; CL holds the last character.
; Consume the terminator as well. Returns its value in AL with CF clear.
; FUNCTION: FE 0x207367cd
SkipWorldText PROC
nextChar:
    push    ecx
    call    ReadWorldByte
    pop     ecx
    cmp     cl, al
    jne     nextChar
    ret
SkipWorldText ENDP

; Return the next byte of g_boosterInfoFile in AL. CF comes from stack restoration.
; The last byte remains in the buffer if the read supplies no data.
; FUNCTION: FE 0x207367d9
ReadBoosterInfoByte PROC USES esi ebx
    CALL_API file_read, g_boosterInfoFile, OFFSET g_boosterInfoByte, 1, OFFSET g_boosterBytesRead
    mov     al, g_boosterInfoByte
    ret
ReadBoosterInfoByte ENDP

END
