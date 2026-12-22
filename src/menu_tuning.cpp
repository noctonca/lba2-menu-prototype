// More options' rows and their values: the bench's answer to the door in OPTIONS_SETTINGS.H.
//
// A copy of lba2cc's settings tables at e3a3f847: every row with a console name and no row
// in Options (cam_interior and Fix retail bugs have one), with its default, range and console
// help as written. In lba2cc the door reads those tables themselves, through Settings_Apply.
#include "OPTIONS_SETTINGS.H"

#include "OPTIONS_TRACE.H"

#include <stdio.h>
#include <string.h>

// The groups are lba2cc's (OPTIONS_SETTINGS.CPP kGroups), in its order, with its texts: a
// group's name and help are ids, so they are in every language and a group can come or go
// without moving another's. Whether a group is the player's is a field, not the page: every
// row here is on More options, and that says nothing about what a preset does to it.
static const TuningGroup kGroups[] = {
    {LABEL(MENU_LABEL_MORE_GROUP_AUTO_CAMERA), HELP(MENU_HELP_MORE_GROUP_AUTO_CAMERA), false},
    {LABEL(MENU_LABEL_MORE_GROUP_MOUSE), HELP(MENU_HELP_MORE_GROUP_MOUSE), true},
    {LABEL(MENU_LABEL_MORE_GROUP_GAMEPAD), HELP(MENU_HELP_MORE_GROUP_GAMEPAD), true},
    {LABEL(MENU_LABEL_MORE_GROUP_GRAPHICS), HELP(MENU_HELP_MORE_GROUP_GRAPHICS), true},
    {LABEL(MENU_LABEL_MORE_GROUP_SOUND), HELP(MENU_HELP_MORE_GROUP_SOUND), true},
    {LABEL(MENU_LABEL_MORE_GROUP_FIX_RETAIL), HELP(MENU_HELP_MORE_GROUP_FIX_RETAIL), true},
};
enum { GROUP_COUNT = sizeof kGroups / sizeof kGroups[0] };
static_assert(GROUP_COUNT <= TUNING_GROUP_MAX, "More options sizes its lines by TUNING_GROUP_MAX");

