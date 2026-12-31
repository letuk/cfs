// Readable C reference for landing_autopilot.asm. The register arguments
// are explicit here. SIM1 flies the commanded beam and signals completion.
#include "module/linkage.h"

enum {
    CHAIN_1_HZ = 3, LANDME_MODE = 0x100,
    HALF_TURN = 0x8000, QUARTER_TURN = 0x4000, SECTOR_BIAS = HALF_TURN + 0x1000,
    WIND_LOOKAHEAD = 6, SURFACE_WIND_MIN = 5, LOW_CLEARANCE = 30,
    MESSAGE_CLASS = 4, MESSAGE_TICKS = 90,
    MSG_INSTRUCTOR = 500, MSG_STUDENT = 501, MSG_LANDED = 504, MSG_NO_AIRPORT = 532,
    LIGHTS_EVENT = 0x100d7, SEARCH_RADIUS = 100000, RUNWAY_RECORD = 7,
    NO_RUNWAY = 0xffff, NAME_LENGTH = 31, PATTERN_HEIGHT = 305,
    FULL_TRAVEL = 0x3fff, HALF_FLAPS = 0x1fff, FIRST_FLAPS = 0xfff,
    FULL_LIMIT = 100 * 128, HALF_LIMIT = 120 * 128, FIRST_LIMIT = 140 * 128
};

typedef enum LandingState {
    IDLE, BEGIN_LANDING, SELECT_MANEUVER, TRACK_MANEUVER, RELEASE_CONTROLS,
    ANNOUNCE_RUNWAY, REPORT_LANDING
} LandingState;

enum {
    MSG_CONTINUE = 502,
    MSG_FINAL_TURN = 508,
    MSG_ENTER_DOWNWIND = 505,
    MSG_DESCEND_DOWNWIND = 506,
    MSG_TURN_BASE = 507,
    MSG_RETURN_TO_FIELD = 517,
    MSG_ENTER_AT_45 = 531,
    MSG_TURN_DOWNWIND = 510,
    MSG_DEPART = 514,
    MSG_TURN_CROSSWIND = 515,
    MSG_DESCEND_TO_PATTERN = 520
};

enum { RULE_END, FROM_FIRST, FROM_SECOND, BETWEEN_ENDS };
enum {
    CONTINUE, FINAL_TURN, ENTER_DOWNWIND, DESCEND_DOWNWIND,
    TURN_BASE, RETURN_TO_FIELD, ENTER_AT_45, TURN_DOWNWIND,
    DEPART, TURN_CROSSWIND, DEPART_WITH_FLAPS, DESCEND_TO_PATTERN
};

typedef struct LandingRule {
    int kind;
    int minAcross, minHeight, maxAlong;
    int maxAcross, maxHeight, minAlong;
    unsigned char sectors[8];
} LandingRule;

typedef struct BeamGoal {
    int origin, across, height, along;
    short incline, courseOffset;
} BeamGoal;

typedef struct Maneuver {
    void (*start)(GLOBAL*);
    void (*update)(GLOBAL*, int threshold);
    int threshold;
    unsigned message;
} Maneuver;

#pragma pack(push, 1)
typedef struct Position24 {
    unsigned char latLow;
    short latHigh;
    unsigned char lonLow;
    unsigned short lonHigh;
    unsigned char altLow;
    short altHigh;
} Position24;

typedef struct RunwayRecord {
    unsigned char type, recordSize;
    Position24 first, second;
    short runwayClass;
    char airportName[NAME_LENGTH];
    unsigned char firstNumber, secondNumber;
} RunwayRecord;
#pragma pack(pop)

typedef char CheckRecords[sizeof(LandingRule) == 36 && sizeof(BeamGoal) == 20 &&
    sizeof(Maneuver) == 16 && sizeof(RunwayRecord) == 55 ? 1 : -1];

