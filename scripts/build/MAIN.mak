TARGET=MAIN
IMAGE=MAIN.DLL
SOURCE=..\..\src\modules\MAIN
# Retail has no unused import thunks and shares identical external functions
# such as AcceptDialog, as LINK 5.0 does with /OPT:REF.
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20930000
LIBS=main.res msvcrt.lib kernel32.lib user32.lib gdi32.lib
LIB_DEPS=main.res

# Objects follow the retail address order. Nine of them are assembler.
OBJECTS= \
    linkage.obj \
    entry.obj \
    lifecycle.obj \
    application_dialogs.obj \
    axis_lines.obj \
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
    efis_path.obj \
    sky_clouds.obj \
    textured_clouds.obj \
    command_dispatch.obj \
    main_menu.obj \
    menu_state.obj \
    start_flight.obj \
    preferences.obj \
    logbook.obj \
    logbook_dialog.obj \
    flight_time.obj \
    flight_log.obj \
    view_dialog.obj \
    radio_dialog.obj \
    performance_modes.obj \
    preferences_dialog.obj \
    hardware_dialog.obj \
    smoke_model.obj \
    display_smoke.obj \
    startup.obj \
    frame_timing.obj \
    system_clock.obj \
    clock_advance.obj \
    spot_view_dialog.obj \
    radio_navigation.obj \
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
