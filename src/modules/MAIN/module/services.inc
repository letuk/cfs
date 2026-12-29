; Callback tables of the modules that the assembler code calls, the shared simulator state and the
; import table. The offsets agree with include/fs6/fs6api.h, include/fs6/global.h, module/services.h
; and module/imports.h. Only the members in use are named.

FS6API STRUCT
    unknown0 DD 17 DUP (?)
    application_date_time_get DD ? ; +44h
    unknown48 DD 59 DUP (?)
    file_attributes_get DD ? ; +134h
    file_attributes_set DD ? ; +138h
    file_close DD ? ; +13ch
    unknown140 DD 2 DUP (?)
    file_create DD ? ; +148h
    unknown14c DD 12 DUP (?)
    file_open DD ? ; +17ch
    unknown180 DD ?
    file_path_make DD ? ; +184h
    unknown188 DD 5 DUP (?)
    file_read DD ? ; +19ch
    unknown1a0 DD ?
    file_size_get DD ? ; +1a4h
    unknown1a8 DD 2 DUP (?)
    file_write DD ? ; +1b0h
    unknown1b4 DD 22 DUP (?)
    memory_alloc DD ? ; +20ch
    unknown210 DD ?
    memory_free DD ? ; +214h
    memory_set DD ? ; +218h
    memory_copy DD ? ; +21ch
    unknown220 DD 32 DUP (?)
    resource_string_get DD ? ; +2a0h
FS6API ENDS

EventLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    addHandler DD ? ; +18h
    removeHandler DD ? ; +1ch
    postEvent DD ? ; +20h
EventLinkage ENDS

FacilityLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    unknown18 DD 2 DUP (?)
    nextSceneryRecord DD ? ; +20h
    findComStation DD ? ; +24h
    findNdbStation DD ? ; +28h
    findVorStation DD ? ; +2ch
    getMagneticVariation DD ? ; +30h
    unknown34 DD 9 DUP (?)
    setSearchBounds DD ? ; +58h
    unknown5c DD 2 DUP (?)
    latitudeToCell DD ? ; +64h
    cellToLatitude DD ? ; +68h
    longitudeToCell DD ? ; +6ch
    cellToLongitude DD ? ; +70h
FacilityLinkage ENDS

Graphics2DLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    unknown18 DD ?
    pixel DD ? ; +1ch
    unknown20 DD 5 DUP (?)
    line DD ? ; +34h
    unknown38 DD 12 DUP (?)
    selectColorTable DD ? ; +68h
    unknown6c DD 3 DUP (?)
    getColorEntry DD ? ; +78h
    unknown7c DD 2 DUP (?)
    setFog DD ? ; +84h
    unknown88 DD 14 DUP (?)
    lockTexture DD ? ; +0c0h
    unlockTexture DD ? ; +0c4h
Graphics2DLinkage ENDS

Graphics3DLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    unknown18 DD ?
    runScenery DD ? ; +1ch
    drawScenery DD ? ; +20h
    unknown24 DD 3 DUP (?)
    queueObject DD ? ; +30h
    unknown34 DD 2 DUP (?)
    getVertices DD ? ; +3ch
Graphics3DLinkage ENDS

SoundLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    unknown18 DD 11 DUP (?)
    control DD ? ; +44h
SoundLinkage ENDS

UtilityLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    squareRoot64 DD ? ; +18h
    unknown1c DD 4 DUP (?)
    sinCos DD ? ; +2ch
    unknown30 DD 3 DUP (?)
    angle DD ? ; +3ch
    unknown40 DD ?
    metersToLongitude DD ? ; +44h
    longitudeToMeters DD ? ; +48h
    unknown4c DD ?
    convertPosition24 DD ? ; +50h
    unknown54 DD 2 DUP (?)
    random DD ? ; +5ch
    unknown60 DD ?
    addPositions DD ? ; +64h
    subtractPositions DD ? ; +68h
    copyPosition DD ? ; +6ch
    equalPositions DD ? ; +70h
    shiftRight48 DD ? ; +74h
    transferFields DD ? ; +78h
UtilityLinkage ENDS

WindowLinkage STRUCT
    header DD 6 DUP (?) ; FS6LINK
    unknown18 DD 28 DUP (?)
    listWindows DD ? ; +88h
WindowLinkage ENDS

