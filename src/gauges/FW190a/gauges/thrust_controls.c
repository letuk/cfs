#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME thrust_controls_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* thrust_controls_elements;
extern MOUSERECT thrust_controls_mouse[];
extern int throttle_height, throttle_width;
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb6130
char thrust_controls_name[] = "thrust_controls\0";

// GLOBAL: FW190A 0x20cb6148
GAUGE_HEADER(38, thrust_controls_name, &thrust_controls_elements, thrust_controls_mouse, InitializeThrustControls)

// GLOBAL: FW190A 0x20cb61b8
MAKE_SLIDER(thrust_throttle_lever, BMP_THRUST_THROTTLE_LEVER, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 7, 90,
    MODULE_VAR_NONE, 0, 0, RECIP_ENGINE1_THROTTLE_LEVER_POS, 0, -80)

// Original: FW190a.gau 0x20cb1650
// FUNCTION: FW190A 0x20cb1650
void InitializeThrustControls(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_POST_INITIALIZE) {
        throttle_width = (int)(gauge->x_adjust * 20);
        throttle_height = (int)(gauge->y_adjust * 103);
    }
}

// Original: FW190a.gau 0x20cb1690
// FUNCTION: FW190A 0x20cb1690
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

// Retail has a second list with the same contents that no element uses.
// GLOBAL: FW190A 0x20cb6268
ELEMENT_HEADER* thrust_unused_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: FW190A 0x20cb6270
ELEMENT_HEADER* thrust_throttle_levers[] = { &thrust_throttle_lever.header, 0 };

// GLOBAL: FW190A 0x20cb6278
MAKE_STATIC(thrust_controls_background, BMP_THRUST_BACKGROUND, thrust_throttle_levers, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: FW190A 0x20cb62d4
ELEMENT_HEADER* thrust_controls_elements = &thrust_controls_background.header;

// GLOBAL: FW190A 0x20cb62d8
MOUSE_BEGIN(thrust_controls_mouse, HELP_NONE, 0, 0)
    MOUSE_PARENT_BEGIN(10, 11, 20, 103, HELPID_FW190A_THROTTLE)
        MOUSE_CHILD_FUNCT(0, 0, 20, 103, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_LEFTDRAG, SetThrottleLever)
    MOUSE_PARENT_END
MOUSE_END

// GLOBAL: FW190A 0x20cb6480
int throttle_height;

// GLOBAL: FW190A 0x20cb6484
int throttle_width;
