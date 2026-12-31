; Offsets from fs6/global.h, fs6/fs6api.h and module/services.h.
; The high dword of a 48-bit value is in meters or, for longitude, turns
; scaled by 2^32. The word before it carries another 16 fractional bits.
FIXED48 STRUCT
    filler DW ?
    fraction DW ?
    whole DD ?
FIXED48 ENDS

LATLONALT STRUCT
    lat FIXED48 <>
    lon FIXED48 <>
    alt FIXED48 <>
LATLONALT ENDS

LANDME_VARIABLES STRUCT
    landme_autopilot_engaged DD ?
    beam_target LATLONALT <>
    beam_direction DW ?
    beam_incline DW ?
    landing_complete DD ?
    airspeed_set DW ?
    flaps_set DW ?
    gear_set DW ?
    padding DW ?
LANDME_VARIABLES ENDS

GLOBAL STRUCT
    reserved0 DB 1ah DUP (?)
    sysmode_bitmap DW ?
    reserved1c DD ?
    ground_alt DD ?
    reserved24 DB (27ch - 24h) DUP (?)
    auto_coord DD ?
    reserved280 DB 12 DUP (?)
    landing_lights DD ?
    reserved290 DB (2bch - 290h) DUP (?)
    airspeed_indicated DD ?
    reserved2c0 DB (3cch - 2c0h) DUP (?)
    far_scan_bound DD 4 DUP (?)
    reserved3dc DB (560h - 3dch) DUP (?)
    planePosition LATLONALT <>
    reserved578 DD 2 DUP (?)
    heading DD ?
    reserved584 DB (7b8h - 584h) DUP (?)
    autop_master DD ?
    wing_leveler DD ?
    nav1_lock DD ?
    heading_lock DD ?
    reserved7c8 DD ?
    altit_lock DD ?
    reserved7d0 DD ?
    att_hold DD ?
    airspeed_hold DD ?
    reserved7dc DB (7f8h - 7dch) DUP (?)
    gs_hold DD ?
    apr_hold DD ?
    bc_hold DD ?
    yaw_damper DD ?
    reserved808 DB (848h - 808h) DUP (?)
    land_me DD ?
    land_me_available DD ?
    landme_vars LANDME_VARIABLES <>
    reserved87c DB (0bb2h - 87ch) DUP (?)
    yoke_pos_y DW ?
    yoke_ind_y DW ?
    yoke_pos_x DW ?
    yoke_ind_x DW ?
    rudped_pos DW ?
    reservedbbc DB (0e80h - 0bbch) DUP (?)
    ambient_wind_vel DW ?
    ambient_wind_dir DW ?
    reservede84 DB (0ee0h - 0e84h) DUP (?)
    surfaceWindSpeed DW ?
    surfaceWindDirection DW ?
    reservedee4 DB (115eh - 0ee4h) DUP (?)
    time_of_day_master DW ?
GLOBAL ENDS

FS6API STRUCT
    reserved0 DD 15 DUP (?)
    application_event DD ?
    reserved64 DD 118 DUP (?)
    memory_set DD ?
    memory_copy DD ?
    reserved544 DD 32 DUP (?)
    resource_string_get DD ?
FS6API ENDS

MainLinkage STRUCT
    reserved0 DD 14 DUP (?)
    computeBearing DD ?
MainLinkage ENDS

EventLinkage STRUCT
    reserved0 DD 6 DUP (?)
    addHandler DD ?
    removeHandler DD ?
EventLinkage ENDS

FacilityLinkage STRUCT
    reserved0 DD 8 DUP (?)
    nextSceneryRecord DD ?
    reserved36 DD 13 DUP (?)
    setSearchBounds DD ?
FacilityLinkage ENDS

UtilityLinkage STRUCT
    reserved0 DD 11 DUP (?)
    sinCos DD ?
    reserved48 DD 1 DUP (?)
    rotatePoint DD ?
    reserved56 DD 1 DUP (?)
    vectorAngle DD ?
    shortMetersToLongitude DD ?
    reserved68 DD 1 DUP (?)
    longitudeToMeters DD ?
    reserved76 DD 1 DUP (?)
    convertPosition24 DD ?
UtilityLinkage ENDS

MessageLinkage STRUCT
    reserved0 DD 6 DUP (?)
    showMessage DD ?
MessageLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

LandMeImports STRUCT
    api ImportLink <>
    global ImportLink <>
    main ImportLink <>
    events ImportLink <>
    facilities ImportLink <>
    utilities ImportLink <>
    messages ImportLink <>
    terminator ImportLink <>
LandMeImports ENDS
