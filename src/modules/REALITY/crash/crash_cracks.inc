; Coordinates are in 1/256 of the view width and height.
CrackPoint STRUCT
    x DW ?
    y DW ?
CrackPoint ENDS

PEN_UP EQU 8000h
COORD_MASK EQU 7fffh
VIEW_MAP EQU 1
COCKPIT EQU 0
FULL_INTENSITY EQU 0ffffh
DARK_EDGE EQU 0
LIGHT_EDGE EQU 15
VIEW_SHIFT EQU 8
