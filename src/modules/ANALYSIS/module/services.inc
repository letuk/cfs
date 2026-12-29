; Host functions, shared state and import table used by the assembler code. The offsets
; agree with include/fs6/fs6api.h, include/fs6/global.h, module/services.h and
; module/imports.h. Only the members in use are named.

FS6API STRUCT
    unknown0 DD 131 DUP (?)
    memory_alloc DD ? ; +20ch
    memory_realloc DD ?
    memory_free DD ? ; +214h
    memory_set DD ?
    memory_copy DD ?
FS6API ENDS

FIXED48 STRUCT
    padding DW ?
    fraction DW ?
    whole DD ?
FIXED48 ENDS

LATLONALT STRUCT
    lat FIXED48 <>
    lon FIXED48 <> ; Fraction of a full turn
    alt FIXED48 <>
LATLONALT ENDS

GLOBAL STRUCT
    unknown0 DB 1ah DUP (?)
    sysmode_bitmap DW ?
    unknown1c DB 4 DUP (?)
    ground_alt DD ? ; +20h
    unknown24 DB (26ch - 24h) DUP (?)
    pause_flag DD ?
    unknown270 DB (2b8h - 270h) DUP (?)
    airspeed_true DD ?
    unknown2bc DB (34dh - 2bch) DUP (?)
    fs_clamp DB ?
    sim_on_ground DB ?
    unknown34f DB (560h - 34fh) DUP (?)
    planePosition LATLONALT <> ; plane0time.lla
    unknown578 DB (810h - 578h) DUP (?)
    analysis_mode DD ?
    analysis_course_record DD ?
    analysis_course_display DD ?
    analysis_course_clear DD ?
    analysis_course_resolution DD ?
    analysis_course_depth DD ?
    unknown828 DB (834h - 828h) DUP (?)
    crash_seq DB ?
GLOBAL ENDS

EventLinkage STRUCT
    header DD 6 DUP (?)
    addHandler DD ?
    removeHandler DD ?
EventLinkage ENDS

Graphics3DLinkage STRUCT
    header DD 8 DUP (?)
    drawScenery DD ?
Graphics3DLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ?
ImportState ENDS

AnalysisImports STRUCT
    api ImportLink <>
    global ImportState <>
    events ImportLink <>
    graphics2D ImportLink <>
    graphics3D ImportLink <>
    numeric ImportLink <>
    utility ImportLink <>
    terminator ImportLink <>
AnalysisImports ENDS
