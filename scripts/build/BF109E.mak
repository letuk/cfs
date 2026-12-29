TARGET=BF109E
IMAGE=BF109e.gau
SOURCE=..\..\src\gauges\BF109e
BASE=0x20b00000

# The import table follows the strings of the gauges, so it was a second object.
OBJECTS= \
    BF109E.obj \
    imports.obj

!include ..\..\scripts\build\gauges.mak
