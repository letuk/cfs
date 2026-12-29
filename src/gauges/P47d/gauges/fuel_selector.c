#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_selector_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_selector_elements;
extern MOUSERECT fuel_selector_mouse[];
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P47D 0x20ec4968
char fuel_selector_name[] = "Fuel_Selector\0";

// GLOBAL: P47D 0x20ec4978
GAUGE_HEADER(61, fuel_selector_name, &fuel_selector_elements, fuel_selector_mouse, InitializeFuelSelector)

// GLOBAL: P47D 0x20ec49e8
MODULE_VAR fuel_tank_selector = { FUEL_TANK_SELECTOR };

// Original: P47d.gau 0x20ec1320
// FUNCTION: P47D 0x20ec1320
double UpdateFuelSelector(ELEMENT_ICON* selector)
{
    if (selector->source_var.var_value.b != FUEL_TANK_SELECTOR_CENTER2)
        return 0;
    return 1;
}

// Original: P47d.gau 0x20ec1340
// FUNCTION: P47D 0x20ec1340
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE)
        initialize_var(&fuel_tank_selector);
}

// Original: P47d.gau 0x20ec1360
// FUNCTION: P47D 0x20ec1360
int ToggleFuelSelector(PIXPOINT* point, unsigned long flags)
{
    // Any other tank selects the second center tank on the next click.
    lookup_var(&fuel_tank_selector);
    if (fuel_tank_selector.var_value.b != FUEL_TANK_SELECTOR_CENTER2)
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER2);
    else
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER);
    return TRUE;
}

// GLOBAL: P47D 0x20ec4a08
MAKE_ICON(fuel_selector_switch, BMP_FUEL_SELECTOR_POSITION_0, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    FUEL_TANK_SELECTOR, UpdateFuelSelector, ICON_SWITCH_TYPE_STEP_TO, 2, 0, 0)

// GLOBAL: P47D 0x20ec4a90
ELEMENT_HEADER* fuel_selector_icons[] = { &fuel_selector_switch.header, 0 };

// GLOBAL: P47D 0x20ec4a98
MAKE_STATIC(fuel_selector_background, BMP_FUEL_SELECTOR_BACKGROUND, fuel_selector_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P47D 0x20ec4af4
ELEMENT_HEADER* fuel_selector_elements = &fuel_selector_background.header;

// GLOBAL: P47D 0x20ec4af8
MOUSE_BEGIN(fuel_selector_mouse, HELPID_P47_FUEL_SELECTOR, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 61, 61, CURSOR_HAND, MOUSE_LEFTSINGLE, ToggleFuelSelector)
MOUSE_END
