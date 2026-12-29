#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_selector_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_selector_elements;
extern MOUSERECT fuel_selector_mouse[];
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P51D 0x20fc4ad8
char fuel_selector_name[] = "Fuel_Selector\0";

// GLOBAL: P51D 0x20fc4ae8
GAUGE_HEADER(42, fuel_selector_name, &fuel_selector_elements, fuel_selector_mouse, InitializeFuelSelector)

// GLOBAL: P51D 0x20fc4b58
MODULE_VAR fuel_tank_selector = { FUEL_TANK_SELECTOR };

// Original: P51d.gau 0x20fc12f0
// FUNCTION: P51D 0x20fc12f0
double UpdateFuelSelector(ELEMENT_ICON* selector)
{
    switch (selector->source_var.var_value.b) {
    case FUEL_TANK_SELECTOR_LEFT:
    case FUEL_TANK_SELECTOR_LEFT_AUX:
        return 0;
    case FUEL_TANK_SELECTOR_OFF:
    case FUEL_TANK_SELECTOR_ALL:
    case FUEL_TANK_SELECTOR_CENTER:
        return 1;
    default:
        return 2;
    }
}

// Original: P51d.gau 0x20fc1340
// FUNCTION: P51D 0x20fc1340
void InitializeFuelSelector(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE)
        initialize_var(&fuel_tank_selector);
}

// Original: P51d.gau 0x20fc1360
// FUNCTION: P51D 0x20fc1360
int CycleFuelSelector(PIXPOINT* point, unsigned long flags)
{
    lookup_var(&fuel_tank_selector);

    // Each click moves from the left to the center and to the right tank.
    switch (fuel_tank_selector.var_value.b) {
    case FUEL_TANK_SELECTOR_RIGHT:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_LEFT);
        break;
    case FUEL_TANK_SELECTOR_CENTER:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_RIGHT);
        break;
    default:
        trigger_key_event(KEY_FUEL_SELECTOR_SET, FUEL_TANK_SELECTOR_CENTER);
        break;
    }
    return TRUE;
}

// GLOBAL: P51D 0x20fc4b78
MAKE_ICON(fuel_selector_switch, BMP_FUEL_SELECTOR_POSITION_0, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    FUEL_TANK_SELECTOR, UpdateFuelSelector, ICON_SWITCH_TYPE_STEP_TO, 3, 0, 0)

// GLOBAL: P51D 0x20fc4c00
ELEMENT_HEADER* fuel_selector_icons[] = { &fuel_selector_switch.header, 0 };

// GLOBAL: P51D 0x20fc4c08
MAKE_STATIC(fuel_selector_background, BMP_FUEL_SELECTOR_BACKGROUND, fuel_selector_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P51D 0x20fc4c64
ELEMENT_HEADER* fuel_selector_elements = &fuel_selector_background.header;

// GLOBAL: P51D 0x20fc4c68
MOUSE_BEGIN(fuel_selector_mouse, HELPID_P51_FUEL_SELECTOR, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 42, 38, CURSOR_HAND, MOUSE_LEFTSINGLE, CycleFuelSelector)
MOUSE_END
