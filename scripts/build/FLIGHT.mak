TARGET=FLIGHT
IMAGE=FLIGHT.DLL
SOURCE=..\..\src\modules\FLIGHT
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20750000
LIBS=msvcrt.lib kernel32.lib user32.lib

# Objects follow the retail address order of the subsystems.
OBJECTS= \
    linkage.obj \
    entry.obj \
    lifecycle.obj \
    create_flight_dialog.obj \
    save_flight_dialog.obj \
    select_flight_dialog.obj \
    situation_conversion.obj \
    flight_file.obj \
    flight_sections.obj \
    flight_variables.obj \
    flight_titles.obj \
    flight_override.obj

!include ..\..\scripts\build\common.mak
