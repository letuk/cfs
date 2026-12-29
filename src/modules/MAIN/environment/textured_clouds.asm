; Textured clouds near the aircraft and the test whether the viewer is inside of them.
;
; The texture of a layer is a density map with 256 by 256 cells, moved by the wind. Every cell
; above a threshold becomes a block with one of four heights. The grid shows 33 by 33 cells
; around the viewer and is drawn from the outside to the center.

INCLUDE module\common.inc
INCLUDE environment\sky_definitions.inc
INCLUDE environment\textured_definitions.inc

EXTERNDEF g_lowerCloud:LATLONALT, g_upperCloud:LATLONALT
EXTERNDEF g_layerOffsets:CloudTextureOffset
EXTERNDEF g_cloudLatitudeStep:FIXED48, g_cloudLongitudeStep:FIXED48
EXTERNDEF g_lowerTextureScenery:WORD, g_upperTextureScenery:WORD ; environment\sky_clouds.asm

.data

INCLUDE environment\textured_data.inc

.code

INCLUDE environment\textured_cells.inc
INCLUDE environment\textured_grid.inc
INCLUDE environment\textured_contact.inc

END
