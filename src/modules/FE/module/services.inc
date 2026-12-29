; Callback tables of the modules that the assembler code calls. The offsets agree with
; include/fs6/fs6api.h and module/services.h. Only the members in use are named.

FS6API STRUCT
    unknown0 DD 38 DUP (?)
    command_line_string_get DD ? ; +98h
    unknown9c DD 2 DUP (?)
    command_line_switch_exists DD ? ; +a4h
    unknowna8 DD 8 DUP (?)
    configuration_string_get DD ? ; +c8h
    configuration_string_set DD ? ; +cch
    unknownd0 DD 24 DUP (?)
    file_app_dir DD ? ; +130h
    unknown134 DD 2 DUP (?)
    file_close DD ? ; +13ch
    file_close_abort DD ? ; +140h
    unknown144 DD 6 DUP (?)
    file_find_close DD ? ; +15ch
    file_find_next DD ? ; +160h
    file_find_open DD ? ; +164h
    unknown168 DD 5 DUP (?)
    file_open DD ? ; +17ch
    file_open_abort DD ? ; +180h
    file_path_make DD ? ; +184h
    file_path_split DD ? ; +188h
    unknown18c DD ?
    file_position_get DD ? ; +190h
    file_position_set DD ? ; +194h
    file_position_set_abort DD ? ; +198h
    file_read DD ? ; +19ch
    file_read_abort DD ? ; +1a0h
    unknown1a4 DD 26 DUP (?)
    memory_alloc DD ? ; +20ch
    memory_realloc DD ? ; +210h
    memory_free DD ? ; +214h
    memory_set DD ? ; +218h
    memory_copy DD ? ; +21ch
    unknown220 DD 32 DUP (?)
    resource_string_get DD ? ; +2a0h
    unknown2a4 DD ?
    string_copy DD ? ; +2a8h
    unknown2ac DD 3 DUP (?)
    string_length DD ? ; +2b8h
    string_compare DD ? ; +2bch
    string_compare_ignore_case DD ? ; +2c0h
    string_shrink DD ? ; +2c4h
FS6API ENDS

BoosterLinkage STRUCT
    header DB 24 DUP (?) ; FS6LINK
    start DD ? ; +18h
    stop DD ? ; +1ch
BoosterLinkage ENDS

EventLinkage STRUCT
    header DB 24 DUP (?) ; FS6LINK
    addHandler DD ? ; +18h
    removeHandler DD ? ; +1ch
EventLinkage ENDS

FacilityDataLinkage STRUCT
    header DB 24 DUP (?) ; FS6LINK
    unknown18 DD 5 DUP (?)
    reload DD ? ; +2ch
FacilityDataLinkage ENDS

UtilityLinkage STRUCT
    header DB 24 DUP (?) ; FS6LINK
    squareRoot64 DD ? ; +18h
    unknown1c DD 3 DUP (?)
    vectorLength DD ? ; +28h
    unknown2c DD 6 DUP (?)
    metersToLongitude DD ? ; +44h
    longitudeToMeters DD ? ; +48h
    unknown4c DD ?
    convertPosition24 DD ? ; +50h
    unknown54 DD 10 DUP (?)
    readDialogFields DD ? ; +7ch
    writeDialogFields DD ? ; +80h
    findFiles DD ? ; +84h
    unknown88 DD 2 DUP (?)
    directoryExists DD ? ; +90h
    message DD ? ; +94h
    showProgress DD ? ; +98h
    closeProgress DD ? ; +9ch
    unknowna0 DD 6 DUP (?)
    angleToDegrees DD ? ; +b8h
    unknownbc DD 8 DUP (?)
    unknowndc DD ? ; +dch
    unknowne0 DD 2 DUP (?)
    unknowne8 DD ? ; +e8h
UtilityLinkage ENDS
