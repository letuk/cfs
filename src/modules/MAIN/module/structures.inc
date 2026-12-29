; Structures and constants of the shared simulator state, the windows and the host.
; The names and offsets agree with include/fs6/global.h, view_block.h and app_window.h.

; Units
BAM_QUARTER_TURN EQU 4000h ; 16-bit binary angle
GROUND_FRACTION_BITS EQU 8 ; GLOBAL.ground_alt
MINUTES_PER_HOUR EQU 60
MINUTES_PER_DAY EQU 24 * MINUTES_PER_HOUR

; Event chains
CHAIN_FRAME EQU 1
CHAIN_1_HZ EQU 3
CHAIN_6_HZ EQU 5

; File types and modes of the host
TYPE_R8 EQU 4
TYPE_LOG EQU 28
OPEN_READ EQU 0
OPEN_READ_WRITE EQU 1
OPEN_WRITE EQU 2

; 48-bit number with 16 fraction bits. Latitudes and altitudes are in meters, longitudes are
; fractions of a full turn.
FIXED48 STRUCT
    filler DW ?
    fraction DW ? ; +2
    whole DD ? ; +4
FIXED48 ENDS

LATLONALT STRUCT
    lat FIXED48 <>
    lon FIXED48 <> ; +8
    alt FIXED48 <> ; +10h
LATLONALT ENDS

; Latitudes in meters, longitudes as fractions of a full turn
BOUNDBOX STRUCT
    N DD ?
    S DD ? ; +4
    E DD ? ; +8
    W DD ? ; +0ch
BOUNDBOX ENDS

; Angles with 32 bits for a full turn
PBH32 STRUCT
    pitch DD ?
    bank DD ? ; +4
    heading DD ? ; +8
PBH32 ENDS

XYZ32 STRUCT
    x DD ?
    y DD ? ; +4
    z DD ? ; +8
XYZ32 ENDS

LATLONALTTPO STRUCT
    time DD ?
    lla LATLONALT <> ; +4
    pbh PBH32 <> ; +1ch
LATLONALTTPO ENDS

UIF64 STRUCT
    f DD ?
    i DD ? ; +4
UIF64 ENDS

LANDME_VARIABLES STRUCT
    landme_autopilot_engaged DD ?
    beam_target LATLONALT <> ; +4
    beam_direction DW ? ; +1ch
    beam_incline DW ? ; +1eh
    landing_complete DD ? ; +20h
    airspeed_set DW ? ; +24h
    flaps_set DW ? ; +26h
    gear_set DW ? ; +28h
    unknown2a DW ?
LANDME_VARIABLES ENDS

VISUALCLOUD STRUCT
    altitude DW ?
    height DW ? ; +2
    density DW ? ; +4
    active DW ? ; +6
VISUALCLOUD ENDS

VISUALCUMULUS STRUCT
    altitude DW ?
    density DW ? ; +2
    active DW ? ; +4
    thick DW ? ; +6
VISUALCUMULUS ENDS

VISIBDEF STRUCT
    visib DW ?
VISIBDEF ENDS

CLOUDS_DEF STRUCT
    up_cloud_top DW ?
    up_cloud_bot DW ? ; +2
    up_cloud_cover DW ? ; +4
    up_cloud_dev DW ? ; +6
    low_cloud_top DW ? ; +8
    low_cloud_bot DW ? ; +0ah
    low_cloud_cover DW ? ; +0ch
    low_cloud_dev DW ? ; +0eh
    thunder_top DW ? ; +10h
    thunder_bot DW ? ; +12h
    thunder_cover DW ? ; +14h
    thunder_dev DW ? ; +16h
CLOUDS_DEF ENDS

