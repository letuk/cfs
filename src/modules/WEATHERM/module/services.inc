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

LATLONALTPBH STRUCT
    lat FIXED48 <>
    lon FIXED48 <>
    alt FIXED48 <>
    pitch DD ?
    bank DD ?
    heading DD ?
LATLONALTPBH ENDS

LATLONALTTPO STRUCT
    time DD ?
    llapbh LATLONALTPBH <>
LATLONALTTPO ENDS

VISUALCLOUD STRUCT
    altitude DW ?
    height DW ?
    density DW ?
    active DW ?
VISUALCLOUD ENDS

VISUALCUMULUS STRUCT
    altitude DW ?
    density DW ?
    active DW ?
    thick DW ?
VISUALCUMULUS ENDS

VISIBDEF STRUCT
    visib DW ?
VISIBDEF ENDS

CLOUDS_DEF STRUCT
    up_cloud_top DW ?
    up_cloud_bot DW ?
    up_cloud_cover DW ?
    up_cloud_dev DW ?
    low_cloud_top DW ?
    low_cloud_bot DW ?
    low_cloud_cover DW ?
    low_cloud_dev DW ?
    thunder_top DW ?
    thunder_bot DW ?
    thunder_cover DW ?
    thunder_dev DW ?
CLOUDS_DEF ENDS

TEMP_PRES_DEF STRUCT
    tmp_up_alt DW ?
    tmp_up_temp DW ?
    tmp_mid_alt DW ?
    tmp_mid_temp DW ?
    tmp_low_alt DW ?
    tmp_low_temp DW ?
    tmp_surf_alt DW ?
    tmp_surf_temp DW ?
    tmp_variation DW ?
    tmp_range DW ?
    barom_pressure DW ?
    barom_drift DW ?
TEMP_PRES_DEF ENDS

WINDS_DEF STRUCT
    wnd_up_top DW ?
    wnd_up_bot DW ?
    wnd_up_vel DW ?
    wnd_up_dir DW ?
    wnd_up_turb DW ?
    wnd_up_type DW ?
    wnd_mid_top DW ?
    wnd_mid_bot DW ?
    wnd_mid_vel DW ?
    wnd_mid_dir DW ?
    wnd_mid_turb DW ?
    wnd_mid_type DW ?
    wnd_low_top DW ?
    wnd_low_bot DW ?
    wnd_low_vel DW ?
    wnd_low_dir DW ?
    wnd_low_turb DW ?
    wnd_low_type DW ?
    wnd_surf_depth DW ?
    wnd_surf_vel DW ?
    wnd_surf_dir DW ?
    wnd_surf_turb DW ?
    wnd_surf_type DW ?
WINDS_DEF ENDS

CLOUDS51_DEF STRUCT
    up_cloud_type DW ?
    up_charact DW ?
    up_turb DW ?
    low_cloud_type DW ?
    low_charact DW ?
    low_turb DW ?
    thunder_cloud_type DW ?
    thunder_charact DW ?
    thunder_turb DW ?
CLOUDS51_DEF ENDS

LOCAL_AREA_DESCRIPT STRUCT
    local_active DW ?
    padding02 DW ?
    local_begin_lat FIXED48 <>
    local_begin_lon FIXED48 <>
    local_end_lat FIXED48 <>
    local_end_lon FIXED48 <>
    local_width DD ?
    local_transition DD ?
    local_course DW ?
    local_speed DW ?
    local_auto_clouds DW ?
    local_auto_winds DW ?
    local_auto_fronts DW ?
    local_auto_turb DW ?
    local_center_lat FIXED48 <>
    local_center_lon FIXED48 <>
    local_angle DW ?
    padding74 DW ?
    local_north_dz DD ?
    local_global_mix DW ?
    local_name DB 32 DUP (?)
    padding114 DW ?
LOCAL_AREA_DESCRIPT ENDS

