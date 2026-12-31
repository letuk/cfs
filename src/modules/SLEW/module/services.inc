; Offsets from include/fs6/global.h, fs6/fs6api.h and the module services.
; Latitudes and altitudes are signed 32.16 meters, longitudes are 48-bit
; fractions of a turn.
FIXED48 STRUCT
    filler DW ?
    fraction DW ? ; +2
    whole DD ? ; +4
FIXED48 ENDS

LATLONALT STRUCT
    lat FIXED48 <>
    lon FIXED48 <>
    alt FIXED48 <>
LATLONALT ENDS

PBH32 STRUCT
    pitch DD ?
    bank DD ?
    heading DD ?
PBH32 ENDS

FIXED64 STRUCT
    lowPart DD ?
    highPart DD ?
FIXED64 ENDS

; Active view block, offsets from include/fs6/view_block.h.
VIEWBLOCK STRUCT
    reserved0 DD 4 DUP (?)
    view_type DD ? ; +0x10
    reserved14 DD 2 DUP (?)
    reserved1c DW 5 DUP (?)
    zoom_map DW ? ; +0x26
VIEWBLOCK ENDS

; Members of GLOBAL used by the slew mode. planePosition and attitude are
; plane0time.lla and plane0time.pbh.
GLOBAL STRUCT
    reserved0 DB (2aah) DUP (?)
    frame_fract DW ? ; +0x2aa, seconds in Q15
    reserved2ac DB (2b8h - 2ach) DUP (?)
    airspeed_true DD ? ; +0x2b8, 1/128 knot elsewhere; SLEW writes Q8 m/s
    airspeed_indicated DD ? ; +0x2bc, 1/128 knot elsewhere; SLEW writes Q8 m/s
    reserved2c0 DB (2c8h - 2c0h) DUP (?)
    vertical_speed DD ? ; +0x2c8, meters per second in Q8
    reserved2cc DB (34dh - 2cch) DUP (?)
    fs_clamp DB ? ; +0x34d
    reserved34e DB (560h - 34eh) DUP (?)
    planePosition LATLONALT <> ; +0x560
    attitude PBH32 <> ; +0x578
    reserved584 DB (5d4h - 584h) DUP (?)
    slew_active DW ? ; +0x5d4
    slew_reset DW ? ; +0x5d6
    slew_zero_pbh DD ? ; +0x5d8
    slew_bank DW ? ; +0x5dc
    slew_heading DW ? ; +0x5de
    slew_alt DW ? ; +0x5e0
    slew_ahead DW ? ; +0x5e2
    slew_sideways DW ? ; +0x5e4
    slew_pitch DW ? ; +0x5e6
    slew_ahead_log DW ? ; +0x5e8
    slew_sideways_log DW ? ; +0x5ea
    slew_scenery_edit DD ? ; +0x5ec
    slew_dig_gen DD ? ; +0x5f0
    slew_vel DD ? ; +0x5f4
    reserved5f8 DB (0b74h - 5f8h) DUP (?)
    static_cg_to_ground DD ? ; +0xb74, meters in 16.16
    reservedb78 DB (0bech - 0b78h) DUP (?)
    gear_pos1 DD ? ; +0xbec
    gear_pos2 DD ? ; +0xbf0
    gear_pos3 DD ? ; +0xbf4
    reservedbf8 DB (1190h - 0bf8h) DUP (?)
    pactive_viewblock DD ? ; +0x1190
    reserved1194 DB (11d4h - 1194h) DUP (?)
    sim_module_ptr DD ? ; +0x11d4, Linkage of SIM1
GLOBAL ENDS

; Callback tables of the modules in the import table, offsets from the retail
; call sites and from the reconstructed modules.
Graphics3DLinkage STRUCT
    reserved0 DD 22 DUP (?) ; FS6LINK header and unknown slots
    queryGround DD ? ; +0x58, target 0x20895d5f
Graphics3DLinkage ENDS

UtilityLinkage STRUCT
    reserved0 DD 6 DUP (?)
    squareRoot64 DD ? ; +0x18
    reserved1c DD 4 DUP (?)
    sinCos DD ? ; +0x2c
    reserved30 DD 5 DUP (?)
    metersToLongitude DD ? ; +0x44
    reserved48 DD 27 DUP (?)
    doubleToLatitude DD ? ; +0xb4
UtilityLinkage ENDS

SimulatorLinkage STRUCT
    reserved0 DD 17 DUP (?)
    GetInitialPitch DD ? ; +0x44
    reserved48 DD 18 DUP (?)
    ResetAngularMotion DD ? ; +0x90
    ResetLinearMotion DD ? ; +0x94
SimulatorLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

SlewImports STRUCT
    api ImportLink <>
    global ImportLink <>
    graphics3d ImportLink <>
    sim ImportLink <>
    utilities ImportLink <>
    terminator ImportLink <>
SlewImports ENDS
