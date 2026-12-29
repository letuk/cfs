#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME thrust_controls_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* thrust_controls_elements;
extern MOUSERECT thrust_controls_mouse[];
extern int throttle_height, throttle_width;
extern int propeller_height, propeller_width;
extern int mixture_height, mixture_width;
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P51D 0x20fc6620
char thrust_controls_name[] = "thrust_controls\0";

// GLOBAL: P51D 0x20fc6638
GAUGE_HEADER(76, thrust_controls_name, &thrust_controls_elements, thrust_controls_mouse, InitializeThrustControls)

// Original: P51d.gau 0x20fc1920
// FUNCTION: P51D 0x20fc1920
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_POST_INITIALIZE) {
        throttle_width = (int)(gauge->x_adjust * 20);
        throttle_height = (int)(gauge->y_adjust * 112);
        propeller_width = (int)(gauge->x_adjust * 10);
        propeller_height = (int)(gauge->y_adjust * 112);
        // Retail uses the throttle width here, although the mixture mouse area is 11 wide.
        mixture_width = (int)(gauge->x_adjust * 20);
        mixture_height = (int)(gauge->y_adjust * 112);
    }
}

// Original: P51d.gau 0x20fc19b0
// FUNCTION: P51D 0x20fc19b0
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

// Original: P51d.gau 0x20fc1a10
// FUNCTION: P51D 0x20fc1a10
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

// Original: P51d.gau 0x20fc1a70
// FUNCTION: P51D 0x20fc1a70
int SetMixtureLever(PIXPOINT* point, unsigned long flags)
{
    int setting = (int)((double)((mixture_height - point->y) * 16390) / mixture_height);

    if (setting > 16383)
        setting = 16383;
    if (setting < 0)
        setting = 0;
    trigger_key_event(KEY_MIXTURE_SET, setting);
    return FALSE;
}

// GLOBAL: P51D 0x20fc66a8
MAKE_SLIDER(thrust_propeller_lever, BMP_THRUST_PROPELLER_LEVER, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 20, 100,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_PROP_LEVER_POS, 0, -88)

// GLOBAL: P51D 0x20fc6758
ELEMENT_HEADER* thrust_propeller_levers[] = { &thrust_propeller_lever.header, 0 };

// GLOBAL: P51D 0x20fc6760
MAKE_SLIDER(thrust_throttle_lever, BMP_THRUST_THROTTLE_LEVER, thrust_propeller_levers, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 29, 100,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_THROTTLE_LEVER_POS, 0, -88)

// GLOBAL: P51D 0x20fc6810
ELEMENT_HEADER* thrust_throttle_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: P51D 0x20fc6818
MAKE_SLIDER(thrust_mixture_lever, BMP_THRUST_MIXTURE_LEVER, thrust_throttle_levers, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 2, 95,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_MIXTURE_LEVER_POS, 0, -88)

// GLOBAL: P51D 0x20fc68c8
ELEMENT_HEADER* thrust_mixture_levers[] = { &thrust_mixture_lever.header, 0 };

// GLOBAL: P51D 0x20fc68d0
MAKE_STATIC(thrust_controls_background, BMP_THRUST_BACKGROUND, thrust_mixture_levers, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P51D 0x20fc692c
ELEMENT_HEADER* thrust_controls_elements = &thrust_controls_background.header;

// GLOBAL: P51D 0x20fc6930
MOUSE_BEGIN(thrust_controls_mouse, HELP_NONE, 0, 0)
    MOUSE_PARENT_BEGIN(40, 10, 20, 112, HELPID_P51_THROTTLE)
        MOUSE_CHILD_FUNCT(0, 0, 20, 112, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetThrottleLever)
    MOUSE_PARENT_END
    MOUSE_PARENT_BEGIN(20, 10, 10, 112, HELPID_P51_PROP)
        MOUSE_CHILD_FUNCT(0, 0, 10, 112, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetPropellerLever)
    MOUSE_PARENT_END
    MOUSE_PARENT_BEGIN(2, 9, 11, 112, HELPID_P51_MIXTURE)
        MOUSE_CHILD_FUNCT(0, 0, 11, 112, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetMixtureLever)
    MOUSE_PARENT_END
MOUSE_END

// GLOBAL: P51D 0x20fc6be4
int throttle_height;

// GLOBAL: P51D 0x20fc6be8
int throttle_width;

// GLOBAL: P51D 0x20fc6bec
int mixture_width;

// GLOBAL: P51D 0x20fc6bf0
int mixture_height;

// GLOBAL: P51D 0x20fc6bf4
int propeller_height;

// GLOBAL: P51D 0x20fc6bf8
int propeller_width;
