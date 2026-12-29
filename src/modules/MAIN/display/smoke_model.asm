; Template of the smoke quads, data only. display_smoke.c copies it for every segment of a
; trail and changes the copies.
;
; This was an assembler object: display_smoke.c subtracts the addresses of its three
; symbols, and VC5 cannot place the second one at +42h.

INCLUDE module\common.inc

FIRST_CORNER EQU 0a5h
HALF_WIDTH EQU 950h
HALF_HEIGHT EQU 3000h

.data

PUBLIC g_smokeModel, g_smokeModelShape, g_smokeModelEnd

; Places the quad at the segment of the trail, which is the base of the variables.
; GLOBAL: MAIN 0x20950150
g_smokeModel LABEL WORD
    BglBegin
    BglPosition LATLONALTTPO.lla, 0, 11, placed
    BglScale 6, 0, 0, placed
    BglCallTurned turnedQuad, LATLONALTTPO.pbh
placed LABEL WORD
    BglSharedVariables
    BglReturn

turnedQuad LABEL WORD
    BglCallMoved quad, 0, 0, 3000h, 0, 0, 0, 0, 0, 0
    BglReturn

quad LABEL WORD
    BglPoints FIRST_CORNER, 4

; Part that depends on the trail: the corners and the name of the texture.
; GLOBAL: MAIN 0x20950192
g_smokeModelShape LABEL BglVertex
        BglXyz -HALF_WIDTH, HALF_HEIGHT, 0
        BglXyz -HALF_WIDTH, -HALF_HEIGHT, 0
        BglXyz HALF_WIDTH, -HALF_HEIGHT, 0
        BglXyz HALF_WIDTH, HALF_HEIGHT, 0
    BglTextureFile "smoke2  .r8 ", 0, 0, 0, 0
    BglSharedVariables
    BglTestMask SHARED_texture_avail, 1, untextured
    BglHaze 3
    BglTexturedPolygon 4, 0, 0, 7ff4h, 0
        BglTexturePoint FIRST_CORNER, 0, 0
        BglTexturePoint FIRST_CORNER + 1, 0, 256
        BglTexturePoint FIRST_CORNER + 2, 256, 256
        BglTexturePoint FIRST_CORNER + 3, 256, 0
untextured LABEL WORD
    BglReturn

; GLOBAL: MAIN 0x209501fa
g_smokeModelEnd LABEL BYTE

END
