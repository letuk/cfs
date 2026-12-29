; The /VIS switch overrides PREFS. Start with the name supplied by MAIN.DLL.
; FUNCTION: FE 0x20731020
ModuleInit PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    CALL_API string_copy, OFFSET s_worldFile, ADDR [edi].GLOBAL.world_file

    ; A switch without a file name falls through to the configuration.
    CALL_API command_line_switch_exists, OFFSET s_worldFileSwitch
    cmp     eax, SWITCH_FOUND_WITH_DATA
    jne     readPreference
    CALL_API command_line_string_get, OFFSET s_worldFileSwitch, OFFSET s_worldFile, \
        SIZEOF s_worldFile
    jmp     installHandlers

readPreference:
    CALL_API configuration_string_get, OFFSET s_preferencesSection, OFFSET s_worldFileKey, \
        OFFSET s_worldFile, SIZEOF s_worldFile

installHandlers:
    CALL_API string_copy, ADDR [edi].GLOBAL.world_file, OFFSET s_worldFile

    ; Register the one-second timer and set the startup update mask.
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET HandleBoosterTimer
    CALL_API resource_string_get, IDS_SCENERY_DIRECTORY, OFFSET g_sceneryDirectory, \
        SIZEOF g_sceneryDirectory
    CALL_API resource_string_get, IDS_TEXTURE_DIRECTORY, OFFSET g_textureDirectory, \
        TEXTURE_DIRECTORY_SIZE

    mov     edi, ImportTable.global.state
    or      [edi].GLOBAL.database_reinterrogate, UPDATE_EVERYTHING
    CALL_ALIGNED InitializeCriticalSection, OFFSET g_databaseLock
    call    InitializeLibrary
    ret
ModuleInit ENDP

; Stop the timer before releasing the database.
; FUNCTION: FE 0x207311f3
ModuleDeinit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_1_HZ, OFFSET HandleBoosterTimer
    push    0
    call    ResetSearches
    call    ReleaseAreas
    CALL_ALIGNED DeleteCriticalSection, OFFSET g_databaseLock
    cmp     g_boosters, 0
    je      releaseObjects
    CALL_API memory_free, OFFSET g_boosters

releaseObjects:
    call    ReleaseLibrary

    ; Save the world file name only if it changed.
    mov     edi, ImportTable.global.state
    CALL_API string_compare, OFFSET s_worldFile, ADDR [edi].GLOBAL.world_file
    cmp     eax, 0
    je      done
    CALL_API configuration_string_set, OFFSET s_preferencesSection, OFFSET s_worldFileKey, \
        ADDR [edi].GLOBAL.world_file

done:
    ret
ModuleDeinit ENDP
