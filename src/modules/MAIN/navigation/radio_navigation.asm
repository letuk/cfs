; Navigation radios: search for the tuned stations, NAV, DME, ADF and marker receivers, and the
; time zone at the aircraft.
;
; FE.DLL finds the stations in the scenery. SearchStations repeats the search if the aircraft
; leaves the box around the last one. UpdateNavigationInstruments moves the needles.

INCLUDE module\common.inc
INCLUDE navigation\navigation_definitions.inc
INCLUDE navigation\navigation_data.inc
INCLUDE navigation\field_tables.inc
INCLUDE navigation\events.inc
INCLUDE navigation\stations.inc
INCLUDE navigation\instruments.inc
INCLUDE navigation\geometry.inc
INCLUDE navigation\reception.inc
INCLUDE navigation\markers.inc
INCLUDE navigation\queries.inc

END