WINDS_DEF STRUCT
    wnd_up_top DW ?
    wnd_up_bot DW ? ; +2
    wnd_up_vel DW ? ; +4
    wnd_up_dir DW ? ; +6
    wnd_up_turb DW ? ; +8
    wnd_up_type DW ? ; +0ah
    wnd_mid_top DW ? ; +0ch
    wnd_mid_bot DW ? ; +0eh
    wnd_mid_vel DW ? ; +10h
    wnd_mid_dir DW ? ; +12h
    wnd_mid_turb DW ? ; +14h
    wnd_mid_type DW ? ; +16h
    wnd_low_top DW ? ; +18h
    wnd_low_bot DW ? ; +1ah
    wnd_low_vel DW ? ; +1ch
    wnd_low_dir DW ? ; +1eh
    wnd_low_turb DW ? ; +20h
    wnd_low_type DW ? ; +22h
    wnd_surf_depth DW ? ; +24h
    wnd_surf_vel DW ? ; +26h
    wnd_surf_dir DW ? ; +28h
    wnd_surf_turb DW ? ; +2ah
    wnd_surf_type DW ? ; +2ch
WINDS_DEF ENDS

VIEW_TYPE_NORMAL EQU 0
VIEW_TYPE_MAP EQU 1
VIEW_MODE_COCKPIT EQU 0
VIEW_MODE_VIRTUAL_COCKPIT EQU 1
VIEW_MODE_SPOT EQU 4
VIEW_DIR_FORWARD EQU 0

; Beginning of the description of a view
VIEWBLOCK STRUCT
    size_x DD ? ; Pixels
    bias_x DD ? ; Center
    size_y DD ? ; +8
    bias_y DD ? ; +0ch
    view_type DD ? ; +10h
    view_mode DD ? ; +14h
    view_dir DD ? ; +18h
VIEWBLOCK ENDS

WINDOW_TYPE_VIEW EQU 3

; Beginning of a window
AWIND STRUCT
    window_title DD ?
    window_type DD ? ; +4
    window_flags DD ? ; +8
    window_id DD ? ; +0ch
    window_bounds DD ? ; +10h
    window_menu DD ? ; +14h
    service_function DD ? ; +18h
    viewblock DD ? ; +1ch
    screen_uni DD 4 DUP (?) ; +20h
    screen_pix DD 4 DUP (?) ; +30h
    doc_pix DD 4 DUP (?) ; +40h
    undoc_pix DD 4 DUP (?) ; +50h
    blit_size DD 2 DUP (?) ; +60h
    min DD 2 DUP (?) ; +68h
    max DD 2 DUP (?) ; +70h
    layer DD ? ; +78h
    offscreen_num DD ? ; +7ch
    offscreen DD 8 DUP (?) ; +80h, image
AWIND ENDS

; Tuned stations. The layouts agree with include/fs6/navigation.h.

IDENT_LENGTH EQU 5
NAME_LENGTH EQU 24

; VorInfo.code
VOR_HAS_DME EQU 01h
VOR_NO_SIGNAL EQU 08h
VOR_GLIDE_SLOPE_DME EQU 10h
VOR_FRONT_COURSE_ONLY EQU 20h
VOR_GLIDE_SLOPE EQU 40h
VOR_LOCALIZER EQU 80h

; Scenery coordinates use 24 bits each for latitude and longitude and 16 for altitude.
PackedPosition STRUCT 1
    latitude DB 3 DUP (?)
    longitude DB 3 DUP (?)
    altitude DW ?
PackedPosition ENDS

; The receiver records use the four-byte packing of the shared C interface.
VorInfo STRUCT 4
    lla LATLONALT <>
    signalStrength DW 0
    magvar DW 0
    code DB 0
    localizerDirection DW 0
    rangeMiles DW 0
    ident DB IDENT_LENGTH + 1 DUP (0)
    stationName DB NAME_LENGTH + 1 DUP (0)
    glideSlopeLla PackedPosition <>
    glideSlopeQ17 DW 0
    dmeFlags DW 0
    dmeLla PackedPosition <>
VorInfo ENDS

AdfInfo STRUCT 4
    lla LATLONALT <>
    signalStrength DW 0
    ident DB IDENT_LENGTH + 1 DUP (0)
    stationName DB NAME_LENGTH + 1 DUP (0)
AdfInfo ENDS

ReceiverTable STRUCT
    nav1 DD ?
    nav2 DD ?
    adf DD ?
ReceiverTable ENDS