GLOBAL STRUCT
    unknown0 DD 8 DUP (?)
    ground_alt DD ? ; +20h
    unknown24 DD 65 DUP (?)
    logflag DD ? ; +128h
    unknown12c DD 65 DUP (?)
    logbook_time_day DW ? ; +230h
    logbook_time_instrument DW ? ; +232h
    logbook_time_night DW ? ; +234h
    unknown236 DB 2 DUP (?)
    clock_hour DB ? ; +238h
    clock_minute DB ? ; +239h
    clock_second DB ? ; +23ah
    unknown23b DB ?
    zulu_hour DD ? ; +23ch
    zulu_minute DD ? ; +240h
    zulu_day DW ? ; +244h
    zulu_year DW ? ; +246h
    sysclock_check DW ? ; +248h
    dst_active_flag DW ? ; +24ah
    time_zone_ofs DW ? ; +24ch
    season_cycl DW ? ; +24eh
    unknown250 DD 4 DUP (?)
    elapsed_seconds UIF64 <> ; +260h
    unknown268 DD ?
    pause_flag DD ? ; +26ch
    unknown270 DB 12h DUP (?)
    strobe_flash DB ? ; +282h
    unknown283 DB 1dh DUP (?)
    magvar DW ? ; +2a0h
    unknown2a2 DB 6 DUP (?)
    tick18 DW ? ; +2a8h
    frame_fract DW ? ; +2aah
    frame_count DD ? ; +2ach
    unknown2b0 DD 10 DUP (?)
    color_var DD ? ; +2d8h
    unknown2dc DD 11 DUP (?)
    scale_factor DD ? ; +308h
    unknown30c DD 10 DUP (?)
    adf_freq DW ? ; +334h
    com_freq DW ? ; +336h
    nav1_freq DW ? ; +338h
    nav2_freq DW ? ; +33ah
    unknown33c DB 2 DUP (?)
    adf_ext_freq DW ? ; +33eh
    unknown340 DB 0dh DUP (?)
    fs_clamp DB ? ; +34dh
    unknown34e DB 1ah DUP (?)
    loc_conflict DD ? ; +368h
    unknown36c DD ?
    vor_info_ptr DD ? ; +370h
    get_vor DB ? ; +374h
    get_adf DB ? ; +375h
    get_com DB ? ; +376h
    unknown377 DB ?
    get_magvar DD ? ; +378h
    generate_horizon DD ? ; +37ch
    sky_textured DD ? ; +380h
    unknown384 DD 8 DUP (?)
    gndcol DD ? ; +3a4h
    unknown3a8 DD 9 DUP (?)
    far_scan_bound BOUNDBOX <> ; +3cch
    unknown3dc DD 20 DUP (?)
    database_reinterrogate DW ? ; +42ch
    unknown42e DB 12eh DUP (?)
    plane0time LATLONALTTPO <> ; +55ch
    unknown584 DD 10 DUP (?)
    visual_time LATLONALTTPO <> ; +5ach
    unknown5d4 DD 10 DUP (?)
    axis_cycl DW ? ; +5fch
    unknown5fe DB 1a6h DUP (?)
    aircraft_markers_available DD ? ; +7a4h
    unknown7a8 DD 40 DUP (?)
    land_me DD ? ; +848h
    unknown84c DD ?
    landme_vars LANDME_VARIABLES <> ; +850h
    unknown87c DD 171 DUP (?)
    light_source_x DD ? ; +0b28h
    light_source_y DD ? ; +0b2ch
    light_source_z DD ? ; +0b30h
    shadow_density DW ? ; +0b34h
    unknownb36 DB 2 DUP (?)
    seed8_lat FIXED48 <> ; +0b38h
    seed8_lon FIXED48 <> ; +0b40h
    seed8_alt FIXED48 <> ; +0b48h
    seed8_scale DD ? ; +0b50h
    moonlight_sky DW ? ; +0b54h
    unknownb56 DB 1ah DUP (?)
    pp_nav DB ? ; +0b70h
    unknownb71 DB 3bh DUP (?)
    marker_beacon_inner DW ? ; +0bach
    marker_beacon_middle DW ? ; +0baeh
    marker_beacon_outer DW ? ; +0bb0h
    unknownbb2 DD 26 DUP (?)
    sim_speed DW ? ; +0c1ah
    unknownc1c DD ?
    clock_readout DB 9 DUP (?) ; +0c20h
    dme1_dst DB 5 DUP (?) ; +0c29h
    dme1_spd DB 5 DUP (?) ; +0c2eh
    dme2_dst DB 5 DUP (?) ; +0c33h
    dme2_spd DB 5 DUP (?) ; +0c38h
    unknownc3d DB 6 DUP (?)
    dme1_update DB ? ; +0c43h
    unknownc44 DD ?
    vor1_needle DB ? ; +0c48h
    vor1_gs_needle DB ? ; +0c49h
    vor1_back_course_flags DB ? ; +0c4ah
    vor1_tf_flag DB ? ; +0c4bh
    vor1_gs_flag DB ? ; +0c4ch
    unknownc4d DB ?
    vor1_obi DW ? ; +0c4eh
    nav1_vorrad DW ? ; +0c50h
    unknownc52 DB 7 DUP (?)
    vor2_needle DB ? ; +0c59h
    vor2_back_course_flags DB ? ; +0c5ah
    vor2_tf_flag DB ? ; +0c5bh
    vor2_gs_flag DB ? ; +0c5ch
    unknownc5d DB ?
    vor2_obi DW ? ; +0c5eh
    nav2_vorrad DW ? ; +0c60h
    unknownc62 DD 2 DUP (?)
    adf_needle DW ? ; +0c6ah
    unknownc6c DD 8 DUP (?)
    txtr_seg DD ? ; +0c8ch
    texture_flag DW ? ; +0c90h
    unknownc92 DB 2 DUP (?)
    texture_ix DD ? ; +0c94h
    unknownc98 DD ?
    texture_iz DD ? ; +0c9ch
    unknownca0 DD 5 DUP (?)
    image_quality DW ? ; +0cb4h
    texture_avail DW ? ; +0cb6h
    unknowncb8 DB 2 DUP (?)
    brightness DW ? ; +0cbah
    unknowncbc DB 1ah DUP (?)
    haze_height DW ? ; +0cd6h
    unknowncd8 DD ?
    visual_position XYZ32 <> ; +0cdch
    unknownce8 DD 11 DUP (?)
    shadow_draw_enable_master DD ? ; +0d14h
    xfrm_zoom DW ? ; +0d18h
    xfrm_zoom_c DW ? ; +0d1ah
    unknownd1c DD 12 DUP (?)
    rbias DD ? ; +0d4ch
    unknownd50 DB 6eh DUP (?)
    map_view DW ? ; +0dbeh
    unknowndc0 DD 29 DUP (?)
    clodb1 DW ? ; +0e34h
    unknowne36 DB 16h DUP (?)
    efis_altit DW ? ; +0e4ch
    efis_density DW ? ; +0e4eh
    efis_depth DW ? ; +0e50h
    efis_init_flag DW ? ; +0e52h
    efis_mode DW ? ; +0e54h
    efis_navaid DW ? ; +0e56h
    efis_type DW ? ; +0e58h
    visual_cloud_1 VISUALCLOUD <> ; +0e5ah
    visual_cloud_2 VISUALCLOUD <> ; +0e62h
    visual_cloud_cumulus VISUALCUMULUS <> ; +0e6ah
    cloud_thickness DW ? ; +0e72h
    cloud_whisping DW ? ; +0e74h
    inside_clouds DW ? ; +0e76h
    average_visib_filtered VISIBDEF <> ; +0e78h
    average_visib VISIBDEF <> ; +0e7ah
    unknowne7c DB 0eh DUP (?)
    average_clouds CLOUDS_DEF <> ; +0e8ah
    unknownea2 DD 6 DUP (?)
    average_winds WINDS_DEF <> ; +0ebah
    unknownee8 DD 6 DUP (?)
    inside_a_cloud DW ? ; +0f00h
    unknownf02 DD 148 DUP (?)
    weather_deviation DW ? ; +1152h
    unknown1154 DD 2 DUP (?)
    synchronize_clouds DW ? ; +115ch
    time_of_day_master DW ? ; +115eh
    unknown1160 DD ?
    preferred_span DW ? ; +1164h
    unknown1166 DB 22h DUP (?)
    pcurrent_viewblock DD ? ; +1188h
    unknown118c DD 75 DUP (?)
    sky_redness DW ? ; +12b8h
    unknown12ba DB 2 DUP (?)
    g2d_flags DD ? ; +12bch
GLOBAL ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ?
ImportState ENDS

MainImports STRUCT
    api ImportLink <>
    global ImportState <> ; +8
    unknown10 ImportLink 6 DUP (<>)
    events ImportLink <> ; +40h
    unknown48 ImportLink 4 DUP (<>)
    facilities ImportLink <> ; +68h
    unknown70 ImportLink <>
    graphics2d ImportLink <> ; +78h
    graphics3d ImportLink <> ; +80h
    unknown88 ImportLink 5 DUP (<>)
    sound ImportLink <> ; +0b0h
    utilities ImportLink <> ; +0b8h
    unknownc0 ImportLink <>
    windows ImportLink <> ; +0c8h
    terminator ImportLink <>
MainImports ENDS
