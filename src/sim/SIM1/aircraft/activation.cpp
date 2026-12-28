#include <math.h>
#include <fs6/fs6api.h>
#include "module/services.h"
#include "air_file.h"

extern int g_alignPending, g_autoSpoilers;
extern unsigned g_overspeedExposure;
extern unsigned char g_modelCode;
extern unsigned short g_rpmScale;
extern double g_maxSteering;

// GLOBAL: SIM1 0x22021ef8
int g_savedAutoCoord;

// Original: SIM1.sim 0x220109f0
// FUNCTION: SIM1 0x220109f0
void CopyEngineControls(ENG* dest, const ENG* source)
{
    dest->throttle_lvr_pos = source->throttle_lvr_pos;
    dest->propeller_lvr_pos = source->propeller_lvr_pos;
    dest->mixture_lvr_pos = source->mixture_lvr_pos;
    dest->starter = source->starter;
    dest->combustion = source->combustion;
    dest->n1_rpm = source->n1_rpm;
    dest->n2_rpm = source->n2_rpm;
    dest->ff_pph = source->ff_pph;
    dest->ff_pph_ssl = source->ff_pph_ssl;
    dest->torque = source->torque;
    dest->absorbed_torque = source->absorbed_torque;
    dest->thrust_lbs = source->thrust_lbs;
    dest->blade_angle_pdeg = source->blade_angle_pdeg;
    dest->lf_mag = source->lf_mag;
    dest->rt_mag = source->rt_mag;
    dest->anti_ice = source->anti_ice;
    dest->epr_bug_pos = source->epr_bug_pos;
    dest->egt_bug_pos = source->egt_bug_pos;
    dest->oil_tmp = source->oil_tmp;
    dest->oil_prs = source->oil_prs;
    dest->epr = source->epr;
    dest->egt_degC = source->egt_degC;
    dest->manifold_pressure = source->manifold_pressure;
    dest->rpm_scaler = source->rpm_scaler;
    dest->ext_ptr = source->ext_ptr;
    dest->oil_quantity = source->oil_quantity;
    dest->engine_vibration = source->engine_vibration;
    dest->hydraulic_pressure = source->hydraulic_pressure;
    dest->hydraulic_quantity = source->hydraulic_quantity;
}

// Original: SIM1.sim 0x22010b60
// FUNCTION: SIM1 0x22010b60
void InitializeSteering()
{
    g_maxSteering = 0.52356 - fabs((double)g_centerWheel.inches.z) * -0.00104712;
    if (g_maxSteering > 90.0)
        g_maxSteering = 90.0;
}

