#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME heading_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* heading_indicator_elements;
extern MOUSERECT heading_indicator_mouse[];
extern int heading_bug_degrees;
void InitializeHeadingIndicator(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb4e48
char heading_indicator_name[] = "Heading_Indicator\0";

// GLOBAL: FW190A 0x20cb4e60
GAUGE_HEADER(73, heading_indicator_name, &heading_indicator_elements, heading_indicator_mouse, InitializeHeadingIndicator)

// GLOBAL: FW190A 0x20cb4ed0
FAILURE_RECORD heading_indicator_failures[] = {
    { FAIL_GAUGE_MAGNETIC_COMPASS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1430
// FUNCTION: FW190A 0x20cb1430
void InitializeHeadingIndicator(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE && gauge->parameters &&
        strstr(_strupr(gauge->parameters), "FORCE_TRANS")) {
        ELEMENT_HEADER* background = *gauge->elements_list;
        ELEMENT_HEADER* card = *background->next_element;
        card->image_flags |= IMAGE_SPRITE_FORCE_TRANS;
    }
}

// Original: FW190a.gau 0x20cb1480
// FUNCTION: FW190A 0x20cb1480
double UpdateHeadingBug(ELEMENT_NEEDLE* bug)
{
    if (heading_bug_degrees >= 360)
        heading_bug_degrees = 0;
    return heading_bug_degrees;
}

// Original: FW190a.gau 0x20cb14a0
// FUNCTION: FW190A 0x20cb14a0
double UpdateHeadingCard(ELEMENT_SPRITE* card)
{
    return card->source_var_0.var_value.n;
}

// GLOBAL: FW190A 0x20cb4ee8
MAKE_NEEDLE(heading_indicator_bug, BMP_HEADING_BUG, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 35, 36, 17, 17,
    MODULE_VAR_NONE, UpdateHeadingBug, 0, 0, 0)

// GLOBAL: FW190A 0x20cb4fd0
ELEMENT_HEADER* heading_indicator_bugs[] = { &heading_indicator_bug.header, 0 };

// GLOBAL: FW190A 0x20cb4fd8
MAKE_SPRITE(heading_indicator_card, BMP_HEADING_CARD, heading_indicator_bugs, heading_indicator_failures,
    IMAGE_USE_TRANSPARENCY | IMAGE_BILINEAR_GRAY, 0, 0, 0, 35, 36, 1, 1,
    MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1, PLANE_HEADING_DEGREES_GYRO, UpdateHeadingCard, 1)

// GLOBAL: FW190A 0x20cb5120
ELEMENT_HEADER* heading_indicator_images[] = { &heading_indicator_card.header, 0 };

// GLOBAL: FW190A 0x20cb5128
MAKE_STATIC(heading_indicator_background, BMP_HEADING_BACKGROUND, heading_indicator_images, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb5184
ELEMENT_HEADER* heading_indicator_elements = &heading_indicator_background.header;

// GLOBAL: FW190A 0x20cb5188
MOUSE_BEGIN(heading_indicator_mouse, HELPID_FW190A_DG, 0, 0)
MOUSE_END

// GLOBAL: FW190A 0x20cb6470
int heading_bug_degrees;
