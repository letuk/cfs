#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_warning_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_warning_elements;
extern MOUSERECT fuel_warning_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb4a38
char fuel_warning_name[] = "Fuel_Warning\0";

// GLOBAL: FW190A 0x20cb4a48
GAUGE_HEADER(18, fuel_warning_name, &fuel_warning_elements, fuel_warning_mouse, IgnoreService)

// Original: FW190a.gau 0x20cb13c0
// FUNCTION: FW190A 0x20cb13c0
double UpdateFuelWarning(ELEMENT_ICON* light)
{
    // The warning uses total fuel, with an 80-liter threshold in gallons.
    if (light->source_var.var_value.n < 80 / 3.785)
        return 0;
    return -1;
}

// GLOBAL: FW190A 0x20cb4ab8
MAKE_ICON(fuel_warning_light, BMP_FUEL_WARNING_LIGHT, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    TOTAL_FUEL_QUANTITY_GALLONS, UpdateFuelWarning, ICON_SWITCH_TYPE_SET_CUR_ICON, 1, 0, 0)

// GLOBAL: FW190A 0x20cb4b40
ELEMENT_HEADER* fuel_warning_lights[] = { &fuel_warning_light.header, 0 };

// GLOBAL: FW190A 0x20cb4b48
MAKE_STATIC(fuel_warning_background, BMP_FUEL_WARNING_BACKGROUND, fuel_warning_lights, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: FW190A 0x20cb4ba4
ELEMENT_HEADER* fuel_warning_elements = &fuel_warning_background.header;

// GLOBAL: FW190A 0x20cb4ba8
MOUSE_BEGIN(fuel_warning_mouse, HELPID_FW190A_WARNING_LIGHT, 0, 0)
MOUSE_END
