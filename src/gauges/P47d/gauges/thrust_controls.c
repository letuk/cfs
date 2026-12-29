#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME thrust_controls_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* thrust_controls_elements;
extern MOUSERECT thrust_controls_mouse[];
extern int throttle_height, throttle_width;
extern int propeller_height, propeller_width;
extern int mixture_height, mixture_width;
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P47D 0x20ec6940
char thrust_controls_name[] = "thrust_controls\0";

// GLOBAL: P47D 0x20ec6958
GAUGE_HEADER(99, thrust_controls_name, &thrust_controls_elements, thrust_controls_mouse, InitializeThrustControls)

// Original: P47d.gau 0x20ec1960
// FUNCTION: P47D 0x20ec1960
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_POST_INITIALIZE) {
        throttle_width = (int)(gauge->x_adjust * 25);
        throttle_height = (int)(gauge->y_adjust * 115);
        propeller_width = (int)(gauge->x_adjust * 25);
        propeller_height = (int)(gauge->y_adjust * 115);
        mixture_width = (int)(gauge->x_adjust * 25);
        mixture_height = (int)(gauge->y_adjust * 115);
    }
}

// Original: P47d.gau 0x20ec19f0
// FUNCTION: P47D 0x20ec19f0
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

// Original: P47d.gau 0x20ec1a50
// FUNCTION: P47D 0x20ec1a50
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

// Original: P47d.gau 0x20ec1ab0
// FUNCTION: P47D 0x20ec1ab0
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

// GLOBAL: P47D 0x20ec69c8
MAKE_SLIDER(thrust_propeller_lever, BMP_THRUST_PROPELLER_LEVER, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 2, 82,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_PROP_LEVER_POS, 0, -72)

// GLOBAL: P47D 0x20ec6a78
ELEMENT_HEADER* thrust_propeller_levers[] = { &thrust_propeller_lever.header, 0 };

// GLOBAL: P47D 0x20ec6a80
MAKE_SLIDER(thrust_throttle_lever, BMP_THRUST_THROTTLE_LEVER, thrust_propeller_levers, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 35, 74,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_THROTTLE_LEVER_POS, 0, -72)

// GLOBAL: P47D 0x20ec6b30
ELEMENT_HEADER* thrust_throttle_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: P47D 0x20ec6b38
MAKE_SLIDER(thrust_mixture_lever, BMP_THRUST_MIXTURE_LEVER, thrust_throttle_levers, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 69, 80,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_MIXTURE_LEVER_POS, 0, -72)

// GLOBAL: P47D 0x20ec6be8
ELEMENT_HEADER* thrust_mixture_levers[] = { &thrust_mixture_lever.header, 0 };

// GLOBAL: P47D 0x20ec6bf0
MAKE_STATIC(thrust_controls_background, BMP_THRUST_BACKGROUND, thrust_mixture_levers, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P47D 0x20ec6c4c
ELEMENT_HEADER* thrust_controls_elements = &thrust_controls_background.header;

// GLOBAL: P47D 0x20ec6c50
MOUSE_BEGIN(thrust_controls_mouse, HELP_NONE, 0, 0)
    MOUSE_PARENT_BEGIN(37, 10, 25, 115, HELPID_P47_THROTTLE)
        MOUSE_CHILD_FUNCT(0, 0, 25, 115, CURSOR_HAND,
            MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetThrottleLever)
    MOUSE_PARENT_END
    MOUSE_PARENT_BEGIN(5, 10, 25, 115, HELPID_P47_PROP)
        MOUSE_CHILD_FUNCT(0, 0, 25, 115, CURSOR_HAND,
            MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetPropellerLever)
    MOUSE_PARENT_END
    MOUSE_PARENT_BEGIN(68, 10, 25, 115, HELPID_P47_MIXTURE)
        MOUSE_CHILD_FUNCT(0, 0, 25, 115, CURSOR_HAND,
            MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetMixtureLever)
    MOUSE_PARENT_END
MOUSE_END

// GLOBAL: P47D 0x20ec6f04
int throttle_height;

// GLOBAL: P47D 0x20ec6f08
int throttle_width;

// GLOBAL: P47D 0x20ec6f0c
int mixture_width;

// GLOBAL: P47D 0x20ec6f10
int mixture_height;

// GLOBAL: P47D 0x20ec6f14
int propeller_height;

// GLOBAL: P47D 0x20ec6f18
int propeller_width;
