#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_selector_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_selector_elements;
extern MOUSERECT fuel_selector_mouse[];
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb47f8
char fuel_selector_name[] = "Fuel_Selector\0";

// GLOBAL: FW190A 0x20cb4808
GAUGE_HEADER(20, fuel_selector_name, &fuel_selector_elements, fuel_selector_mouse, InitializeFuelSelector)

// GLOBAL: FW190A 0x20cb4878
MODULE_VAR fuel_tank_selector = { FUEL_TANK_SELECTOR };

// Original: FW190a.gau 0x20cb1300
// FUNCTION: FW190A 0x20cb1300
double UpdateFuelSelector(ELEMENT_ICON* selector)
{
    switch (selector->source_var.var_value.b) {
    case FUEL_TANK_SELECTOR_CENTER2:
        return 1;
    case FUEL_TANK_SELECTOR_CENTER3:
        return 2;
    default:
        return 0;
    }
}

// Original: FW190a.gau 0x20cb1330
// FUNCTION: FW190A 0x20cb1330
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE)
        initialize_var(&fuel_tank_selector);
}

// Original: FW190a.gau 0x20cb1350
// FUNCTION: FW190A 0x20cb1350
int CycleFuelSelector(PIXPOINT* point, unsigned long flags)
{
    lookup_var(&fuel_tank_selector);
    switch (fuel_tank_selector.var_value.b) {
    case FUEL_TANK_SELECTOR_CENTER2:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER3);
        break;
    case FUEL_TANK_SELECTOR_CENTER3:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER);
        break;
    default:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER2);
        break;
    }
    return TRUE;
}

// GLOBAL: FW190A 0x20cb4898
MAKE_ICON(fuel_selector_switch, BMP_FUEL_SELECTOR_POSITION_0, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    FUEL_TANK_SELECTOR, UpdateFuelSelector, ICON_SWITCH_TYPE_STEP_TO, 3, 0, 0)

// GLOBAL: FW190A 0x20cb4920
ELEMENT_HEADER* fuel_selector_icons[] = { &fuel_selector_switch.header, 0 };

// GLOBAL: FW190A 0x20cb4928
MAKE_STATIC(fuel_selector_background, BMP_FUEL_SELECTOR_BACKGROUND, fuel_selector_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: FW190A 0x20cb4984
ELEMENT_HEADER* fuel_selector_elements = &fuel_selector_background.header;

// GLOBAL: FW190A 0x20cb4988
MOUSE_BEGIN(fuel_selector_mouse, HELPID_FW190A_FUEL_SELECTOR, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 20, 70, CURSOR_HAND, MOUSE_LEFTSINGLE, CycleFuelSelector)
MOUSE_END