static void LandingTick(unsigned value, unsigned data);
static void Idle(GLOBAL* state);
static void BeginLanding(GLOBAL* state);
static void SelectManeuver(GLOBAL* state);
static void TrackManeuver(GLOBAL* state);
static void ReleaseControls(GLOBAL* state);
static void AnnounceRunway(GLOBAL* state);
static void ReportLanding(GLOBAL* state);
static void KeepCourse(GLOBAL* state);
static void KeepTracking(GLOBAL* state, int threshold);
static void StartFinalTurn(GLOBAL* state);
static void StartEnterDownwind(GLOBAL* state);
static void StartDescendDownwind(GLOBAL* state);
static void StartTurnBase(GLOBAL* state);
static void StartReturnToField(GLOBAL* state);
static void StartEnterAt45(GLOBAL* state);
static void StartTurnDownwind(GLOBAL* state);
static void StartDepart(GLOBAL* state);
static void StartTurnCrosswind(GLOBAL* state);
static void StartDepartWithFlaps(GLOBAL* state);
static void StartDescendToPattern(GLOBAL* state);
static void UntilAlongMinusAbove(GLOBAL* state, int threshold);
static void UntilAcrossAbove(GLOBAL* state, int threshold);
static void UntilAcrossBelow(GLOBAL* state, int threshold);
static void UntilAlongPlusBelow(GLOBAL* state, int threshold);
static void UntilBelowAltitude(GLOBAL* state, int threshold);
static void SetGoalBeam(GLOBAL* state, const BeamGoal* goal);
static void SetReturnBeam(GLOBAL* state);
static void SetDescentBeam(GLOBAL* state);
static void ShowMessage(unsigned id);
static void LocateAircraft(GLOBAL* state);
static void FindRunway(GLOBAL* state);
static void MeasureRunway(void);
static void DecodeEndpoint(const Position24* source, LATLONALT* target);
static void SetFlaps(GLOBAL* state);

static LandingState landingState, pendingState;
static unsigned announcementTick;
static int savedAutoCoord, requestedFlaps;
static const LandingRule* activeRules;
static const Maneuver* currentManeuver;
static void (*const stateHandlers[])(GLOBAL*) = {
    Idle, BeginLanding, SelectManeuver, TrackManeuver, ReleaseControls,
    AnnounceRunway, ReportLanding
};

static LATLONALT firstEnd, secondEnd, centerPoint;
static unsigned char firstNumber, secondNumber;
static short runwayClass; // The scenery meaning of the selector is unknown.
static unsigned short runwayBearing;
static short runwaySin, runwayCos;
static int halfEast, halfLength;
static int acrossMeters, heightMeters, alongMeters;
static unsigned nearestSquare;
static unsigned short nearestHigh;
static char runwayLabel[NAME_LENGTH + 4];
static unsigned ruleNumber; // One-based scan index. No reader in this module.

