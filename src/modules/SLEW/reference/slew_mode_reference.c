// Readable C reference for slew/slew_mode.asm. The assembler register
// arguments are explicit GLOBAL pointers here. The retail defects are kept.
#include "module/linkage.h"
#include <fs6/view_block.h>

enum {
    CENTER_INCREMENT = 0x4000,
    QUARTER_TURN32 = 0x40000000u,
    HALF_TURN32 = 0x80000000u,
    MAP_ZOOM_LIMIT = 0x700,
    MAP_STEP_SHIFT = 4,
    PITCH_STEP_SHIFT = 8,
    BANK_STEP_SHIFT = 14,
    HEADING_STEP_SHIFT = 16,
    VERTICAL_RATE_SHIFT = 9,
    GEAR_DOWN = 0x3fff,
    MAX_ALTITUDE_METERS = 30480,
    MAX_SPEED_MAP = 0x3fffff,
    MAX_SPEED_MAP_CLAMP = 0x3ffff,
    MAX_VERTICAL_SPEED = 0x7fff,
    INPUT_SATURATION = 0x7fff,
    QUERY_GROUND_FLAGS = 0x0f
};

struct SpeedSquare {
    unsigned long lowPart;
    unsigned long highPart;
};

static int latitude_rate, longitude_rate, vertical_rate;
static short side_increment, forward_increment;
static double height_above_ground, ground_clearance, ground_elevation;
static SIF48 ground_fixed;
static struct SpeedSquare speed_squared;
static unsigned short map_mode;

// Retail stores the integer 5000 in the qword that is compared as a double.
// Its value as a double is 2.4703e-320.
static double HeightThreshold(void)
{
    union {
        unsigned __int64 bits;
        double value;
    } threshold;
    threshold.bits = 5000;
    return threshold.value;
}

// The high byte of a signed input word, sign-extended to a short.
static int HighByte(short value)
{
    return (signed char)(unsigned char)((unsigned short)value >> 8);
}

static int GearDown(const GLOBAL* state)
{
    return state->gear_pos1 >= GEAR_DOWN && state->gear_pos2 >= GEAR_DOWN &&
           state->gear_pos3 >= GEAR_DOWN;
}

// Multiply a rate by the Q15 frame time into a 32.16 value. Only the low
// 16 bits of the high dword are sign-extended, as in the retail code.
static void FrameScaled(int value, short frame, SIF48* out)
{
    unsigned __int64 shifted = (unsigned __int64)((__int64)value * frame) << 1;
    out->i = (long)(short)(unsigned short)(shifted >> 32);
    out->f = (unsigned short)(shifted >> 16);
}

// Multiply a 48-bit value in EDX:AX by 16.
static void ScaleMap48(unsigned short* fraction, unsigned long* whole)
{
    unsigned __int64 value = ((unsigned __int64)*whole << 16) | *fraction;
    value = (value << MAP_STEP_SHIFT) & 0xffffffffffffui64;
    *fraction = (unsigned short)value;
    *whole = (unsigned long)(value >> 16);
}

// Vertical step of the altitude delta. The intermediate product is shifted
// by ten bits before the 48-bit subtraction.
static void VerticalStep(int difference, short frame, SIF48* out)
{
    unsigned __int64 shifted = (unsigned __int64)((__int64)difference * frame) << 2;
    out->i = (long)(unsigned long)(shifted >> 24);
    out->f = (unsigned short)(shifted >> 8);
}

// The first square is stored and the next two are added. Retail adds the high
// dwords before the low dwords, so the carry of the high addition is added to
// the low dword and the carry of the low addition is lost.
static void StoreSquare(int value)
{
    __int64 product = (__int64)value * value;
    speed_squared.highPart = (unsigned long)((unsigned __int64)product >> 32);
    speed_squared.lowPart = (unsigned long)product;
}

static void AddSquareBadCarry(int value)
{
    __int64 product = (__int64)value * value;
    unsigned long low = (unsigned long)product;
    unsigned long high = (unsigned long)((unsigned __int64)product >> 32);
    unsigned long before = speed_squared.highPart;
    speed_squared.highPart = before + high;
    speed_squared.lowPart += low + (speed_squared.highPart < before);
}

// AX = signed 8-bit increment in the low byte. Returns the response in AX with
// the sign of the input. The magnitude grows by M += (M >> 2) + 1 once for
// every unit of |AX| and saturates at 7fffh.
// Original: SLEW.DLL 0x20a71606
static int ScaleSlewInput(int value)
{
    int sign = value;
    int magnitude = (short)value;
    int result;
    int i;
    int next;

    if (magnitude < 0)
        magnitude = -magnitude;
    if (magnitude == 0)
        return value;

    result = 0;
    for (i = 0; i < magnitude; ++i) {
        next = result + (result >> 2) + 1;
        if (next > INPUT_SATURATION) {
            result = INPUT_SATURATION;
            break;
        }
        result = next;
    }
    result = -result;
    if (sign >= 0)
        result = -result;
    return result;
}

