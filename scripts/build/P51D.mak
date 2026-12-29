TARGET=P51D
IMAGE=P51d.gau
SOURCE=..\..\src\gauges\P51d
BASE=0x20fc0000

# The import table follows the strings of the gauges, so it was a second object.
OBJECTS= \
    P51D.obj \
    imports.obj

!include ..\..\scripts\build\gauges.mak
