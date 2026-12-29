#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME clock_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* clock_elements;
extern MOUSERECT clock_mouse[];

// GLOBAL: BF109E 0x20b03f80
char clock_name[] = "Clock\0";

// GLOBAL: BF109E 0x20b03f88
GAUGE_HEADER(44, clock_name, &clock_elements, clock_mouse, 0)

// Original: BF109e.gau 0x20b01240
// FUNCTION: BF109E 0x20b01240
double UpdateClockMinute(ELEMENT_NEEDLE* hand)
{
    hand->header.gauge_header->user_data = (unsigned int)hand->source_var.var_value.n;
    return hand->source_var.var_value.n * 6.0 - 90.0;
}

// Original: BF109e.gau 0x20b01270
// FUNCTION: BF109E 0x20b01270
double UpdateClockHour(ELEMENT_NEEDLE* hand)
{
    // The minute hand supplies the whole minutes for the hour hand.
    double hours = hand->header.gauge_header->user_data * (1 / 60.0);

    hours += hand->source_var.var_value.n;
    hours *= 1 / 12.0;
    return hours * 360.0 - 90.0;
}

// GLOBAL: BF109E 0x20b03ff8
MAKE_NEEDLE(clock_hour_hand, BMP_CLOCK_HOUR_HAND, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 22, 22, 3, 2,
    CLOCK_HOUR, UpdateClockHour, 0, 0, 0)

// GLOBAL: BF109E 0x20b040e0
ELEMENT_HEADER* clock_hour_hands[] = { &clock_hour_hand.header, 0 };

// GLOBAL: BF109E 0x20b040e8
MAKE_NEEDLE(clock_minute_hand, BMP_CLOCK_MINUTE_HAND, clock_hour_hands, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 22, 22, 3, 2,
    CLOCK_MINUTE, UpdateClockMinute, 0, 0, 0)

// GLOBAL: BF109E 0x20b041d0
ELEMENT_HEADER* clock_minute_hands[] = { &clock_minute_hand.header, 0 };

// GLOBAL: BF109E 0x20b041d8
MAKE_STATIC(clock_background, BMP_CLOCK_BACKGROUND, clock_minute_hands, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b04234
ELEMENT_HEADER* clock_elements = &clock_background.header;

// GLOBAL: BF109E 0x20b04238
MOUSE_BEGIN(clock_mouse, HELPID_BF109_CLOCK, 0, 0)
MOUSE_END
