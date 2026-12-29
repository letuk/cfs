; NUMERIC.DLL text conversion. The retail object uses register pairs for
; fixed-point arithmetic and preserves even scratch registers in its helpers.
; The format table and all procedure bodies follow the retail object order.

INCLUDE module\common.inc
INCLUDE parsing\parser_definitions.inc

INCLUDE parsing\parser_dispatch.inc
INCLUDE parsing\parser_basic.inc
INCLUDE parsing\parser_radio.inc
INCLUDE parsing\parser_positions.inc
INCLUDE parsing\parser_integers.inc
INCLUDE parsing\parser_weather.inc
INCLUDE parsing\parser_scaled.inc
INCLUDE parsing\parser_headings.inc
INCLUDE parsing\parser_units.inc
INCLUDE parsing\parser_courses.inc
INCLUDE parsing\parser_percentages.inc
INCLUDE parsing\parser_decimal.inc
INCLUDE parsing\parser_angle.inc
INCLUDE parsing\parser_syntax.inc

END
