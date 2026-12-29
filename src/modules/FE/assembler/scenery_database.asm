; Scenery database, grid scan and facility searches. Retail has these functions in one
; object. The parts follow its address order.

INCLUDE common.inc

INCLUDE database_data.inc

.code

INCLUDE lifecycle.inc
INCLUDE world_areas.inc
INCLUDE surface_grid.inc
INCLUDE scenery_records.inc
INCLUDE surface_seeds.inc
INCLUDE surface_blocks.inc
INCLUDE bounds.inc
INCLUDE distances.inc
INCLUDE grid_cells.inc
INCLUDE scenery_files.inc
INCLUDE scenery_scan.inc
INCLUDE ndb_search.inc
INCLUDE com_search.inc
INCLUDE record_search.inc
INCLUDE vor_search.inc
INCLUDE magnetic_variation.inc
INCLUDE exclusions.inc
INCLUDE facility_groups.inc
INCLUDE library_objects.inc
INCLUDE com_areas.inc

END