GLOBAL STRUCT
    reserved0 DB 20h DUP (?)
    ground_alt DD ?
    reserved24 DB (238h - 24h) DUP (?)
    clock_hour DB ?
    clock_minute DB ?
    reserved23a DB (2a0h - 23ah) DUP (?)
    magvar DW ?
    reserved2a2 DB (55ch - 2a2h) DUP (?)
    plane0time LATLONALTTPO <>
    reserved584 DB (0c1ah - 584h) DUP (?)
    sim_speed DW ?
    reservedc1c DB (0e5ah - 0c1ch) DUP (?)
    visual_cloud_1 VISUALCLOUD <>
    visual_cloud_2 VISUALCLOUD <>
    visual_cloud_cumulus VISUALCUMULUS <>
    reservede72 DB 8 DUP (?)
    average_visib VISIBDEF <>
    ambient_temp_degC DW ?
    ambient_pres_mbar DW ?
    ambient_wind_vel DW ?
    ambient_wind_dir DW ?
    ambient_winde DW ?
    ambient_windn DW ?
    ambient_winda DW ?
    average_clouds CLOUDS_DEF <>
    average_temp_pres TEMP_PRES_DEF <>
    average_winds WINDS_DEF <>
    average_clouds_51 CLOUDS51_DEF <>
    in_cloud_turb DW ?
    in_cloud_type DW ?
    in_cloud_charact DW ?
    reservedf00 DB 2 DUP (?)
    global_auto_clouds DB ?
    global_auto_winds DB ?
    reservedf04 DB 8 DUP (?)
    global_clouds CLOUDS_DEF <>
    global_temp_pres TEMP_PRES_DEF <>
    global_winds WINDS_DEF <>
    global_clouds_51 CLOUDS51_DEF <>
    global_visib VISIBDEF <>
    paddingf7e DW ?
    local1_area_def LOCAL_AREA_DESCRIPT <>
    local1_clouds CLOUDS_DEF <>
    local1_temp_pres TEMP_PRES_DEF <>
    local1_winds WINDS_DEF <>
    local1_clouds_51 CLOUDS51_DEF <>
    local1_visib VISIBDEF <>
    padding1066 DW ?
    local2_area_def LOCAL_AREA_DESCRIPT <>
    local2_clouds CLOUDS_DEF <>
    local2_temp_pres TEMP_PRES_DEF <>
    local2_winds WINDS_DEF <>
    local2_clouds_51 CLOUDS51_DEF <>
    local2_visib VISIBDEF <>
    reserved114e DW 2 DUP (?)
    weather_deviation DW ?
    weather_ptr DD ?
    weather_turb DB ?
    weather_window DB ?
    wind_updraft DB ?
    padding115b DB ?
GLOBAL ENDS

EventLinkage STRUCT
    reserved0 DD 6 DUP (?)
    addHandler DD ?
    removeHandler DD ?
EventLinkage ENDS

MainLinkage STRUCT
    reserved0 DD 24 DUP (?)
    updateCloudTextures DD ?
MainLinkage ENDS

UtilityLinkage STRUCT
    reserved0 DD 6 DUP (?)
    squareRoot64 DD ?
    squareRoot32 DD ?
    squareRoot16 DD ?
    multiplyFixed48 DD ?
    vectorLength DD ?
    sinCos DD ?
    divideFixed48 DD ?
    rotatePoint DD ?
    arcSine DD ?
    vectorAngle DD ?
    shortMetersToLongitude DD ?
    metersToLongitude DD ?
    longitudeToMeters DD ?
    rotateVector DD ?
    convertPosition24 DD ?
    comparePositions DD ?
    comparePoints DD ?
    random DD ?
    random32 DD ?
    addPositions DD ?
    subtractPositions DD ?
    copyPosition DD ?
    equalPositions DD ?
    shiftRight48 DD ?
    transferFields DD ?
    readDialogFields DD ?
    writeDialogFields DD ?
    findFiles DD ?
    findFlights DD ?
    longerText DD ?
    directoryExists DD ?
    showMessage DD ?
    showProgress DD ?
    closeProgress DD ?
    roundToInteger DD ?
    roundToUnsigned DD ?
    randomFraction DD ?
    doubleToLongitude DD ?
    longitudeToDouble DD ?
    doubleToLatitude DD ?
    latitudeToDouble DD ?
    getPositionOffset DD ?
    movePosition DD ?
    binaryToRadians DD ?
    radiansToBinary DD ?
    buildRotationMatrix DD ?
    rotateByMatrix DD ?
    rotateByInverse DD ?
    getVectorRotation DD ?
    positionToRadians DD ?
    getDistance DD ?
    getDirection DD ?
    getGreatCircle DD ?
    loadVariables DD ?
    saveVariables DD ?
    loadVariable DD ?
    saveVariable DD ?
    readValue DD ?
    writeValue DD ?
    convertName DD ?
    calculateChecksum DD ?
    compress1 DD ?
    compress2 DD ?
    decompress1 DD ?
    decompress2 DD ?
UtilityLinkage ENDS

Graphics3DLinkage STRUCT
    reserved0 DD 8 DUP (?)
    getPosition DD ?
    reserved24 DD 13 DUP (?)
    queryGround DD ?
Graphics3DLinkage ENDS

ImportRecordLink STRUCT
    module DD ?
    link DD ?
ImportRecordLink ENDS

ImportRecordState STRUCT
    module DD ?
    state DD ?
ImportRecordState ENDS

WeatherImports STRUCT
    api ImportRecordLink <>
    global ImportRecordState <>
    events ImportRecordLink <>
    flights ImportRecordLink <>
    graphics3D ImportRecordLink <>
    main ImportRecordLink <>
    utility ImportRecordLink <>
    terminator ImportRecordLink <>
WeatherImports ENDS
