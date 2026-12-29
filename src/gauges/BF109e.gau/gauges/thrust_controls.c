#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME thrust_controls_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* thrust_controls_elements;
extern MOUSERECT thrust_controls_mouse[];
extern int throttle_height, throttle_width;
extern int propeller_height, propeller_width;
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b06868
char thrust_controls_name[] = "thrust_controls\0";

// GLOBAL: BF109E 0x20b06880
GAUGE_HEADER(46, thrust_controls_name, &thrust_controls_elements, thrust_controls_mouse, InitializeThrustControls)

// GLOBAL: BF109E 0x20b068f0
MAKE_SLIDER(thrust_propeller_lever, BMP_THRUST_PROPELLER_LEVER, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 27, 90,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_PROP_LEVER_POS, 0, -79)

// GLOBAL: BF109E 0x20b069a0
ELEMENT_HEADER* thrust_propeller_levers[] = { &thrust_propeller_lever.header, 0 };

// GLOBAL: BF109E 0x20b069a8
MAKE_SLIDER(thrust_throttle_lever, BMP_THRUST_THROTTLE_LEVER, thrust_propeller_levers, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 90,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_THROTTLE_LEVER_POS, 0, -79)

// Original: BF109e.gau 0x20b01930
// FUNCTION: BF109E 0x20b01930
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_POST_INITIALIZE) {
        throttle_width = (int)(gauge->x_adjust * 24);
        throttle_height = (int)(gauge->y_adjust * 100);
        propeller_width = (int)(gauge->x_adjust * 24);
        propeller_height = (int)(gauge->y_adjust * 100);
    }
}

// Original: BF109e.gau 0x20b01990
// FUNCTION: BF109E 0x20b01990
int SetThrottleLever(PIXPOINT* point, unsigned long flags)
{
    // The full travel scales to 16390 before the event limit is applied.
    int setting = (int)((double)((throttle_height - point->y) * 16390) / throttle_height);

    if (setting > 16383)
        setting = 16383;
    if (setting < 0)
        setting = 0;
    trigger_key_event(KEY_THROTTLE_SET, setting);
    return FALSE;
}

// Original: BF109e.gau 0x20b019f0
// FUNCTION: BF109E 0x20b019f0
int SetPropellerLever(PIXPOINT* point, unsigned long flags)
{
    int setting = (int)((double)((propeller_height - point->y) * 16390) / propeller_height);

    if (setting > 16383)
        setting = 16383;
    if (setting < 0)
        setting = 0;
    trigger_key_event(KEY_PROP_PITCH_SET, setting);
    return FALSE;
}

// Retail has a second list with the same contents that no element uses.
// GLOBAL: BF109E 0x20b06a58
ELEMENT_HEADER* thrust_unused_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: BF109E 0x20b06a60
ELEMENT_HEADER* thrust_throttle_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: BF109E 0x20b06a68
MAKE_STATIC(thrust_controls_background, BMP_THRUST_BACKGROUND, thrust_throttle_levers, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: BF109E 0x20b06ac4
ELEMENT_HEADER* thrust_controls_elements = &thrust_controls_background.header;

// GLOBAL: BF109E 0x20b06ac8
MOUSE_BEGIN(thrust_controls_mouse, HELP_NONE, 0, 0)
    MOUSE_PARENT_BEGIN(0, 10, 24, 100, HELPID_BF109_THROTTLE)
        MOUSE_CHILD_FUNCT(0, 0, 24, 100, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetThrottleLever)
    MOUSE_PARENT_END
    MOUSE_PARENT_BEGIN(28, 10, 24, 100, HELPID_BF109_PROP)
        MOUSE_CHILD_FUNCT(0, 0, 24, 100, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetPropellerLever)
    MOUSE_PARENT_END
MOUSE_END

// GLOBAL: BF109E 0x20b06d00
int throttle_height;

// GLOBAL: BF109E 0x20b06d04
int throttle_width;

// GLOBAL: BF109E 0x20b06d08
int propeller_height;

// GLOBAL: BF109E 0x20b06d0c
int propeller_width;
