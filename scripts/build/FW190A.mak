TARGET=FW190A
IMAGE=FW190a.gau
SOURCE=..\..\src\gauges\FW190a
BASE=0x20cb0000

# The import table follows the strings of the gauges, so it was a second object.
OBJECTS= \
    FW190A.obj \
    imports.obj

!include ..\..\scripts\build\gauges.mak
