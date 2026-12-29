#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME clock_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* clock_elements;
extern MOUSERECT clock_mouse[];

// GLOBAL: FW190A 0x20cb3f98
char clock_name[] = "Clock\0";

// GLOBAL: FW190A 0x20cb3fa0
GAUGE_HEADER(50, clock_name, &clock_elements, clock_mouse, 0)

// Original: FW190a.gau 0x20cb1240
// FUNCTION: FW190A 0x20cb1240
double UpdateClockMinute(ELEMENT_NEEDLE* hand)
{
    hand->header.gauge_header->user_data = (unsigned int)hand->source_var.var_value.n;
    return hand->source_var.var_value.n * 6.0 - 90.0;
}

// Original: FW190a.gau 0x20cb1270
// FUNCTION: FW190A 0x20cb1270
double UpdateClockHour(ELEMENT_NEEDLE* hand)
{
    // The minute hand supplies the whole minutes for the hour hand.
    double hours = hand->header.gauge_header->user_data * (1 / 60.0);

    hours += hand->source_var.var_value.n;
    hours *= 1 / 12.0;
    return hours * 360.0 - 90.0;
}

// GLOBAL: FW190A 0x20cb4010
MAKE_NEEDLE(clock_hour_hand, BMP_CLOCK_HOUR_HAND, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 25, 25, 5, 3,
    CLOCK_HOUR, UpdateClockHour, 0, 0, 0)

// GLOBAL: FW190A 0x20cb40f8
ELEMENT_HEADER* clock_hour_hands[] = { &clock_hour_hand.header, 0 };

// GLOBAL: FW190A 0x20cb4100
MAKE_NEEDLE(clock_minute_hand, BMP_CLOCK_MINUTE_HAND, clock_hour_hands, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 25, 25, 8, 3,
    CLOCK_MINUTE, UpdateClockMinute, 0, 0, 0)

// GLOBAL: FW190A 0x20cb41e8
ELEMENT_HEADER* clock_minute_hands[] = { &clock_minute_hand.header, 0 };

// GLOBAL: FW190A 0x20cb41f0
MAKE_STATIC(clock_background, BMP_CLOCK_BACKGROUND, clock_minute_hands, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb424c
ELEMENT_HEADER* clock_elements = &clock_background.header;

// GLOBAL: FW190A 0x20cb4250
MOUSE_BEGIN(clock_mouse, HELPID_FW190A_CLOCK, 0, 0)
MOUSE_END
