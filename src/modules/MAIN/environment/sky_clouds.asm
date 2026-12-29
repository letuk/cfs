; Sky, cloud layers, cumulus and daylight.
;
; DrawSky draws the horizon with the ground and the far cloud layers, DrawClouds the near ones.
; A layer is a texture that moves with the wind, or a grid of patches if textures are off.
; textured_clouds.asm adds the clouds close to the viewer.
;
; The frame handler moves the clouds and computes the light of the sun, the 1 Hz handler keeps
; the grids below the aircraft.

INCLUDE module\common.inc
INCLUDE environment\sky_definitions.inc
INCLUDE environment\sky_data.inc

.code

INCLUDE environment\sky.inc
INCLUDE environment\cloud_visibility.inc
INCLUDE environment\cloud_pixels.inc
INCLUDE environment\cumulus.inc
INCLUDE environment\daylight.inc
INCLUDE environment\cloud_seeds.inc
INCLUDE environment\cloud_layers.inc
INCLUDE environment\cloud_motion.inc
INCLUDE environment\cloud_render.inc
INCLUDE environment\cumulus_transfer.inc
INCLUDE environment\sunlight.inc
INCLUDE environment\cloud_contact.inc

END