// Original: SLEW.DLL 0x20a715d1
static void UpdateHeightAboveGround(GLOBAL* state)
{
    double altitude = (double)state->plane0time.lla.alt.i +
                      (double)(short)state->plane0time.lla.alt.f / 65536.0;
    double clearance = ground_elevation +
                       (double)(int)state->static_cg_to_ground / 65536.0;
    ground_clearance = clearance;
    height_above_ground = altitude - clearance;
}

// Original: SLEW.DLL 0x20a71020
void Update(void)
{
    GLOBAL* state = ImportTable.global.state;
    SimulatorLinkage* simulator = (SimulatorLinkage*)state->sim_module_ptr;
    short sine, cosine;
    SIF48 latitudeStep, longitudeMeters, altitudeStep;
    ANGL48 longitudeDelta;
    int s, c, side, forward, latRate, lonRate;
    short frame;
    unsigned short oldLonFraction;
    unsigned short oldLatFraction;
    int altitudeDifference;
    unsigned long clearance;
    unsigned short groundFraction;
    unsigned long groundWhole;
    unsigned short beforeFraction;
    long groundSigned;
    long altitudeSigned;
    int pitchDelta;
    unsigned long pitch;
    int verticalSpeed;
    unsigned long root;
    unsigned long slewVelocity;
    unsigned long airspeed;
    long scaledAirspeed;

    if (state->fs_clamp)
        return;

    // One-shot reset of the attitude and motion.
    if (state->slew_zero_pbh) {
        state->slew_zero_pbh = 0;
        state->plane0time.pbh.pitch = 0;
        state->plane0time.pbh.bank = 0;
        state->plane0time.pbh.heading = 0;
        simulator->ResetAngularMotion();
        UpdateHeightAboveGround(state);
        if (!(height_above_ground > HeightThreshold())) {
            simulator->ResetLinearMotion();
            if (GearDown(state))
                state->plane0time.pbh.pitch = simulator->GetInitialPitch();
        }
    }

    // A nonzero low byte of slew_reset centers all input increments.
    if ((state->slew_reset & 0xff) != 0) {
        state->slew_reset = 0;
        state->slew_ahead = 0;
        state->slew_sideways = 0;
        state->slew_bank = 0;
        state->slew_heading = 0;
        state->slew_pitch = CENTER_INCREMENT;
        state->slew_alt = CENTER_INCREMENT;
    }

    // The map view scales the increments at a zoom of 700h or more.
    map_mode = 0;
    if (state->pactive_viewblock &&
        state->pactive_viewblock->view_type == VIEW_TYPE_MAP &&
        state->pactive_viewblock->zoom_map >= MAP_ZOOM_LIMIT)
        map_mode = 1;

    forward_increment = (short)ScaleSlewInput(HighByte(state->slew_ahead));
    side_increment = (short)ScaleSlewInput(HighByte(state->slew_sideways));

    // Rotate the forward and sideways increments into the latitude and
    // longitude axes with the aircraft heading.
    ImportTable.utilities.link->sinCos(
        (unsigned short)(state->plane0time.pbh.heading >> 16), &sine, &cosine);
    s = sine;
    c = cosine;
    side = side_increment;
    forward = forward_increment;
    latRate = side * s + forward * c;
    lonRate = side * c - forward * s;
    latitude_rate = latRate;
    longitude_rate = lonRate;

    frame = state->frame_fract;
    FrameScaled(latitude_rate, frame, &latitudeStep);
    FrameScaled(longitude_rate, frame, &longitudeMeters);
    ImportTable.utilities.link->metersToLongitude(
        &longitudeMeters, &state->plane0time.lla.lat, &longitudeDelta);

    // Add the longitude step, multiplied by 16 in the map view.
    if (map_mode)
        ScaleMap48(&longitudeDelta.lo, &longitudeDelta.hi);
    oldLonFraction = state->plane0time.lla.lon.lo;
    state->plane0time.lla.lon.lo =
        (unsigned short)(oldLonFraction + longitudeDelta.lo);
    state->plane0time.lla.lon.hi +=
        longitudeDelta.hi + (state->plane0time.lla.lon.lo < oldLonFraction);

    // Subtract the latitude step, multiplied by 16 in the map view.
    if (map_mode)
        ScaleMap48(&latitudeStep.f, &latitudeStep.i);
    oldLatFraction = state->plane0time.lla.lat.f;
    state->plane0time.lla.lat.f =
        (unsigned short)(oldLatFraction - latitudeStep.f);
    state->plane0time.lla.lat.i -=
        latitudeStep.i + (oldLatFraction < latitudeStep.f);

    // Vertical rate from the altitude input, centered at 4000h.
    altitudeDifference = (short)state->slew_alt - CENTER_INCREMENT;
    vertical_rate = altitudeDifference << VERTICAL_RATE_SHIFT;
    VerticalStep(altitudeDifference, frame, &altitudeStep);
    oldLatFraction = state->plane0time.lla.alt.f;
    state->plane0time.lla.alt.f =
        (unsigned short)(oldLatFraction - altitudeStep.f);
    state->plane0time.lla.alt.i -=
        altitudeStep.i + (oldLatFraction < altitudeStep.f);

    // Query the ground and keep the aircraft above it and its gear.
    ImportTable.graphics3d.link->queryGround(
        &state->plane0time.lla, &ground_elevation, 0, 0, QUERY_GROUND_FLAGS);
    ImportTable.utilities.link->doubleToLatitude(&ground_elevation, &ground_fixed);

    clearance = 0;
    if (GearDown(state))
        clearance = state->static_cg_to_ground;

    groundFraction = ground_fixed.f;
    groundWhole = (unsigned long)ground_fixed.i;
    beforeFraction = groundFraction;
    groundFraction = (unsigned short)(groundFraction + (unsigned short)clearance);
    groundWhole += (clearance >> 16) + (groundFraction < beforeFraction);

    groundSigned = (long)groundWhole;
    altitudeSigned = state->plane0time.lla.alt.i;
    if (groundSigned > altitudeSigned ||
        (groundSigned == altitudeSigned &&
         groundFraction > state->plane0time.lla.alt.f)) {
        state->plane0time.lla.alt.i = groundSigned;
        state->plane0time.lla.alt.f = groundFraction;
        if ((unsigned short)state->slew_alt >= CENTER_INCREMENT) {
            state->slew_alt = CENTER_INCREMENT;
            if (GearDown(state))
                state->plane0time.pbh.pitch = simulator->GetInitialPitch();
            simulator->ResetAngularMotion();
            simulator->ResetLinearMotion();
        }
    }

    if ((long)MAX_ALTITUDE_METERS <= state->plane0time.lla.alt.i) {
        state->plane0time.lla.alt.i = MAX_ALTITUDE_METERS;
        state->plane0time.lla.alt.f = 0;
        if ((unsigned short)state->slew_alt <= CENTER_INCREMENT)
            state->slew_alt = CENTER_INCREMENT;
    }

    if (!state->slew_scenery_edit) {
        // Pitch input is reversed while the aircraft is banked past 90 degrees.
        pitchDelta = ((short)state->slew_pitch - CENTER_INCREMENT) << PITCH_STEP_SHIFT;
        if ((((unsigned long)state->plane0time.pbh.bank + QUARTER_TURN32) &
             0x80000000u) != 0)
            pitchDelta = -pitchDelta;

        pitch = (unsigned long)state->plane0time.pbh.pitch + (unsigned long)pitchDelta;
        if ((long)pitch < -(long)QUARTER_TURN32 || (long)pitch > (long)QUARTER_TURN32) {
            // Past 90 degrees of pitch, turn the attitude over by half a turn.
            pitch = 0u - pitch + HALF_TURN32;
            state->plane0time.pbh.bank += HALF_TURN32;
            state->plane0time.pbh.heading += HALF_TURN32;
        }
        state->plane0time.pbh.pitch = pitch;
        state->plane0time.pbh.bank +=
            ((unsigned long)(long)(short)state->slew_bank) << BANK_STEP_SHIFT;
    }
    state->plane0time.pbh.heading -=
        ((unsigned long)(long)(short)state->slew_heading) << HEADING_STEP_SHIFT;

    // Vertical speed in meters per second with 8 fraction bits, capped at 7fffh.
    vertical_rate = -vertical_rate;
    verticalSpeed = vertical_rate >> 8;
    if (verticalSpeed > MAX_VERTICAL_SPEED)
        verticalSpeed = MAX_VERTICAL_SPEED;
    state->vertical_speed = (unsigned long)verticalSpeed;

    // Retail tests the high word of each rate with a dword TEST masked by
    // 0ffffh. The sign bit can never be set, so the NEG instructions are
    // unreachable. The squares below are unaffected by the sign.
    StoreSquare(latitude_rate);
    AddSquareBadCarry(longitude_rate);
    AddSquareBadCarry(vertical_rate);

    root = ImportTable.utilities.link->squareRoot64(
        (const __int64*)&speed_squared);
    slewVelocity = (unsigned long)((long)root >> 8);
    if (map_mode)
        slewVelocity <<= MAP_STEP_SHIFT;
    state->slew_vel = slewVelocity;

    airspeed = root;
    if (map_mode) {
        if (airspeed >= MAX_SPEED_MAP)
            airspeed = MAX_SPEED_MAP_CLAMP;
        airspeed <<= MAP_STEP_SHIFT;
    }
    scaledAirspeed = (long)airspeed >> 8;
    state->airspeed_true = (unsigned long)scaledAirspeed;
    state->airspeed_indicated = (unsigned long)scaledAirspeed;
}
