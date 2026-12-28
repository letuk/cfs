TARGET=MAIN
IMAGE=MAIN.DLL
SOURCE=..\..\src\modules\MAIN
# Retail has no unused import thunks and shares identical external functions
# such as AcceptDialog, as LINK 5.0 does with /OPT:REF. The cumulus transfer
# routines are unreferenced assembler in retail and have to be requested.
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20930000 \
    /include:?TransferCumulus@@YGXAAUCumulusTransfer@@@Z \
    /include:?ImportCumulus@@YGGG_N@Z
LIBS=main.res msvcrt.lib kernel32.lib user32.lib gdi32.lib
LIB_DEPS=main.res

# Objects follow the retail address order of the subsystems.
OBJECTS= \
    linkage.obj \
    entry.obj \
    lifecycle.obj \
    application_dialogs.obj \
    axis_indicator.obj \
    atc_dialog.obj \
    text_tokens.obj \
    checklist_window.obj \
    overlay_menu.obj \
    clock_variables.obj \
    clock_dialog.obj \
    traffic_dialog.obj \
    autopilot_dialog.obj \
    aircraft_dialog.obj \
    sky_dialog.obj \
    area_dialog.obj \
    efis.obj \
    sky.obj \
    sky_data.obj \
    daylight.obj \
    cloud_seeds.obj \
    cloud_layers.obj \
    cloud_motion.obj \
    cloud_texture.obj \
    command_dispatch.obj \
    main_menu.obj \
    menu_state.obj \
    start_flight.obj \
    preferences.obj \
    logbook.obj \
    logbook_dialog.obj \
    logbook_read.obj \
    logbook_fields.obj \
    view_dialog.obj \
    radio_dialog.obj \
    performance_modes.obj \
    preferences_dialog.obj \
    hardware_dialog.obj \
    display_smoke.obj \
    startup.obj \
    frame_timing.obj \
    spot_view_dialog.obj \
    navigation_events.obj \
    station_search.obj \
    radio_instruments.obj \
    station_geometry.obj \
    vor_reception.obj \
    adf_marker.obj \
    station_queries.obj \
    weather_dialog.obj \
    weather_fields.obj \
    weather_validation.obj \
    weather_layers.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
# The bitmaps come from the local retail image and are not part of the sources.
RETAIL=..\..\original\Combat Flight Simulator\modules\MAIN.DLL
main.res: $(RES_DIR)\main.rc $(RES_DIR)\resource.h "$(RETAIL)" $(BUILD)\extract_resources.py $(BUILD)\MAIN.mak
    ..\..\.venv\Scripts\python.exe $(BUILD)\extract_resources.py "$(RETAIL)" resources --resource bitmap 101 notepad.bmp --resource bitmap 102 framed_parchment.bmp --resource bitmap 103 crumpled_paper.bmp
    rc /c65001 /i $(RES_DIR) /i resources /fo$@ $(RES_DIR)\main.rc
