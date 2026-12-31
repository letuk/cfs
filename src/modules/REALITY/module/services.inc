; Offsets from fs6/global.h, app_window.h, view_block.h and module/services.h.
GLOBAL STRUCT
    reserved0 DB 24 DUP (?)
    sysmode DW ?
    reserved1a DB 578 DUP (?)
    elapsed_1hz_sync DD ?
    reserved260 DB 20 DUP (?)
    sim_disabled DD ?
    reserved278 DB 8 DUP (?)
    panel_lights DB ?
    reserved281 DB 51 DUP (?)
    ground_velocity DD ?
    airspeed_true DD ?
    reserved2bc DB 12 DUP (?)
    vertical_speed DD ?
    reserved2cc DB 12 DUP (?)
    color_var DD ?
    reserved2dc DB 80 DUP (?)
    repair_refuel DW ?
    reserved32e DB 2 DUP (?)
    repair_refuel_counter DD ?
    reserved334 DB 24 DUP (?)
    emergency DB ?
    fs_clamp DB ?
    reserved34e DB 10 DUP (?)
    reliability_sense DW ?
    panel_light_burnout DB ?
    reserved35b DB 633 DUP (?)
    slew_active DW ?
    reserved5d6 DB 74 DUP (?)
    replay_record_ptr DD ?
    reserved624 DB 312 DUP (?)
    demo_rec_run DD ?
    reserved760 DB 200 DUP (?)
    crash_model_available DD ?
    crash_cycl DW ?
    crash_flag DW ?
    crash_type DD ?
    crash_seq DB ?
    reserved835 DB 3 DUP (?)
    crash_protector DD ?
    crash_cracks DB ?
    reserved83d DB 1 DUP (?)
    crash_vertical_speed DW ?
    crash_airspeed_true DW ?
    crash_aircraft_damage DW ?
    reserved844 DB 2 DUP (?)
    crash_with_other DW ?
    reserved848 DB 732 DUP (?)
    sound_master DD ?
    reservedb28 DB 60 DUP (?)
    pp_adf DB ?
    pp_air DB ?
    pp_altim DB ?
    pp_attitude DB ?
    pp_com DB ?
    pp_compass DB ?
    pp_elect DB ?
    pp_engine DB ?
    pp_fuel_ind DB ?
    pp_heading DB ?
    pp_vert_vel DB ?
    pp_xpndr DB ?
    pp_nav DB ?
    pp_pitot DB ?
    pp_turn_coord DB ?
    pp_vacuum DB ?
    reservedb74 DB 208 DUP (?)
    realism_sense DW ?
    realism_systems DW ?
    reservedc48 DB 122 DUP (?)
    lcolor_intensity DW ?
    reservedcc4 DB 1216 DUP (?)
    pcurrent_awind DD ?
    pcurrent_viewblock DD ?
GLOBAL ENDS

VIEWBLOCK STRUCT
    size_x DD ?
    bias_x DD ?
    size_y DD ?
    bias_y DD ?
    view_type DD ?
    view_mode DD ?
VIEWBLOCK ENDS

AWIND STRUCT
    window_title DD ?
    window_type DD ?
    reserved8 DB 120 DUP (?)
    offscreen DB 32 DUP (?)
AWIND ENDS

FS6API STRUCT
    reserved0 DD 15 DUP (?)
    application_event DD ?
    reserved40 DD 152 DUP (?)
    resource_string_get DD ?
FS6API ENDS

AiPlayerLinkage STRUCT
    reserved0 DD 68 DUP (?)
    handleCrash DD ?
AiPlayerLinkage ENDS

EventLinkage STRUCT
    reserved0 DD 6 DUP (?)
    addHandler DD ?
    remove DD ?
    post DD ?
EventLinkage ENDS

ControlLinkage STRUCT
    reserved0 DD 23 DUP (?)
    setControl DD ?
ControlLinkage ENDS

Graphics2DLinkage STRUCT
    reserved0 DD 13 DUP (?)
    drawLine DD ?
Graphics2DLinkage ENDS

MainLinkage STRUCT
    reserved0 DD 12 DUP (?)
    disableMenus DD ?
    enableMenus DD ?
MainLinkage ENDS

SoundLinkage STRUCT
    reserved0 DD 17 DUP (?)
    control DD ?
SoundLinkage ENDS

UtilityLinkage STRUCT
    reserved0 DD 23 DUP (?)
    random DD ?
    random32 DD ?
UtilityLinkage ENDS

WindowLinkage STRUCT
    reserved0 DD 24 DUP (?)
    setViewMode DD ?
WindowLinkage ENDS

MessageLinkage STRUCT
    reserved0 DD 6 DUP (?)
    show DD ?
MessageLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

RealityImports STRUCT
    api ImportLink <>
    global ImportLink <>
    aiPlayer ImportLink <>
    events ImportLink <>
    controls ImportLink <>
    demo ImportLink <>
    flight ImportLink <>
    graphics2D ImportLink <>
    main ImportLink <>
    numeric ImportLink <>
    sound ImportLink <>
    utility ImportLink <>
    windows ImportLink <>
    messages ImportLink <>
    terminator ImportLink <>
RealityImports ENDS
