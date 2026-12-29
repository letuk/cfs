; Scenery database, grid scan and facility searches. Retail has these functions in one
; object. The parts follow its address order.

INCLUDE module\common.inc

INCLUDE database\database_data.inc

.code

INCLUDE module\lifecycle.inc
INCLUDE database\world_areas.inc
INCLUDE database\surface_grid.inc
INCLUDE database\scenery_records.inc
INCLUDE database\surface_seeds.inc
INCLUDE database\surface_blocks.inc
INCLUDE database\bounds.inc
INCLUDE database\distances.inc
INCLUDE database\grid_cells.inc
INCLUDE database\scenery_files.inc
INCLUDE database\scenery_scan.inc
INCLUDE facilities\ndb_search.inc
INCLUDE facilities\com_search.inc
INCLUDE facilities\record_search.inc
INCLUDE facilities\vor_search.inc
INCLUDE facilities\magnetic_variation.inc
INCLUDE facilities\exclusions.inc
INCLUDE facilities\facility_groups.inc
INCLUDE facilities\library_objects.inc
INCLUDE facilities\com_areas.inc

END