// Each row is a box in runway coordinates followed by eight heading sectors.
// A zero sector skips the row. The two other classes have only a terminator.
static const LandingRule approachRules[] = {
    { BETWEEN_ENDS, -2800, 450, 2800, 2800, 99999, -2800,
      { DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN, DESCEND_TO_PATTERN } },
    { BETWEEN_ENDS, -1400, 0, 0, -300, 1000, 0,
      { ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND } },
    { FROM_SECOND, -1400, 0, 0, -300, 1000, -11000,
      { ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND } },
    { FROM_SECOND, -9000, 0, 0, -1400, 1000, -11000,
      { ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND } },
    { BETWEEN_ENDS, -9000, 0, 0, -2000, 1000, 0,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE } },
    { FROM_FIRST, -9000, 0, 3000, -2000, 1000, 0,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE } },
    { FROM_FIRST, 2000, 0, 5000, 4000, 1000, 3000,
      { TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 4000, 0, 7000, 6000, 1000, 3000,
      { TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 7000, 0, 11000, 9000, 1000, 3000,
      { TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, -4000, 0, 5000, -2000, 1000, 3000,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -6000, 0, 7000, -4000, 1000, 3000,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -9000, 0, 11000, -6000, 1000, 3000,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -9000, 0, 11000, 9000, 1000, 3000,
      { FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, 3000, 0, 3000, 9000, 1000, 0,
      { TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { BETWEEN_ENDS, 200, 0, 0, 9000, 1000, 0,
      { TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_SECOND, -300, 0, -1100, 3000, 1000, -3000,
      { TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND } },
    { FROM_SECOND, -300, 0, -3000, 3000, 1000, -11000,
      { ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { BETWEEN_ENDS, -2000, 0, 0, -1400, 1000, 0,
      { ENTER_AT_45, ENTER_AT_45, ENTER_AT_45, TURN_BASE, TURN_BASE, DESCEND_DOWNWIND, DESCEND_DOWNWIND, ENTER_AT_45 } },
    { FROM_SECOND, -300, 0, -600, 1200, 1000, -1300,
      { TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_SECOND, 200, 0, 0, 1200, 1000, -600,
      { TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_CROSSWIND } },
    { FROM_SECOND, 1200, 0, 0, 3000, 1000, -1300,
      { TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_CROSSWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 1200, 0, 1400, 3000, 1000, 0,
      { TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 600, 0, 3000, 3000, 1000, 1400,
      { TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_SECOND, -300, 0, 10, -100, 1000, -600,
      { DEPART_WITH_FLAPS, DEPART_WITH_FLAPS, DEPART_WITH_FLAPS, ENTER_DOWNWIND, ENTER_DOWNWIND, ENTER_DOWNWIND, DEPART_WITH_FLAPS, DEPART_WITH_FLAPS } },
    { FROM_SECOND, -100, 0, 10, 200, 1000, -600,
      { DEPART, DEPART, DEPART, ENTER_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, DEPART } },
    { BETWEEN_ENDS, -100, 0, 0, 200, 1000, 0,
      { DEPART, DEPART, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND, DEPART } },
    { BETWEEN_ENDS, -300, 0, 0, -100, 1000, 0,
      { DEPART_WITH_FLAPS, DEPART_WITH_FLAPS, DEPART_WITH_FLAPS, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DEPART_WITH_FLAPS, DEPART_WITH_FLAPS } },
    { FROM_FIRST, -700, 0, 3000, 600, 1000, 1400,
      { FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -2000, 0, 3000, -700, 1000, 1200,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE } },
    { FROM_FIRST, -2000, 0, 3000, -1000, 1000, 1200,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE } },
    { FROM_FIRST, -1000, 0, 1200, -700, 1000, 500,
      { TURN_BASE, TURN_BASE, TURN_BASE, TURN_BASE, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -2000, 0, 500, -1400, 1000, 0,
      { DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND } },
    { FROM_FIRST, -1400, 0, 500, -700, 1000, 0,
      { DEPART_WITH_FLAPS, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DESCEND_DOWNWIND, DEPART_WITH_FLAPS } },
    { FROM_FIRST, -700, 0, 500, -200, 1000, 0,
      { DEPART_WITH_FLAPS, CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE, DEPART_WITH_FLAPS } },
    { FROM_FIRST, -200, 0, 200, 200, 1000, 0,
      { CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE, CONTINUE } },
    { FROM_FIRST, 200, 0, 500, 1200, 1000, 0,
      { TURN_DOWNWIND, TURN_DOWNWIND, CONTINUE, CONTINUE, CONTINUE, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 600, 0, 1400, 1200, 1000, 500,
      { TURN_DOWNWIND, TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, 200, 0, 1400, 600, 1000, 500,
      { TURN_DOWNWIND, FINAL_TURN, FINAL_TURN, FINAL_TURN, FINAL_TURN, TURN_DOWNWIND, TURN_DOWNWIND, TURN_DOWNWIND } },
    { FROM_FIRST, -200, 0, 1400, 200, 1000, 200,
      { FINAL_TURN, FINAL_TURN, FINAL_TURN, CONTINUE, CONTINUE, CONTINUE, FINAL_TURN, FINAL_TURN } },
    { FROM_FIRST, -700, 0, 1400, -200, 1000, 500,
      { FINAL_TURN, CONTINUE, CONTINUE, CONTINUE, CONTINUE, FINAL_TURN, FINAL_TURN, FINAL_TURN } },
    { RULE_END }
};
static const LandingRule classOneRules[] = { { RULE_END } };
static const LandingRule otherRules[] = { { RULE_END } };

static const Maneuver maneuvers[] = {
    { KeepCourse, KeepTracking, 0, MSG_CONTINUE },
    { StartFinalTurn, UntilAlongPlusBelow, 0, MSG_FINAL_TURN },
    { StartEnterDownwind, UntilAlongMinusAbove, 0, MSG_ENTER_DOWNWIND },
    { StartDescendDownwind, UntilAlongMinusAbove, 1300, MSG_DESCEND_DOWNWIND },
    { StartTurnBase, UntilAcrossAbove, -650, MSG_TURN_BASE },
    { StartReturnToField, KeepTracking, 0, MSG_RETURN_TO_FIELD },
    { StartEnterAt45, UntilAcrossAbove, -1700, MSG_ENTER_AT_45 },
    { StartTurnDownwind, UntilAcrossBelow, -1400, MSG_TURN_DOWNWIND },
    { StartDepart, UntilAlongPlusBelow, -700, MSG_DEPART },
    { StartTurnCrosswind, UntilAcrossBelow, -1400, MSG_TURN_CROSSWIND },
    { StartDepartWithFlaps, UntilAlongPlusBelow, -2000, MSG_DEPART },
    { StartDescendToPattern, UntilBelowAltitude, 460, MSG_DESCEND_TO_PATTERN },
};

// Offsets are meters. The last two fields are signed binary angles.
static const BeamGoal FinalTarget = { FROM_FIRST, 0, -60, -928, -673, 0 };
static const BeamGoal DownwindEntry = { FROM_FIRST, -1500, 305, 2400, 0, -32768 };
static const BeamGoal DownwindDescent = { FROM_FIRST, -1500, 0, 4716, -673, -32768 };
static const BeamGoal BaseTarget = { FROM_FIRST, 1716, 0, 1500, -673, -16384 };
static const BeamGoal EntryTarget = { BETWEEN_ENDS, -1000, 305, 0, 0, -24576 };
static const BeamGoal DownwindTurn = { BETWEEN_ENDS, -2000, 305, -300, 0, 16384 };
static const BeamGoal Departure = { FROM_FIRST, 0, 420, -4000, 1092, 0 };
static const BeamGoal CrosswindTurn = { FROM_SECOND, -2000, 450, -700, 1092, 16384 };
// The table ends with an unreferenced goal.
const BeamGoal UnusedTarget = { FROM_SECOND, -200, 232, -2200, 1092, 0 };

// Original: LANDME.DLL 0x20921020
void ModuleInit(void)
{
    ImportTable.events.link->add(CHAIN_1_HZ, LandingTick);
}

// Original: LANDME.DLL 0x20921050
void ModuleDeinit(void)
{
    ImportTable.events.link->remove(CHAIN_1_HZ, LandingTick);
}

// Original: LANDME.DLL 0x20921080
void Update(void)
{
    GLOBAL* state = ImportTable.global.state;
    if (landingState == IDLE && state->land_me) {
        state->sysmode_bitmap |= LANDME_MODE;
        landingState = BEGIN_LANDING;
    }
}

// Original: LANDME.DLL 0x209210af
static void LandingTick(unsigned value, unsigned data)
{
    GLOBAL* state = ImportTable.global.state;
    if (landingState != IDLE) {
        if (landingState != RELEASE_CONTROLS) {
            if (!state->land_me)
                landingState = RELEASE_CONTROLS;
            else if (state->landme_vars.landing_complete) {
                landingState = REPORT_LANDING;
                state->landme_vars.landing_complete = 0;
            }
        }
        if ((unsigned)landingState <= REPORT_LANDING)
            stateHandlers[landingState](state);
    }
    SetFlaps(state);
}

// Original: LANDME.DLL 0x20921129
static void Idle(GLOBAL* state)
{
}

// Original: LANDME.DLL 0x2092112a
static void BeginLanding(GLOBAL* state)
{
    int crossOffset, lengthAlong;
    FindRunway(state);
    MeasureRunway();
    ImportTable.utilities.link->rotatePoint(halfEast, halfLength, runwaySin, runwayCos,
                                           &crossOffset, &lengthAlong);
    halfLength = lengthAlong;
    currentManeuver = NULL;
    if (runwayClass < 1)
        activeRules = approachRules;
    else if (runwayClass == 1)
        activeRules = classOneRules;
    else
        activeRules = otherRules;

    state->autop_master = state->altit_lock = state->apr_hold = 0;
    state->att_hold = state->bc_hold = state->gs_hold = 0;
    state->heading_lock = state->nav1_lock = state->wing_leveler = 0;
    state->yaw_damper = state->airspeed_hold = 0;
    state->yoke_pos_x = state->yoke_pos_y = state->rudped_pos = 0;

    ShowMessage(MSG_INSTRUCTOR);
    landingState = ANNOUNCE_RUNWAY;
    announcementTick = 0;
    savedAutoCoord = state->auto_coord;
    state->auto_coord = 0;
}

// Original: LANDME.DLL 0x20921277
static void SelectManeuver(GLOBAL* state)
{
    const LandingRule* rule;
    const Maneuver* selected;
    unsigned sector, choice;
    int relative;

    LocateAircraft(state);
    sector = (unsigned short)((state->plane0time.heading >> 16) - runwayBearing + SECTOR_BIAS) >> 13;
    ruleNumber = 0;
    for (rule = activeRules; ; ++rule) {
        ++ruleNumber;
        if (rule->kind == RULE_END) {
            choice = RETURN_TO_FIELD;
            break;
        }
        if (rule->kind < FROM_FIRST || rule->kind > BETWEEN_ENDS)
            return;
        if (heightMeters < rule->minHeight || heightMeters > rule->maxHeight ||
            acrossMeters < rule->minAcross || acrossMeters > rule->maxAcross)
            continue;

        if (rule->kind == BETWEEN_ENDS) {
            if (alongMeters < -halfLength || alongMeters > halfLength)
                continue;
        } else {
            relative = rule->kind == FROM_FIRST ? alongMeters - halfLength : alongMeters + halfLength;
            if (relative < rule->minAlong || relative > rule->maxAlong)
                continue;
        }
        choice = rule->sectors[sector];
        if (choice != CONTINUE)
            break;
    }

    selected = &maneuvers[choice];
    if (selected != currentManeuver) {
        currentManeuver = selected;
        ShowMessage(selected->message);
    }
    selected->start(state);
}

// Original: LANDME.DLL 0x209213a3
static void TrackManeuver(GLOBAL* state)
{
    LocateAircraft(state);
    currentManeuver->update(state, currentManeuver->threshold);
}

// Original: LANDME.DLL 0x209213b5
static void ReleaseControls(GLOBAL* state)
{
    ShowMessage(MSG_STUDENT);
    landingState = IDLE;
    state->land_me = 0;
    state->sysmode_bitmap &= ~LANDME_MODE;
    state->landme_vars.landme_autopilot_engaged = 0;
    state->auto_coord = savedAutoCoord;
}

// Original: LANDME.DLL 0x209213ef
static void AnnounceRunway(GLOBAL* state)
{
    switch (announcementTick++) {
    case 1:
        if (nearestHigh == NO_RUNWAY) {
            ShowMessage(MSG_NO_AIRPORT);
            pendingState = RELEASE_CONTROLS;
        } else {
            ImportTable.messages.link->show(runwayLabel, MESSAGE_CLASS, MESSAGE_TICKS, 0);
            pendingState = SELECT_MANEUVER;
        }
        break;
    case 4:
        landingState = pendingState;
        break;
    }
}

// Original: LANDME.DLL 0x20921467
static void ReportLanding(GLOBAL* state)
{
    ShowMessage(MSG_LANDED);
    landingState = RELEASE_CONTROLS;
}

// Original: LANDME.DLL 0x2092147c
static void KeepCourse(GLOBAL* state)
{
}

// Reconstruction adapter for the same empty slot in the update table.
static void KeepTracking(GLOBAL* state, int threshold)
{
    KeepCourse(state);
}

// Original: LANDME.DLL 0x2092147d
static void StartFinalTurn(GLOBAL* state)
{
    SetGoalBeam(state, &FinalTarget);
    state->landme_vars.airspeed_set = 65;
    requestedFlaps = FULL_TRAVEL;
    state->landme_vars.gear_set = FULL_TRAVEL;

    if (!(state->time_of_day_master & 1) && !state->landing_lights)
        ImportTable.api.link->application_event(LIGHTS_EVENT, 0);
}

// Original: LANDME.DLL 0x209214e1
static void StartEnterDownwind(GLOBAL* state)
{
    SetGoalBeam(state, &DownwindEntry);
    state->landme_vars.airspeed_set = 75;
    requestedFlaps = FIRST_FLAPS;
    state->landme_vars.gear_set = FULL_TRAVEL;
}

// Original: LANDME.DLL 0x20921508
static void StartDescendDownwind(GLOBAL* state)
{
    SetGoalBeam(state, &DownwindDescent);
    state->landme_vars.airspeed_set = 75;
    requestedFlaps = HALF_FLAPS;
    state->landme_vars.gear_set = FULL_TRAVEL;
}

// Original: LANDME.DLL 0x2092152f
static void StartTurnBase(GLOBAL* state)
{
    SetGoalBeam(state, &BaseTarget);
    state->landme_vars.airspeed_set = 70;
    requestedFlaps = HALF_FLAPS;
}

// Original: LANDME.DLL 0x2092154d
static void StartReturnToField(GLOBAL* state)
{
    SetReturnBeam(state);
    state->landme_vars.airspeed_set = 120;
    requestedFlaps = 0;
}

// Original: LANDME.DLL 0x2092156b
static void StartEnterAt45(GLOBAL* state)
{
    SetGoalBeam(state, &EntryTarget);
    state->landme_vars.airspeed_set = 80;
    requestedFlaps = FIRST_FLAPS;
    state->landme_vars.gear_set = FULL_TRAVEL;
}

// Original: LANDME.DLL 0x20921592
static void StartTurnDownwind(GLOBAL* state)
{
    SetGoalBeam(state, &DownwindTurn);
    state->landme_vars.airspeed_set = 90;
    requestedFlaps = FIRST_FLAPS;
    state->landme_vars.gear_set = FULL_TRAVEL;
}

// Original: LANDME.DLL 0x209215b9
static void StartDepart(GLOBAL* state)
{
    SetGoalBeam(state, &Departure);
    state->landme_vars.airspeed_set = 80;
    requestedFlaps = 0;
    state->landme_vars.gear_set = 0;
}

// Original: LANDME.DLL 0x209215e0
static void StartTurnCrosswind(GLOBAL* state)
{
    SetGoalBeam(state, &CrosswindTurn);
    state->landme_vars.airspeed_set = 80;
    requestedFlaps = 0;
    state->landme_vars.gear_set = 0;
}

// Original: LANDME.DLL 0x20921607
static void StartDepartWithFlaps(GLOBAL* state)
{
    SetGoalBeam(state, &Departure);
    state->landme_vars.airspeed_set = 80;
    requestedFlaps = FIRST_FLAPS;
    state->landme_vars.gear_set = 0;
}

// Original: LANDME.DLL 0x2092162e
static void StartDescendToPattern(GLOBAL* state)
{
    SetDescentBeam(state);
    state->landme_vars.airspeed_set = 120;
    requestedFlaps = 0;
    state->landme_vars.gear_set = 0;
}

// Reconstruction helper for the common wind projection. The comparison
// routines return the two operands as a signed ordering in C.
static int WindOffset(const GLOBAL* state, int factor)
{
    short cosine;
    unsigned short direction = state->ambient_wind_dir - state->landme_vars.beam_direction;
    ImportTable.utilities.link->sinCos(direction, NULL, &cosine);
    return (int)((__int64)factor * cosine * state->ambient_wind_vel >> 16);
}

// Original: LANDME.DLL 0x2092169a
static int CompareAlongMinus(const GLOBAL* state, int threshold)
{
    int position = alongMeters - halfLength;
    int limit = threshold + WindOffset(state, WIND_LOOKAHEAD);
    return (position > limit) - (position < limit);
}

// Original: LANDME.DLL 0x2092170d
static int CompareAcross(const GLOBAL* state, int threshold)
{
    int position = acrossMeters;
    int limit = threshold + WindOffset(state, -WIND_LOOKAHEAD);
    return (position > limit) - (position < limit);
}

// Original: LANDME.DLL 0x2092177a
static int CompareAlongPlus(const GLOBAL* state, int threshold)
{
    int position = alongMeters + halfLength;
    int limit = threshold + WindOffset(state, WIND_LOOKAHEAD);
    return (position > limit) - (position < limit);
}

// Original: LANDME.DLL 0x20921650
void UntilAlongMinusBelow(GLOBAL* state, int threshold)
{
    if (CompareAlongMinus(state, threshold) < 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921658
static void UntilAcrossBelow(GLOBAL* state, int threshold)
{
    if (CompareAcross(state, threshold) < 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921660
static void UntilAlongMinusAbove(GLOBAL* state, int threshold)
{
    if (CompareAlongMinus(state, threshold) > 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921668
static void UntilAcrossAbove(GLOBAL* state, int threshold)
{
    if (CompareAcross(state, threshold) > 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921670
static void UntilAlongPlusBelow(GLOBAL* state, int threshold)
{
    if (CompareAlongPlus(state, threshold) < 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921678
void UntilAlongPlusAbove(GLOBAL* state, int threshold)
{
    if (CompareAlongPlus(state, threshold) > 0)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x20921680
static void UntilBelowAltitude(GLOBAL* state, int threshold)
{
    if (state->plane0time.lla.alt.i < threshold)
        landingState = SELECT_MANEUVER;
}

// Original: LANDME.DLL 0x209217ed
static void SetGoalBeam(GLOBAL* state, const BeamGoal* goal)
{
    LANDME_VARIABLES* controls = &state->landme_vars;
    LATLONALT* target = &controls->beam_target;
    int along = goal->along;
    int east, north, eastQ16;
    ANGL48 longitude;

    controls->beam_incline = goal->incline;
    controls->beam_direction = runwayBearing + goal->courseOffset;
    if (goal->origin <= FROM_FIRST)
        along += halfLength;
    else if (goal->origin == FROM_SECOND)
        along -= halfLength;

    ImportTable.utilities.link->rotatePoint(goal->across, along, (short)-runwaySin,
                                           runwayCos, &east, &north);
    target->lat.f = 0;
    target->lat.i = centerPoint.lat.i + north;
    eastQ16 = (unsigned)east << 16;
    ImportTable.utilities.link->shortMetersToLongitude(&eastQ16, &centerPoint.lat, &longitude);
    target->lon.lo = 0;
    target->lon.hi = centerPoint.lon.hi + longitude.hi;
    target->alt.f = 0;
    target->alt.i = centerPoint.alt.i + (centerPoint.alt.f >= 0x8000) + goal->height;
    controls->landme_autopilot_engaged = 1;
    landingState = TRACK_MANEUVER;
}

// Reconstruction helper for the common altitude calculation at 0x20921986 and 0x209219de.
static void EngageAtPatternHeight(GLOBAL* state)
{
    int ground = (unsigned long)state->ground_alt >> 8;
    int field = centerPoint.alt.i;
    if (state->plane0time.lla.alt.i - ground <= LOW_CLEARANCE)
        field = ground;
    state->landme_vars.beam_target.alt.f = 0;
    state->landme_vars.beam_target.alt.i = field + PATTERN_HEIGHT;
    state->landme_vars.landme_autopilot_engaged = 1;
}

// Original: LANDME.DLL 0x20921916
static void SetReturnBeam(GLOBAL* state)
{
    LANDME_VARIABLES* controls = &state->landme_vars;
    int distance;
    ImportTable.main.link->computeBearing(&centerPoint, &state->plane0time.lla,
                                          &controls->beam_direction, &distance);
    controls->beam_incline = 0;
    controls->beam_target.lat.f = controls->beam_target.lon.lo = 0;
    controls->beam_target.lat.i = centerPoint.lat.i;
    controls->beam_target.lon.hi = centerPoint.lon.hi;
    EngageAtPatternHeight(state);
}

// Original: LANDME.DLL 0x209219ca
static void SetDescentBeam(GLOBAL* state)
{
    // This path retains the previous horizontal target, incline and state.
    state->landme_vars.beam_direction = (unsigned short)((state->plane0time.heading >> 16) + QUARTER_TURN);
    EngageAtPatternHeight(state);
}

// Original: LANDME.DLL 0x20921a21
static void ShowMessage(unsigned id)
{
    char buffer[256];
    ImportTable.api.link->resource_string_get(id, buffer, sizeof(buffer));
    ImportTable.messages.link->show(buffer, MESSAGE_CLASS, MESSAGE_TICKS, 0);
}

// Reconstruction helper. The fraction subtraction borrows from the whole part.
static int MetersFrom(const SIF48* point, const SIF48* origin)
{
    return point->i - origin->i - (point->f < origin->f);
}

// Reconstruction helper for the wrapped difference of two longitudes.
static ANGL48 LongitudeFrom(const ANGL48* point, const ANGL48* origin)
{
    ANGL48 delta;
    delta.pad = 0;
    delta.lo = point->lo - origin->lo;
    delta.hi = point->hi - origin->hi - (point->lo < origin->lo);
    return delta;
}

// Original: LANDME.DLL 0x20921a93
static void LocateAircraft(GLOBAL* state)
{
    const LATLONALT* aircraft = &state->plane0time.lla;
    ANGL48 longitude = LongitudeFrom(&aircraft->lon, &centerPoint.lon);
    SIF48 east;
    int north = MetersFrom(&aircraft->lat, &centerPoint.lat);
    heightMeters = MetersFrom(&aircraft->alt, &centerPoint.alt);
    ImportTable.utilities.link->longitudeToMeters(&longitude, &aircraft->lat, &east);
    ImportTable.utilities.link->rotatePoint(east.i, north, runwaySin, runwayCos,
                                           &acrossMeters, &alongMeters);
}

// Original: LANDME.DLL 0x20921b8f
static void FindRunway(GLOBAL* state)
{
    const LATLONALT* aircraft = &state->plane0time.lla;
    void* record;
    int size;
    unsigned short next = 0;
    unsigned number;
    int last;
    static const char sides[] = " LRC";

    ImportTable.facilities.link->setSearchBounds(aircraft, SEARCH_RADIUS, &state->far_scan_bound);
    nearestHigh = NO_RUNWAY;
    while (ImportTable.facilities.link->nextSceneryRecord(next, &record, &size)) {
        RunwayRecord* runway = (RunwayRecord*)record;
        ANGL48 longitude;
        SIF48 east;
        int north;
        unsigned __int64 distance, best;

        next = 1;
        if (runway->type != RUNWAY_RECORD)
            continue;

        // Only the first end enters the distance calculation. The search
        // truncates both coordinates to their whole parts before subtraction.
        longitude.pad = longitude.lo = 0;
        longitude.hi = ((unsigned)runway->first.lonHigh << 16) |
                       ((unsigned)runway->first.lonLow << 8);
        longitude.hi -= aircraft->lon.hi;
        ImportTable.utilities.link->longitudeToMeters(&longitude, &aircraft->lat, &east);
        north = (runway->first.latHigh * 256 + runway->first.latLow) * 2 - aircraft->lat.i;
        distance = (unsigned __int64)((__int64)east.i * east.i) + (__int64)north * north;
        distance &= 0xffffffffffffui64;
        best = ((unsigned __int64)nearestHigh << 32) | nearestSquare;
        if (distance >= best)
            continue;

        nearestHigh = (unsigned short)(distance >> 32);
        nearestSquare = (unsigned)distance;
        runwayClass = runway->runwayClass;
        firstNumber = runway->firstNumber;
        secondNumber = runway->secondNumber;
        DecodeEndpoint(&runway->first, &firstEnd);
        DecodeEndpoint(&runway->second, &secondEnd);
        ImportTable.api.link->memory_set(runwayLabel, 0, sizeof(runwayLabel));
        ImportTable.api.link->memory_copy(runwayLabel, runway->airportName, NAME_LENGTH);
    }

    // On failure the original still processes the previous endpoints and name.
    MeasureRunway();
    if ((short)state->average_winds.wnd_surf_vel >= SURFACE_WIND_MIN &&
        (short)(runwayBearing + HALF_TURN - state->average_winds.wnd_surf_dir + QUARTER_TURN) < 0) {
        LATLONALT position = firstEnd;
        unsigned char endNumber = firstNumber;
        firstEnd = secondEnd;
        secondEnd = position;
        firstNumber = secondNumber;
        secondNumber = endNumber;
    }

    number = firstNumber & 63;
    // The predecrement in retail skips the final character of a full name.
    for (last = NAME_LENGTH - 2; last > 0 && runwayLabel[last] == ' '; --last)
        continue;
    if (last > 0) {
        runwayLabel[last + 2] = (char)('0' + number / 10);
        runwayLabel[last + 3] = (char)('0' + number % 10);
        runwayLabel[last + 4] = sides[firstNumber >> 6];
    }
}

// Reconstruction helper for the unsigned midpoint, preserving a carry out
// of bit 47. A signed latitude crossing zero can wrap to the wrong hemisphere.
static unsigned __int64 Midpoint(unsigned first, unsigned short firstFraction,
                                  unsigned second, unsigned short secondFraction)
{
    unsigned __int64 a = ((unsigned __int64)first << 16) | firstFraction;
    unsigned __int64 b = ((unsigned __int64)second << 16) | secondFraction;
    return (a + b) >> 1;
}

// Original: LANDME.DLL 0x20921ddf
static void MeasureRunway(void)
{
    unsigned __int64 midpoint;
    SIF48 east;
    ANGL48 longitude;
    UtilityLinkage* utilities = ImportTable.utilities.link;

    midpoint = Midpoint(firstEnd.lat.i, firstEnd.lat.f, secondEnd.lat.i, secondEnd.lat.f);
    centerPoint.lat.i = (long)(midpoint >> 16);
    centerPoint.lat.f = (unsigned short)midpoint;
    midpoint = Midpoint(firstEnd.lon.hi, firstEnd.lon.lo, secondEnd.lon.hi, secondEnd.lon.lo);
    centerPoint.lon.hi = (unsigned long)(midpoint >> 16);
    centerPoint.lon.lo = (unsigned short)midpoint;
    midpoint = Midpoint(firstEnd.alt.i, firstEnd.alt.f, secondEnd.alt.i, secondEnd.alt.f);
    centerPoint.alt.i = (long)(midpoint >> 16);
    centerPoint.alt.f = (unsigned short)midpoint;

    halfLength = MetersFrom(&firstEnd.lat, &centerPoint.lat);
    longitude = LongitudeFrom(&firstEnd.lon, &centerPoint.lon);
    utilities->longitudeToMeters(&longitude, &firstEnd.lat, &east);
    halfEast = east.i;
    runwayBearing = (unsigned short)utilities->vectorAngle(halfEast, halfLength);
    utilities->sinCos(runwayBearing, &runwaySin, &runwayCos);
}

// Original: LANDME.DLL 0x20921f45
static void DecodeEndpoint(const Position24* source, LATLONALT* target)
{
    int altitude = source->altHigh * 256 + source->altLow;
    ImportTable.utilities.link->convertPosition24(source, target);
    target->alt.f = (unsigned short)((unsigned)altitude << 8);
    target->alt.i = altitude >> 8;
}

// Original: LANDME.DLL 0x20921f85
static void SetFlaps(GLOBAL* state)
{
    unsigned speed = state->airspeed_indicated;
    short extension = 0;
    if (requestedFlaps >= FULL_TRAVEL && speed <= FULL_LIMIT)
        extension = FULL_TRAVEL;
    else if (requestedFlaps >= HALF_FLAPS && speed <= HALF_LIMIT)
        extension = HALF_FLAPS;
    else if (requestedFlaps >= FIRST_FLAPS && speed <= FIRST_LIMIT)
        extension = FIRST_FLAPS;
    state->landme_vars.flaps_set = extension;
}
