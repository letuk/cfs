; Host functions and import table used by the assembler code. The offsets agree with
; include/fs6/fs6api.h, module/services.h and module/imports.h. Only the members in use
; are named.

FS6API STRUCT
    unknown0 DD 14 DUP (?)
    application_time_get DD ? ; +38h
    unknown3c DD 155 DUP (?)
    string_copy DD ? ; +2a8h
FS6API ENDS

NumericLinkage STRUCT
    header DD 6 DUP (?)
    formatValue DD ? ; +18h
    parseValue DD ? ; +1ch
NumericLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ?
ImportState ENDS

UtilityImports STRUCT
    api ImportLink <>
    global ImportState <> ; +8
    numeric ImportLink <> ; +10h
UtilityImports ENDS
