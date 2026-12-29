#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME directional_gyro_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* directional_gyro_elements;
extern MOUSERECT directional_gyro_mouse[];
extern int directional_gyro_bug_heading;
void InitializeDirectionalGyro(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b051d0
char directional_gyro_name[] = "Directional_Gyro\0";

// GLOBAL: BF109E 0x20b051e8
GAUGE_HEADER(73, directional_gyro_name, &directional_gyro_elements, directional_gyro_mouse, InitializeDirectionalGyro)

// GLOBAL: BF109E 0x20b05258
FAILURE_RECORD directional_gyro_failures[] = {
    { FAIL_GAUGE_MAGNETIC_COMPASS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b013e0
// FUNCTION: BF109E 0x20b013e0
void InitializeDirectionalGyro(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE && gauge->parameters &&
        strstr(_strupr(gauge->parameters), "FORCE_TRANS"))
        (*(*gauge->elements_list)->next_element)->image_flags |= IMAGE_SPRITE_FORCE_TRANS;
}

// Original: BF109e.gau 0x20b01430
// FUNCTION: BF109E 0x20b01430
double UpdateDirectionalGyroBug(ELEMENT_NEEDLE* needle)
{
    if (directional_gyro_bug_heading >= 360)
        directional_gyro_bug_heading = 0;
    return directional_gyro_bug_heading;
}

// GLOBAL: BF109E 0x20b05270
MAKE_NEEDLE(directional_gyro_bug, BMP_DIRECTIONAL_GYRO_BUG, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 35, 36, 17, 17,
    MODULE_VAR_NONE, UpdateDirectionalGyroBug, 0, 0, 0)

// GLOBAL: BF109E 0x20b05358
ELEMENT_HEADER* directional_gyro_bugs[] = { &directional_gyro_bug.header, 0 };

// Original: BF109e.gau 0x20b01450
// FUNCTION: BF109E 0x20b01450
double UpdateDirectionalGyroCard(ELEMENT_SPRITE* card)
{
    return card->source_var_0.var_value.n;
}

// GLOBAL: BF109E 0x20b05360
MAKE_SPRITE(directional_gyro_card, BMP_DIRECTIONAL_GYRO_CARD, directional_gyro_bugs,
    directional_gyro_failures, IMAGE_USE_TRANSPARENCY | IMAGE_BILINEAR_GRAY, 0,
    0, 0, 35, 36, 1, 1, MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1,
    PLANE_HEADING_DEGREES_GYRO, UpdateDirectionalGyroCard, 1)

// GLOBAL: BF109E 0x20b054a8
ELEMENT_HEADER* directional_gyro_cards[] = { &directional_gyro_card.header, 0 };

// GLOBAL: BF109E 0x20b054b0
MAKE_STATIC(directional_gyro_background, BMP_DIRECTIONAL_GYRO_BACKGROUND, directional_gyro_cards, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b0550c
ELEMENT_HEADER* directional_gyro_elements = &directional_gyro_background.header;

// GLOBAL: BF109E 0x20b05510
MOUSE_BEGIN(directional_gyro_mouse, HELPID_BF109_DG, 0, 0)
MOUSE_END

// GLOBAL: BF109E 0x20b06cf0
int directional_gyro_bug_heading;