// A row in lba2cc's Experimental ring (OPTIONS_SETTINGS.CPP kFields) says so here: every row
// of the Auto camera and Graphics, whose heads carry the tag, and all but the first of the
// mouse and the gamepad, whose rows do.
static const TuningRow kRows[] = {
    // FOLLOWCAM.CPP FollowCamSettings
    {0, "cam_recenter_delay", "FollowCamReengageFrames", TUNING_NUMBER, 60, 0, 600, 5, {0},
     "Frames before auto-cam re-centers after a manual pan", true},
    {0, "cam_recenter_drift", "FollowCamDriftDivisor", TUNING_NUMBER, 24, 1, 200, 1, {0},
     "Auto-cam re-center drift divisor (higher = gentler)", true},
    {0, "cam_scene_carry", "FollowCamSceneCarry", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: start behind the hero in a new outdoor scene, pitch kept", true},
    {0, "cam_zone_skip", "FollowCamZoneSkip", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: leave scripted shots that only latch unfired while steering", true},
    {0, "cam_obstruct", "FollowCamObstruct", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: eased obstruction clearance in place of the classic search", true},
    {0, "cam_obstruct_hurry", "FollowCamObstructHurryDivisor", TUNING_NUMBER, 10, 1, 10, 1, {0},
     "cam_obstruct: ease divisor while the hero is hidden (1 = cut, 10 = no hurry)", true},
    {0, "cam_hd", "FollowCamHDRecompose", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam HD recompose: pull in + steepen at tall render heights", true},
    {0, "cam_hd_cap", "FollowCamHDExcessCap", TUNING_NUMBER, 0, 0, TUNING_ANY, 5, {0},
     "Cap on recompose strength so tall res converges (0 = pure linear; 70 ~= 816p)", true},
    {0, "cam_hd_pitch", "FollowCamHDPitchGain", TUNING_NUMBER, 180, -TUNING_ANY, TUNING_ANY, 5, {0},
     "HD recompose pitch gain (AlphaCam units per 1.0 of k-1)", true},
    {0, "cam_hd_dist", "FollowCamHDDistGain", TUNING_NUMBER, 27, -TUNING_ANY, TUNING_ANY, 1, {0},
     "HD recompose distance pull (% of boom per 1.0 of k-1)", true},
    {0, "cam_hd_lean", "FollowCamHDLeanGain", TUNING_NUMBER, 45, -TUNING_ANY, TUNING_ANY, 1, {0},
     "HD recompose forward-lean cut (% per 1.0 of k-1)", true},
    {0, "cam_ground", "FollowCamGround", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Auto cam: smooth terrain ground-clearance lift", true},
    {0, "cam_ground_clear", "FollowCamGroundClearance", TUNING_NUMBER, 600, 0, 20000, 50, {0},
     "Ground clearance: keep the eye this far above the ground under it", true},
    {0, "cam_manual_hold", "FollowCamManualHoldFrames", TUNING_NUMBER, 45, 0, 600, 5, {0},
     "Frames the pitch/distance auto-assist yields after a manual camera nudge", true},
    {0, "cam_hold_angle", "FollowCamHoldAngle", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Hold the manual camera rotation (free-camera); off = classic auto-recenter drift", true},
    {0, "cam_zone_return", "FollowCamZoneReturn", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: give a scripted shot's yaw and pitch back when the hero leaves its box", true},
    {0, "cam_zone_anchor", "FollowCamZoneAnchor", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Prototype: hold a latching shot's world yaw while the hero is inside its box", true},
    {0, "cam_world_anchor", "FollowCamWorldAnchor", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Prototype: hold the camera's world direction while the hero turns (off = it turns with him)", true},
    {0, "cam_world_return", "FollowCamWorldReturn", TUNING_NUMBER, 700, 0, 20000, 50, {0},
     "cam_world_anchor with cam_hold_angle 0: units walked forward that pace the return behind the hero (0 = none)", true},
    {0, "cam_ease_ms", "FollowCamEaseMs", TUNING_NUMBER, 300, 0, 5000, 50, {0},
     "Auto cam: time constant of the turn behind the hero, ms (0 = per-frame lerp, 300 = retail)", true},
    {0, "cam_target_ms", "FollowCamTargetMs", TUNING_NUMBER, 300, 0, 5000, 50, {0},
     "Auto cam: time constant of the look-at point trailing the hero, ms (0 = pinned to him, 300 = retail)", true},
    {0, "cam_shot_blend_ms", "FollowCamShotBlendMs", TUNING_NUMBER, 600, 0, 5000, 50, {0},
     "Auto cam and interior follow: blend into and out of a scripted shot or camera zone over this many ms (0 = cut)", true},
    // CONFIG_FILE.CPP MouseSettings
    {1, "mouse_confine", "MouseConfine", TUNING_CHOICE, 1, 0, 2, 1, {"Never", "Fullscreen", "Always"},
     "Keep the cursor in the window: 0 never, 1 fullscreen, 2 always"},
    {1, "cam_mouse", "MouseCamera", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Mouse camera enable", true},
    {1, "cam_mouse_drag", "MouseCameraDrag", TUNING_CHOICE, 1, 0, 1, 1, {"Free orbit", "Right-drag"},
     "Mouse camera: 1=right-drag, 0=free orbit", true},
    {1, "cam_mouse_x", "MouseSensitivityX", TUNING_NUMBER, 4, 1, 10, 1, {0}, "Mouse orbit sensitivity (1-10)", true},
    {1, "cam_mouse_y", "MouseSensitivityY", TUNING_NUMBER, 4, 1, 10, 1, {0}, "Mouse elevation sensitivity (1-10)", true},
    {1, "cam_mouse_invert", "MouseInvertY", TUNING_TOGGLE, 0, 0, 1, 1, {0}, "Invert mouse elevation", true},
    {1, "cam_mouse_div", "MouseCameraDivisor", TUNING_NUMBER, 4, 1, 16, 1, {0},
     "Mouse pixel-to-angle divisor (1-16, lower = faster)", true},
    {1, "cam_smooth", "ManualCameraSmoothing", TUNING_NUMBER, 2, 1, 16, 1, {0},
     "Manual orbit lerp divisor (1 = snap, higher = laggier)", true},
    {1, "cam_glide", "FollowCamOrbitGlide", TUNING_NUMBER, 75, 0, 95, 5, {0},
     "Orbit follow-through: % of orbit speed kept per frame after release (0 = stop dead)", true},
    // CONFIG_FILE.CPP GamepadSettings
    {2, "pad_deadzone", "GamepadDeadzone", TUNING_NUMBER, 8000, 0, 32767, 500, {0}, "Gamepad stick deadzone (SDL units 0-32767)"},
    {2, "cam_stick_analog", "GamepadCameraAnalog", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Analog right-stick camera in Auto cam", true},
    {2, "cam_stick_x", "GamepadCameraSensX", TUNING_NUMBER, 5, 1, 10, 1, {0}, "Right-stick orbit sensitivity (1-10)", true},
    {2, "cam_stick_y", "GamepadCameraSensY", TUNING_NUMBER, 5, 1, 10, 1, {0}, "Right-stick elevation sensitivity (1-10)", true},
    {2, "cam_stick_invert", "GamepadCameraInvertY", TUNING_TOGGLE, 0, 0, 1, 1, {0}, "Invert right-stick elevation", true},
    {2, "cam_stick_max_x", "GamepadCamMaxBeta", TUNING_NUMBER, 36, 1, 200, 1, {0},
     "Right-stick orbit speed ceiling (units/frame at sens 10)", true},
    {2, "cam_stick_max_y", "GamepadCamMaxAlpha", TUNING_NUMBER, 10, 1, 100, 1, {0},
     "Right-stick elevation speed ceiling (units/frame at sens 10)", true},
    // CONFIG_FILE.CPP BootSettings: the rows lba2cc lists (gfx_dither, gfx_texfilter and
    // gfx_presentfilter are on Display there). lba2cc steps quality through its tiers 1, 2, 4.
    {3, "gpu_texfilter", "GpuTexFilter", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Bilinear CLUT sampling on the GPU renderers (0 nearest, 1 bilinear)", true},
    {3, "quality", "RenderQuality", TUNING_NUMBER, 1, 1, 4, 1, {0}, "GPU render scale (1 = native, 2 = 2x, 4 = 4x)", true},
    {3, "gpuscene", "GpuScene", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Move scene layers to the GPU renderers (0 = software Log path, 1 = GPU)", true},
    // AMBIANCE.CPP: the one sound row no Options page has.
    {4, "snd_cd", "CDVolume", TUNING_NUMBER, 66, 0, 127, 8, {0}, "CD audio volume (0-127)"},
    // RETAILFIX.CPP: the master switch first, as lba2cc lists it. Here it does not turn to
    // Custom when a fix changes, as lba2cc's does (RetailFix_MenuNext).
    {5, "fix_retail", "RetailFixes", TUNING_CHOICE, 1, 0, 2, 1, {"No", "Yes", "Custom"},
     "Fix retail bugs: 0 no (the original's rules), 1 yes, 2 custom (each fix_ setting decides)"},
    {5, "fix_found_obj_walk", "RetailFixFoundObjWalk", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Retail fix: a direction held through a found-item popup still moves Twinsen afterwards"},
    {5, "fix_terrain_seams", "RetailFixTerrainSeams", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Retail fix: hairline seams show between the cubes of the outdoor ground"},
    {5, "fix_penguin_pickups", "RetailFixPenguinPickups", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Retail fix: three Meca-Penguins found lying about set your count to one instead of adding one"},
    {5, "fix_wannies_clover", "RetailFixWanniesClover", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Retail fix: the clover box in the Wannie mine comes back each visit (one taken with the fix on stays taken)"},
    {5, "fix_shared_clover", "RetailFixSharedClover", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Retail fix: Celebration's and Island CX's clover boxes share a flag (in an old save, a taken one counts as "
     "Celebration's)"},
};
enum { ROW_COUNT = sizeof kRows / sizeof kRows[0] };
static_assert(ROW_COUNT <= TUNING_MAX, "TUNING_MAX holds every row");

static int g_val[ROW_COUNT];
// The defaults from the start: filled on first use, the table drew zeros, every row
// "changed", when it was the first thing to read them.
static const bool s_valsSet = (Tuning_Defaults(), true);

int Tuning_GroupCount() { return GROUP_COUNT; }
const TuningGroup &Tuning_Group(int g) { return kGroups[g]; }
int Tuning_Count() { return ROW_COUNT; }
const TuningRow &Tuning_Row(int i) { return kRows[i]; }
int Tuning_Value(int i) { return g_val[i]; }

const char *Tuning_ValueText(int i, int v, char *buf, size_t n) {
    const TuningRow &t = kRows[i];
    if (t.kind == TUNING_TOGGLE)
        snprintf(buf, n, "%s", v ? "On" : "Off");
    else if (t.kind == TUNING_CHOICE)
        snprintf(buf, n, "%s", t.names[v]);
    else
        snprintf(buf, n, "%d", v);
    return buf;
}

void Tuning_Step(int i, int dir) {
    const TuningRow &t = kRows[i];
    int v = g_val[i];
    if (t.kind == TUNING_NUMBER) {
        v += dir * t.step;
        if (v < t.min)
            v = t.min;
        if (v > t.max)
            v = t.max;
    } else {
        v = (v + dir + t.max + 1) % (t.max + 1);
    }
    if (v != g_val[i]) {
        g_val[i] = v;
        char buf[24];
        Menu_Trace("set %s=%s", t.name, Tuning_ValueText(i, v, buf, sizeof buf));
    }
}

void Tuning_Default(int i) {
    if (g_val[i] == kRows[i].def)
        return;
    g_val[i] = kRows[i].def;
    char buf[24];
    Menu_Trace("default %s=%s", kRows[i].name, Tuning_ValueText(i, g_val[i], buf, sizeof buf));
}

bool Tuning_Set(const char *name, int value) {
    for (int i = 0; i < ROW_COUNT; i++) {
        if (strcmp(kRows[i].name, name) != 0)
            continue;
        if (value < kRows[i].min || value > kRows[i].max)
            return false;
        g_val[i] = value;
        Menu_Trace("set %s=%d (control)", name, value);
        return true;
    }
    return false;
}

bool Tuning_PresetsSet(int i) { return !kGroups[kRows[i].group].player; }

void Tuning_Get(int *out) { memcpy(out, g_val, sizeof g_val); }
void Tuning_Put(const int *in) { memcpy(g_val, in, sizeof g_val); }
void Tuning_Defaults() {
    for (int i = 0; i < ROW_COUNT; i++)
        g_val[i] = kRows[i].def;
}
void Tuning_PresetDefaults() {
    for (int i = 0; i < ROW_COUNT; i++)
        if (Tuning_PresetsSet(i))
            g_val[i] = kRows[i].def;
}
bool Tuning_AnyChanged() {
    for (int i = 0; i < ROW_COUNT; i++)
        if (g_val[i] != kRows[i].def)
            return true;
    return false;
}
bool Tuning_PresetChanged() {
    for (int i = 0; i < ROW_COUNT; i++)
        if (Tuning_PresetsSet(i) && g_val[i] != kRows[i].def)
            return true;
    return false;
}
