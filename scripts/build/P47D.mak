TARGET=P47D
IMAGE=P47d.gau
SOURCE=..\..\src\gauges\P47d
BASE=0x20ec0000

# The import table follows the strings of the gauges, so it was a second object.
OBJECTS= \
    P47D.obj \
    imports.obj

!include ..\..\scripts\build\gauges.mak
