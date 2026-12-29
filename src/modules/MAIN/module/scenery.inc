; Commands of the scenery language (BGL) that the module builds itself.
;
; G3D.DLL executes them. Its table at 0x208b82c0 holds the function and the size of each
; command. The operands below follow these functions, the names are reconstructions.
;
; - A command is a word with its number, followed by word operands. Coordinates are x (east),
;   y (up) and z (north) in units of the current scale.
; - Displacements count from the command word, so all targets are labels in the same table.
; - A variable operand is an offset from the base that BglVariables selects. With
;   BglSharedVariables it is a number instead, which G3D.DLL maps to a member of GLOBAL.
; - Points are kept in a table until a later command replaces them. Polygons use their index.

; Numbers of the shared variables, named after the member of GLOBAL.
SHARED_map_view EQU 286h
SHARED_ground_texture EQU 340h
SHARED_texture_avail EQU 348h
SHARED_visual_position EQU 37ch ; Six words, two for each coordinate
SHARED_xfrm_zoom EQU 9e0h
SHARED_xfrm_zoom_c EQU 9e4h
SHARED_sky_textured EQU 19b4h
SHARED_gradient_horizon EQU 19bah
SHARED_texture_quality EQU 1ec8h
SHARED_seed8 EQU 226ah ; Position, seed8_lat to seed8_alt

BGL_ALL_BITS EQU 0ffffh
BGL_FULL_BRIGHTNESS EQU 7fffh
BGL_NOT_LOADED EQU 8000h ; Slot of a texture

; Layout of the commands that the code changes.
BglValueCommand STRUCT 2
    number DW ?
    value DW ? ; Color or brightness
BglValueCommand ENDS

BglScaledPositionCommand STRUCT 2
    number DW ?
    displacement DW ?
    range DW ?
    radius DW ?
    cache DW ?
    metersPerUnit DD ? ; 16 fraction bits
    position DW ?
BglScaledPositionCommand ENDS

BglVertex STRUCT 2
    x DW ?
    y DW ?
    z DW ?
BglVertex ENDS

; Flow

; Start of a drawing. No effect.
BglBegin MACRO
    DW 76h
ENDM

BglReturn MACRO
    DW 22h
ENDM

BglCall MACRO target
    LOCAL command
command DW 23h, target - command
ENDM

BglJump MACRO target
    LOCAL command
command DW 0dh, target - command
ENDM

; Continues if one of the bits is set.
BglTestMask MACRO variable, bits, otherwise
    LOCAL command
command DW 39h, otherwise - command, variable, bits
ENDM

; Continues if the signed variable lies in the range.
BglTestRange MACRO variable, minimum, maximum, otherwise
    LOCAL command
command DW 24h, otherwise - command, variable, minimum, maximum
ENDM

; Calls a function of this module without arguments.
BglNative MACRO function
    DW 8ch
    DD OFFSET function
ENDM

; Variables

BglVariables MACRO base
    DW 89h
    DD OFFSET base
ENDM

BglSharedVariables MACRO
    DW 48h, 0
ENDM

BglSetWord MACRO variable, value
    DW 26h, variable, value
ENDM

; Copies between two shared variables.
BglCopyShared MACRO target, source
    DW 4fh, target, source
ENDM

; Copies a variable of the selected base to a shared variable.
BglCopyToShared MACRO target, source
    DW 4dh, target, source
ENDM

; Position

; Moves the origin to a LATLONALT. Jumps if the place is out of range (in meters, 0 for any)
; or if a sphere of the radius around it is outside of the view (0 for no test).
BglPosition MACRO position, range, radius, invisible
    LOCAL command
command DW 3ah, invisible - command, range, radius, 0, position
ENDM

; The same with a scale: meters per unit with 16 fraction bits.
BglScaledPosition MACRO position, scale, range, radius, invisible
    LOCAL command
