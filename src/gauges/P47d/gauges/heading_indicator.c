#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME heading_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* heading_indicator_elements;
extern MOUSERECT heading_indicator_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P47D 0x20ec5250
char heading_indicator_name[] = "Heading_Indicator\0";

// GLOBAL: P47D 0x20ec5268
GAUGE_HEADER(67, heading_indicator_name, &heading_indicator_elements, heading_indicator_mouse, IgnoreService)

// GLOBAL: P47D 0x20ec52d8
FAILURE_RECORD heading_indicator_failures[] = {
    { FAIL_GAUGE_MAGNETIC_COMPASS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec1450
// FUNCTION: P47D 0x20ec1450
double UpdateHeadingScaleX(ELEMENT_MOVING_IMAGE* scale)
{
    return 360 - scale->source_var_x.var_value.n;
}

// Original: P47d.gau 0x20ec1460
// FUNCTION: P47D 0x20ec1460
double UpdateHeadingScaleY(ELEMENT_MOVING_IMAGE* scale)
{
    return 1;
}

// GLOBAL: P47D 0x20ec52f0
MAKE_MOVING(heading_indicator_scale, BMP_HEADING_SCALE, 0, heading_indicator_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 14, 16,
    PLANE_HEADING_DEGREES_GYRO, UpdateHeadingScaleX, 0, 360,
    MODULE_VAR_NONE, UpdateHeadingScaleY, 0, 0)

// GLOBAL: P47D 0x20ec53f0
ELEMENT_HEADER* heading_indicator_images[] = { &heading_indicator_scale.header, 0 };

// GLOBAL: P47D 0x20ec53f8
MAKE_STATIC(heading_indicator_background, BMP_HEADING_BACKGROUND, heading_indicator_images, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec5454
ELEMENT_HEADER* heading_indicator_elements = &heading_indicator_background.header;

// GLOBAL: P47D 0x20ec5458
MOUSE_BEGIN(heading_indicator_mouse, HELPID_P47_DG, 0, 0)
MOUSE_END
