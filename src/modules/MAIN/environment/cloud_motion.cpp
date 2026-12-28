#include "daylight.h"
#include "environment.h"

// GLOBAL: MAIN 0x2094d016
CloudTextureOffset g_textureOffset;
// GLOBAL: MAIN 0x2094d01e
CloudTextureOffset g_layerOffsets[2] = { { 0x140000, 0 }, { 0x940000, 0x800000 } };
// GLOBAL: MAIN 0x2094d177
unsigned short g_savedVisibility;
// GLOBAL: MAIN 0x2094d179
unsigned long g_savedRenderBias;
// GLOBAL: MAIN 0x2094d1e8
unsigned long g_contactTime;
// GLOBAL: MAIN 0x2094d1ec
short g_contactAltitude;
// GLOBAL: MAIN 0x2094e572
unsigned short g_cumulusStatus;

static void MoveCloudTexture(unsigned short altitude, unsigned short scale);
static void CheckDelayedCloudContact();

// Original: MAIN.DLL 0x20938a38
// Retail is hand-written assembly. EDI supplies GLOBAL.
// FUNCTION: MAIN 0x20938a38
void SelectLowerCloudTexture()
{
    GLOBAL* state = ImportTable.global.state;
    state->texture_ix = g_layerOffsets[0].x;
    state->texture_iz = g_layerOffsets[0].z;
}

// Original: MAIN.DLL 0x20938a4f
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938a4f
void SetCloudScale()
{
    ImportTable.global.state->scale_factor = 0x4000;
    ImportTable.graphics2d.link->setFog(1);
}

// Original: MAIN.DLL 0x20938a87
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938a87
void SelectUpperCloudTexture()
{
    GLOBAL* state = ImportTable.global.state;
    state->texture_ix = g_layerOffsets[1].x;
    state->texture_iz = g_layerOffsets[1].z;
}

// Original: MAIN.DLL 0x20938aa4
// Retail is hand-written assembly. AX supplies altitude and CX the layer scale.
// FUNCTION: MAIN 0x20938aa4
static void MoveCloudTexture(unsigned short altitude, unsigned short scale)
{
    long x, z;
    GetCloudWind(altitude, x, z);
    g_textureOffset.z += (long)(((__int64)z * scale) >> 16);
    g_textureOffset.x += (long)(((__int64)x * scale) >> 16);
}

// Original: MAIN.DLL 0x20938acc
// Retail is hand-written assembly. AX supplies altitude, EBX and EAX return x and z.
// FUNCTION: MAIN 0x20938acc
void GetCloudWind(unsigned short altitude, long& x, long& z)
{
    GLOBAL* state = ImportTable.global.state;
    const WINDS_DEF& wind = state->average_winds;
    unsigned short direction = 0;
    unsigned short velocity = 0;
    if (altitude <= wind.wnd_up_top && altitude >= wind.wnd_up_bot) {
        direction = wind.wnd_up_dir;
        velocity = wind.wnd_up_vel;
    } else if (altitude <= wind.wnd_mid_top && altitude >= wind.wnd_mid_bot) {
        direction = wind.wnd_mid_dir;
        velocity = wind.wnd_mid_vel;
    } else if (altitude <= wind.wnd_low_top && altitude >= wind.wnd_low_bot) {
        direction = wind.wnd_low_dir;
        velocity = wind.wnd_low_vel;
    }

    short speed = (short)(((unsigned long)velocity * state->sim_speed) >> 8);
    ImportTable.utilities.link->sinCos(direction, &g_seasonSine, &g_seasonCosine);
    x = MultiplyFraction((short)-g_seasonSine, speed) * state->frame_fract;
    z = MultiplyFraction((short)-g_seasonCosine, speed) * state->frame_fract;
}

// Original: MAIN.DLL 0x20938bce
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938bce
void AdvanceCloudTextures()
{
    GLOBAL* state = ImportTable.global.state;
    if (state->visual_cloud_1.active) {
        g_textureOffset = g_layerOffsets[0];
        MoveCloudTexture(state->visual_cloud_1.altitude, 600);
        g_layerOffsets[0] = g_textureOffset;
    }
    if (state->visual_cloud_2.active) {
        g_textureOffset = g_layerOffsets[1];
        MoveCloudTexture(state->visual_cloud_2.altitude, 800);
        g_layerOffsets[1] = g_textureOffset;
    }
}

// Original: MAIN.DLL 0x20938c59
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938c59
void LimitCloudVisibility()
{
    VISIBDEF& visibility = ImportTable.global.state->average_visib_filtered;
    g_savedVisibility = visibility.visib;
    if (visibility.visib > 0x1fff)
        visibility.visib = 0x1fff;
}

