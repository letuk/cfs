#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_warning_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_warning_elements;
extern MOUSERECT fuel_warning_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P47D 0x20ec4ba8
char fuel_warning_name[] = "Fuel_Warning\0";

// GLOBAL: P47D 0x20ec4bb8
GAUGE_HEADER(23, fuel_warning_name, &fuel_warning_elements, fuel_warning_mouse, IgnoreService)

// Original: P47d.gau 0x20ec13b0
// FUNCTION: P47D 0x20ec13b0
double UpdateFuelWarning(ELEMENT_ICON* light)
{
    // The warning uses total fuel, with a 40-gallon threshold.
    if (light->source_var.var_value.n < 40)
        return 0;
    return -1;
}

// Original: P47d.gau 0x20ec13e0
// FUNCTION: P47D 0x20ec13e0
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
}

// GLOBAL: P47D 0x20ec4c28
MAKE_ICON(fuel_warning_light, BMP_FUEL_WARNING_LIGHT, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    TOTAL_FUEL_QUANTITY_GALLONS, UpdateFuelWarning, ICON_SWITCH_TYPE_SET_CUR_ICON, 1, 0, 0)

// GLOBAL: P47D 0x20ec4cb0
ELEMENT_HEADER* fuel_warning_lights[] = { &fuel_warning_light.header, 0 };

// GLOBAL: P47D 0x20ec4cb8
MAKE_STATIC(fuel_warning_background, BMP_FUEL_WARNING_BACKGROUND, fuel_warning_lights, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P47D 0x20ec4d14
ELEMENT_HEADER* fuel_warning_elements = &fuel_warning_background.header;

// GLOBAL: P47D 0x20ec4d18
MOUSE_BEGIN(fuel_warning_mouse, HELPID_P47_WARNING_LIGHT, 0, 0)
MOUSE_END
