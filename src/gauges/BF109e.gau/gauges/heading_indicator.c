#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME heading_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* heading_indicator_elements;
extern MOUSERECT heading_indicator_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b04f40
char heading_indicator_name[] = "Heading_Indicator\0";

// GLOBAL: BF109E 0x20b04f58
GAUGE_HEADER(74, heading_indicator_name, &heading_indicator_elements, heading_indicator_mouse, IgnoreService)

// GLOBAL: BF109E 0x20b04fc8
FAILURE_RECORD heading_indicator_failures[] = {
    { FAIL_GAUGE_MAGNETIC_COMPASS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b013c0
// FUNCTION: BF109E 0x20b013c0
double UpdateHeadingScaleX(ELEMENT_MOVING_IMAGE* scale)
{
    return scale->source_var_x.var_value.n;
}

// Original: BF109e.gau 0x20b013d0
// FUNCTION: BF109E 0x20b013d0
double UpdateHeadingScaleY(ELEMENT_MOVING_IMAGE* scale)
{
    return 1;
}

// GLOBAL: BF109E 0x20b04fe0
MAKE_MOVING(heading_indicator_scale, BMP_HEADING_SCALE, 0, heading_indicator_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 14, 26,
    PLANE_HEADING_DEGREES_GYRO, UpdateHeadingScaleX, 0, 360,
    MODULE_VAR_NONE, UpdateHeadingScaleY, 0, 0)

// GLOBAL: BF109E 0x20b050e0
ELEMENT_HEADER* heading_indicator_images[] = { &heading_indicator_scale.header, 0 };

// GLOBAL: BF109E 0x20b050e8
MAKE_STATIC(heading_indicator_background, BMP_HEADING_BACKGROUND, heading_indicator_images, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b05144
ELEMENT_HEADER* heading_indicator_elements = &heading_indicator_background.header;

// GLOBAL: BF109E 0x20b05148
MOUSE_BEGIN(heading_indicator_mouse, HELPID_BF109_DG, 0, 0)
MOUSE_END