command DW 4ch, invisible - command, range, radius, 0
    DD scale
    DW position
ENDM

; Scale of 2 to the power of a number below 32. The other operands are those of BglPosition.
BglScale MACRO exponent, range, radius, invisible
    LOCAL command
command DW 34h, invisible - command, range, radius, exponent
ENDM

; Calls commands with a moved and turned origin. Each angle has a constant and a variable
; part, 0 for no variable.
BglCallMoved MACRO target, x, y, z, pitch, pitchVariable, bank, bankVariable, heading, headingVariable
    LOCAL command
command DW 46h, target - command, x, y, z
    DW pitch, pitchVariable, bank, bankVariable, heading, headingVariable
ENDM

; Calls commands with the origin turned by a PBH32.
BglCallTurned MACRO target, attitude
    LOCAL command
command DW 3bh, target - command, attitude
ENDM

; Points

BglPoint MACRO index, x, y, z
    DW 0eh, index, x, y, z
ENDM

; Point with a shade between 0 and 0FFFFh for BglShadedPolygon.
BglShadedPoint MACRO index, shade, x, y, z
    DW 11h, index, shade, x, y, z
ENDM

; Header of a list of points with ascending indices. A BglXyz follows for each point.
BglPoints MACRO first, count
    DW 1ah, first, count
ENDM

BglXyz MACRO x, y, z
    DW x, y, z
ENDM

; Surfaces

; Opens a surface without texture.
BglSurface MACRO
    DW 5
ENDM

; Edge through the points and end of the open surface.
BglEdge MACRO first, others:VARARG
    DW 0fh, first
    FOR point, <others>
        DW 10h, point
    ENDM
    DW 8
ENDM

BglPolygon MACRO points:VARARG
    BglSurface
    BglEdge points
ENDM

; Blends the color between the shades of the points.
BglShadedPolygon MACRO first, others:VARARG
    DW 9, 12h, first
    FOR point, <others>
        DW 13h, point
    ENDM
    DW 0ch
ENDM

; Polygon with the normal vector and its distance to the origin. A BglTexturePoint follows
; for each corner.
BglTexturedPolygon MACRO count, normalX, normalY, normalZ, distance
    DW 20h, count, normalX, normalY, normalZ
    DD distance
ENDM

BglTexturePoint MACRO index, u, v
    DW index, u, v
ENDM

; Colors and textures

; Colors have the kind in the high byte: 69h for the environment, 0F0h for the palette.
; G3D.DLL treats the first two commands alike.
BglSurfaceColor MACRO color
    DW 14h, color
ENDM

BglShadedColor MACRO color
    DW 50h, color
ENDM

; Also resets the brightness to the maximum.
BglBrightColor MACRO color
    DW 52h, color
ENDM

BglBrightness MACRO brightness
    DW 30h, brightness
ENDM

; Transparency of the haze, GLOBAL.haze_factor. The table value is the high byte.
BglHaze MACRO level
    DW 1eh, level
ENDM

BglAntiAlias MACRO enabled
    DW 81h, enabled
ENDM

BglTextures MACRO enabled
    DW 17h, enabled
ENDM

; Selects a file and opens a textured surface. G3D.DLL keeps its slot in the first operand.
; The coordinates are the origin of the texture.
BglTextureFile MACRO filename, slot, x, y, z
    DW 18h, slot, x, y, z
    DB filename, 0, 0
ENDM

; The same without flags for the texture.
BglTexture MACRO filename, slot, x, y, z
    DW 8dh
    DD 0
    BglTextureFile <filename>, slot, x, y, z
ENDM

BglPalette MACRO filename
    DW 19h
    DB filename, 0, 0
ENDM

; Entry of the point table of G3D.DLL, Graphics3DLinkage.getVertices.
BglTablePoint STRUCT
    x DD ?
    y DD ?
    z DD ?
    clipCodes DW ?
    shade DW ?
BglTablePoint ENDS