// Original: MAIN.DLL 0x20938c81
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938c81
void MaximizeCloudVisibility()
{
    VISIBDEF& visibility = ImportTable.global.state->average_visib_filtered;
    g_savedVisibility = visibility.visib;
    visibility.visib = 0x7fff;
}

// Reconstruction helper for the common render-bias exchange at 0x20938ca3.
static void ExchangeRenderBias(unsigned long bias)
{
    GLOBAL* state = ImportTable.global.state;
    g_savedRenderBias = state->rbias;
    state->rbias = bias;
}

// Original: MAIN.DLL 0x20938c9e
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938c9e
void SetFullRenderBias()
{
    ExchangeRenderBias(0xffffffff);
}

// Original: MAIN.DLL 0x20938cb5
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938cb5
void ClearRenderBias()
{
    ExchangeRenderBias(0);
}

// Original: MAIN.DLL 0x20938cb9
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938cb9
void RestoreRenderBias()
{
    ExchangeRenderBias(g_savedRenderBias);
}

// Original: MAIN.DLL 0x20938cc0
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938cc0
void SetInsideCloudVisibility()
{
    GLOBAL* state = ImportTable.global.state;
    g_savedVisibility = state->average_visib_filtered.visib;
    if (state->inside_clouds)
        state->average_visib_filtered.visib = 0x7fff;
}

// Original: MAIN.DLL 0x20938ce8
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938ce8
void RestoreCloudVisibility()
{
    ImportTable.global.state->average_visib_filtered.visib = g_savedVisibility;
}

struct CumulusTransfer {
    unsigned short status;
    unsigned short block;
    unsigned short count;
    unsigned short width;
    void* data;
};

static void ExportCumulus(CumulusTransfer& transfer);

// Original: MAIN.DLL 0x20938cfc
// Retail is hand-written assembly. The far return follows the export call.
// FUNCTION: MAIN 0x20938cfc
void TransferCumulus(CumulusTransfer& transfer)
{
    ExportCumulus(transfer);
}

// Original: MAIN.DLL 0x20938d02
// Retail is hand-written assembly. The incoming carry indicates failure.
// FUNCTION: MAIN 0x20938d02
unsigned short ImportCumulus(unsigned short block, bool failed)
{
    if (failed || block != 0x384)
        return 1;
    // STC at 0x20938d0d forces the first transfer to fail.
    return 2;
}

// Original: MAIN.DLL 0x20938d64
// Retail is hand-written assembly. AX, BX, ECX, DX and ESI supply the result and
// keep their values without active cumulus clouds.
// FUNCTION: MAIN 0x20938d64
static void ExportCumulus(CumulusTransfer& transfer)
{
    GLOBAL* state = ImportTable.global.state;
    if (!state->visual_cloud_cumulus.active)
        return;
    transfer.block = 0x384;
    transfer.width = 4;
    g_cumulusStatus = 0;
    transfer.data = &g_cumulusOrigin;
    transfer.count = sizeof(g_cumulusOrigin);
    transfer.status = 7;
}

// Original: MAIN.DLL 0x20938e91
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938e91
void UpdateCloudContact()
{
    GLOBAL* state = ImportTable.global.state;
    VIEW_MODE view = state->pcurrent_viewblock->view_mode;
    if (view == VIEW_MODE_COCKPIT || view == VIEW_MODE_VIRTUAL_COCKPIT || view == VIEW_MODE_SPOT) {
        g_contactTime = state->elapsed_seconds.i;
        state->inside_a_cloud = g_cumulusFlags | g_skyCloudFlags;
    } else {
        CheckDelayedCloudContact();
    }
}

// Original: MAIN.DLL 0x20938ed6
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938ed6
static void CheckDelayedCloudContact()
{
    GLOBAL* state = ImportTable.global.state;
    if ((long)(state->elapsed_seconds.i - g_contactTime) < 10)
        return;

    const VISUALCLOUD& lower = state->visual_cloud_1;
    const VISUALCLOUD& upper = state->visual_cloud_2;
    bool inside = false;
    if (lower.active && lower.density >= 0xc000) {
        g_contactAltitude = (short)state->plane0time.alt.i;
        short base = (short)g_lowerCloud.alt.i;
        if (g_contactAltitude >= base) {
            inside = g_contactAltitude <= (short)(base + lower.height);
            if (!inside && upper.active) {
                base = (short)g_upperCloud.alt.i;
                inside = g_contactAltitude >= base &&
                         g_contactAltitude <= (short)(base + upper.height);
            }
        }
    }
    state->inside_a_cloud = inside ? 0x8005 : 0;
}
