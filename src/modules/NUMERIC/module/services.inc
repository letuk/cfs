; Host functions, shared state and import table used by the assembler code. The offsets
; agree with include/fs6/fs6api.h, include/fs6/global.h and module/imports.h. Only the
; members in use are named.

FS6API STRUCT
    unknown0 DD 174 DUP (?)
    string_length DD ? ; +2b8h
FS6API ENDS

GLOBAL STRUCT
    unknown0 DB 32 DUP (?)
    ground_alt DD ? ; +32
    unknown36 DB 636 DUP (?)
    magvar DW ? ; +672
    unknown674 DB 2422 DUP (?)
    units_of_measure DW ? ; +3096
    unknown3098 DB 382 DUP (?)
    hemisphere_NS DD ? ; +3480
    hemisphere_EW DD ? ; +3484
GLOBAL ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ?
ImportState ENDS

NumericImports STRUCT
    api ImportLink <>
    global ImportState <> ; +8
    utilities ImportLink <> ; +10h
NumericImports ENDS