// Original: SIM1.sim 0x22010400
// FUNCTION: SIM1 0x22010400
int ActivateAircraft(AirFile* data)
{
    unsigned previousCount = ImportTable.global->number_of_engines;
    ApplyAirTransfers(data);
    g_alignPending = 1;
    ImportTable.global->landing_lights_pbh.pitch = 0;
    ImportTable.global->landing_lights_pbh.bank = 0;
    ImportTable.global->landing_lights_pbh.heading = 0;
    g_overspeedExposure = 0;
    if (ImportTable.global->ac_category == 1) {
        g_savedAutoCoord = ImportTable.global->auto_coord;
        ImportTable.global->auto_coord = 0;
    }

    short settings[6];
    settings[0] = data->record768[0];
    settings[1] = data->record768[1];
    settings[2] = data->record768[2];
    settings[3] = data->record768[3];
    settings[4] = data->record768[4];
    settings[5] = data->record768[5];
    ((SimulatorOutput*)ImportTable.remaining[2].linkage)->configure(settings);
    ImportTable.global->sim_airframe_type = g_modelCode;
    if (ImportTable.global->eng1.throttle_lvr_pos < ImportTable.global->throttle_lower_limit)
        ImportTable.global->eng1.throttle_lvr_pos = ImportTable.global->throttle_lower_limit;
    if (ImportTable.global->eng2.throttle_lvr_pos < ImportTable.global->throttle_lower_limit)
        ImportTable.global->eng2.throttle_lvr_pos = ImportTable.global->throttle_lower_limit;
    if (ImportTable.global->eng3.throttle_lvr_pos < ImportTable.global->throttle_lower_limit)
        ImportTable.global->eng3.throttle_lvr_pos = ImportTable.global->throttle_lower_limit;
    if (ImportTable.global->eng4.throttle_lvr_pos < ImportTable.global->throttle_lower_limit)
        ImportTable.global->eng4.throttle_lvr_pos = ImportTable.global->throttle_lower_limit;

    if (!ImportTable.global->aircraft_autopilot_available) {
        ImportTable.global->autop_master = 0;
        ImportTable.global->yaw_damper = 0;
    }
    if (!ImportTable.global->aircraft_vs_hold_available)
        ImportTable.global->vertical_hold = 0;
    if (!ImportTable.global->aircraft_flaps_available) {
        ImportTable.global->flaps_handle_pos = 0;
        ImportTable.global->flaps_left_pos = 0;
        ImportTable.global->flaps_right_pos = 0;
    }
    if (!ImportTable.global->smoke_system_available && ImportTable.global->smoke_enable)
        ((FS6API*)ImportTable.api.linkage)->application_event(0x10017, 0);
    if (!ImportTable.global->aircraft_pitot_heat_available)
        ImportTable.global->pitot_heat = 0;
    if (!ImportTable.global->aircraft_spoiler_available) {
        ImportTable.global->spoilers_handle_pos = 0;
        ImportTable.global->spoilers_left_pos = 0;
        ImportTable.global->spoilers_right_pos = 0;
    }
    if (!g_autoSpoilers)
        ImportTable.global->spoilers_armed = 0;
    if (!ImportTable.global->auto_throttle_rpm_available) {
        ImportTable.global->auto_throttle_arm = 0;
        ImportTable.global->auto_takeoff_power_active = 0;
    }
    if (!ImportTable.global->auto_throttle_aspd_available)
        ImportTable.global->airspeed_hold = 0;
    if (!ImportTable.global->aircraft_nav1_available)
        ImportTable.global->aircraft_nav1_obs_available = 0;
    if (!ImportTable.global->aircraft_nav2_available) {
        ImportTable.global->aircraft_nav2_obs_available = 0;
        ImportTable.global->aircraft_vor2_gauge_available = 0;
    }
    if (!ImportTable.global->aircraft_nav1_obs_available && !ImportTable.global->aircraft_nav2_obs_available)
        ImportTable.global->efis_active = 0;
    if (!ImportTable.global->aircraft_nav1_available && !ImportTable.global->aircraft_nav2_available)
        ImportTable.global->efis_active = 0;
    switch (ImportTable.global->aircraft_prop_type_available) {
    case 1: ImportTable.global->prop_adv_sel = 0; break;
    case 2: ImportTable.global->prop_adv_sel = 2; break;
    }
    ((FS6API*)ImportTable.api.linkage)->application_event(0x100e0, data->record789);
    ImportTable.global->eng1.rpm_scaler = g_rpmScale;
    ImportTable.global->eng2.rpm_scaler = g_rpmScale;
    ImportTable.global->eng3.rpm_scaler = g_rpmScale;
    ImportTable.global->eng4.rpm_scaler = g_rpmScale;

    if (ImportTable.global->gear_type == 1) {
        ImportTable.global->retractable_gear = 1;
    } else {
        ImportTable.global->retractable_gear = 0;
        ImportTable.global->gear_pos1 = ImportTable.global->gear_pos2 = ImportTable.global->gear_pos3 = 16383;
        ImportTable.global->gear_handle_pos = 16383;
    }
    ImportTable.global->sim_no_touchdown_detect = 0xfff;
    if (data->wheelCount == 1 && !ImportTable.state->attitude[1]) {
        SampleLinkage* samples = (SampleLinkage*)ImportTable.remaining[8].linkage;
        ImportTable.state->attitude[1] = samples->sampleInteger() < 0 ? 0xb0000 : -0xb0000;
    }

    if (ImportTable.global->number_of_engines > previousCount) {
        if (ImportTable.global->number_of_engines > 1)
            CopyEngineControls(&ImportTable.global->eng2, &ImportTable.global->eng1);
        if (ImportTable.global->number_of_engines > 2)
            CopyEngineControls(&ImportTable.global->eng3, &ImportTable.global->eng1);
        if (ImportTable.global->number_of_engines > 3)
            CopyEngineControls(&ImportTable.global->eng4, &ImportTable.global->eng1);
    }
    switch (ImportTable.global->engine_type) {
    case 0:
        if (ImportTable.global->eng1.starter > 4) ImportTable.global->eng1.starter = 3;
        if (ImportTable.global->eng2.starter > 4) ImportTable.global->eng2.starter = 3;
        if (ImportTable.global->eng3.starter > 4) ImportTable.global->eng3.starter = 3;
        if (ImportTable.global->eng4.starter > 4) ImportTable.global->eng4.starter = 3;
        break;
    case 1:
        if (ImportTable.global->eng1.starter > 2) ImportTable.global->eng1.starter = 2;
        if (ImportTable.global->eng2.starter > 2) ImportTable.global->eng2.starter = 2;
        if (ImportTable.global->eng3.starter > 2) ImportTable.global->eng3.starter = 2;
        if (ImportTable.global->eng4.starter > 2) ImportTable.global->eng4.starter = 2;
        break;
    }
    InitializeSteering();
    StartAircraft();
    return 1;
}

// Original: SIM1.sim 0x22010930
// FUNCTION: SIM1 0x22010930
int LoadAircraft(AIRCRAFT_CONTAINER* aircraft)
{
    AirFile data;
    if (!LoadAirFile(aircraft, &data))
        return 0;
    return ActivateAircraft(&data);
}

// Original: SIM1.sim 0x22010b40
// FUNCTION: SIM1 0x22010b40
int LoadCurrentAircraft()
{
    return LoadAircraft(&ImportTable.global->acc_plane0);
}
