// More options' rows and their values: the bench's answer to the door in OPTIONS_SETTINGS.H.
//
// A copy of lba2cc's settings tables at e3a3f847: every row with a console name and no row
// in Options (cam_interior and Fix retail bugs have one), with its default, range and console
// help as written. In lba2cc the door reads those tables themselves, through Settings_Apply.
#include "OPTIONS_SETTINGS.H"

#include "OPTIONS_TRACE.H"

#include <stdio.h>
#include <string.h>

// The groups are where a row is declared; naming them needs a field those tables do not
// have yet. Whether a group is the player's is a field, not the page: every row here is on
// More options, and that says nothing about what a preset does to it.
static const TuningGroup kGroups[] = {
    {"Auto camera", "The Auto camera's timings, zones and HD framing.", false},
    {"Mouse", "How the mouse turns the camera.", true},
    {"Gamepad", "The right stick's camera and the stick deadzone.", true},
    {"Graphics", "Shading, and the filters on the picture.", true},
    {"From 1997", "For the machines of 1997. Today's machines play best as they are.", true},
};
enum { GROUP_COUNT = sizeof kGroups / sizeof kGroups[0] };
static_assert(GROUP_COUNT <= TUNING_GROUP_MAX, "More options sizes its lines by TUNING_GROUP_MAX");

// The rows lba2cc calls experimental (docs/CAMERA.md marks them so, CHANGELOG "experimental
// and off by default") say so; the rest tune finished features. The settings tables have no
// field for it yet: the menu plan's ring field would give it.
static const TuningRow kRows[] = {
    // FOLLOWCAM.CPP FollowCamSettings
    {0, "cam_recenter_delay", "FollowCamReengageFrames", TUNING_NUMBER, 60, 0, 600, 5, {0},
     "Frames before auto-cam re-centers after a manual pan"},
    {0, "cam_recenter_drift", "FollowCamDriftDivisor", TUNING_NUMBER, 24, 1, 200, 1, {0},
     "Auto-cam re-center drift divisor (higher = gentler)"},
    {0, "cam_scene_carry", "FollowCamSceneCarry", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: start behind the hero in a new outdoor scene, pitch kept"},
    {0, "cam_zone_skip", "FollowCamZoneSkip", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: leave scripted shots that only latch unfired while steering"},
    {0, "cam_obstruct", "FollowCamObstruct", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: eased obstruction clearance in place of the classic search"},
    {0, "cam_obstruct_hurry", "FollowCamObstructHurryDivisor", TUNING_NUMBER, 10, 1, 10, 1, {0},
     "cam_obstruct: ease divisor while the hero is hidden (1 = cut, 10 = no hurry)"},
    {0, "cam_hd", "FollowCamHDRecompose", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam HD recompose: pull in + steepen at tall render heights"},
    {0, "cam_hd_cap", "FollowCamHDExcessCap", TUNING_NUMBER, 0, 0, TUNING_ANY, 5, {0},
     "Cap on recompose strength so tall res converges (0 = pure linear; 70 ~= 816p)"},
    {0, "cam_hd_pitch", "FollowCamHDPitchGain", TUNING_NUMBER, 180, -TUNING_ANY, TUNING_ANY, 5, {0},
     "HD recompose pitch gain (AlphaCam units per 1.0 of k-1)"},
    {0, "cam_hd_dist", "FollowCamHDDistGain", TUNING_NUMBER, 27, -TUNING_ANY, TUNING_ANY, 1, {0},
     "HD recompose distance pull (% of boom per 1.0 of k-1)"},
    {0, "cam_hd_lean", "FollowCamHDLeanGain", TUNING_NUMBER, 45, -TUNING_ANY, TUNING_ANY, 1, {0},
     "HD recompose forward-lean cut (% per 1.0 of k-1)"},
    {0, "cam_ground", "FollowCamGround", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Auto cam: smooth terrain ground-clearance lift"},
    {0, "cam_ground_clear", "FollowCamGroundClearance", TUNING_NUMBER, 600, 0, 20000, 50, {0},
     "Ground clearance: keep the eye this far above the ground under it"},
    {0, "cam_manual_hold", "FollowCamManualHoldFrames", TUNING_NUMBER, 45, 0, 600, 5, {0},
     "Frames the pitch/distance auto-assist yields after a manual camera nudge"},
    {0, "cam_hold_angle", "FollowCamHoldAngle", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Hold the manual camera rotation (free-camera); off = classic auto-recenter drift"},
    {0, "cam_zone_return", "FollowCamZoneReturn", TUNING_TOGGLE, 1, 0, 1, 1, {0},
     "Auto cam: give a scripted shot's yaw and pitch back when the hero leaves its box"},
    {0, "cam_zone_anchor", "FollowCamZoneAnchor", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Prototype: hold a latching shot's world yaw while the hero is inside its box", true},
    {0, "cam_world_anchor", "FollowCamWorldAnchor", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Prototype: hold the camera's world direction while the hero turns (off = it turns with him)", true},
    {0, "cam_world_return", "FollowCamWorldReturn", TUNING_NUMBER, 700, 0, 20000, 50, {0},
     "cam_world_anchor with cam_hold_angle 0: units walked forward that pace the return behind the hero (0 = none)"},
    {0, "cam_ease_ms", "FollowCamEaseMs", TUNING_NUMBER, 300, 0, 5000, 50, {0},
     "Auto cam: time constant of the turn behind the hero, ms (0 = per-frame lerp, 300 = retail, 600 = the lerp at "
     "60 fps)"},
    {0, "cam_target_ms", "FollowCamTargetMs", TUNING_NUMBER, 300, 0, 5000, 50, {0},
     "Auto cam: time constant of the look-at point trailing the hero, ms (0 = pinned to him, 300 = retail)"},
    {0, "cam_shot_blend_ms", "FollowCamShotBlendMs", TUNING_NUMBER, 600, 0, 5000, 50, {0},
     "Auto cam and interior follow: blend into and out of a scripted shot or camera zone over this many ms (0 = cut)"},
    // CONFIG_FILE.CPP MouseSettings
    {1, "mouse_confine", "MouseConfine", TUNING_CHOICE, 1, 0, 2, 1, {"Never", "Fullscreen", "Always"},
     "Keep the cursor in the window: 0 never, 1 fullscreen, 2 always"},
    {1, "cam_mouse", "MouseCamera", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Mouse camera enable"},
    {1, "cam_mouse_drag", "MouseCameraDrag", TUNING_CHOICE, 1, 0, 1, 1, {"Free orbit", "Right-drag"},
     "Mouse camera: 1=right-drag, 0=free orbit"},
    {1, "cam_mouse_x", "MouseSensitivityX", TUNING_NUMBER, 4, 1, 10, 1, {0}, "Mouse orbit sensitivity (1-10)"},
    {1, "cam_mouse_y", "MouseSensitivityY", TUNING_NUMBER, 4, 1, 10, 1, {0}, "Mouse elevation sensitivity (1-10)"},
    {1, "cam_mouse_invert", "MouseInvertY", TUNING_TOGGLE, 0, 0, 1, 1, {0}, "Invert mouse elevation"},
    {1, "cam_mouse_div", "MouseCameraDivisor", TUNING_NUMBER, 4, 1, 16, 1, {0},
     "Mouse pixel-to-angle divisor (1-16, lower = faster)"},
    {1, "cam_smooth", "ManualCameraSmoothing", TUNING_NUMBER, 2, 1, 16, 1, {0},
     "Manual orbit lerp divisor (1 = snap, higher = laggier)"},
    {1, "cam_glide", "FollowCamOrbitGlide", TUNING_NUMBER, 75, 0, 95, 5, {0},
     "Orbit follow-through: % of orbit speed kept per frame after release (0 = stop dead)"},
    // CONFIG_FILE.CPP GamepadSettings
    {2, "pad_deadzone", "GamepadDeadzone", TUNING_NUMBER, 8000, 0, 32767, 500, {0}, "Gamepad stick deadzone (SDL units 0-32767)"},
    {2, "cam_stick_analog", "GamepadCameraAnalog", TUNING_TOGGLE, 1, 0, 1, 1, {0}, "Analog right-stick camera in Auto cam"},
    {2, "cam_stick_x", "GamepadCameraSensX", TUNING_NUMBER, 5, 1, 10, 1, {0}, "Right-stick orbit sensitivity (1-10)"},
    {2, "cam_stick_y", "GamepadCameraSensY", TUNING_NUMBER, 5, 1, 10, 1, {0}, "Right-stick elevation sensitivity (1-10)"},
    {2, "cam_stick_invert", "GamepadCameraInvertY", TUNING_TOGGLE, 0, 0, 1, 1, {0}, "Invert right-stick elevation"},
    {2, "cam_stick_max_x", "GamepadCamMaxBeta", TUNING_NUMBER, 36, 1, 200, 1, {0},
     "Right-stick orbit speed ceiling (units/frame at sens 10)"},
    {2, "cam_stick_max_y", "GamepadCamMaxAlpha", TUNING_NUMBER, 10, 1, 100, 1, {0},
     "Right-stick elevation speed ceiling (units/frame at sens 10)"},
    // CONFIG_FILE.CPP BootSettings
    {3, "gfx_dither", "DitherShading", TUNING_TOGGLE, 0, 0, 1, 1, {0},
     "Ordered dither on Gouraud shade rows (softens 16-step banding)"},
    {3, "gfx_texfilter", "TextureFilter", TUNING_CHOICE, 0, 0, 2, 1, {"Off", "Horizontal", "Bilinear"},
     "Texture filtering: 0 off, 1 horizontal, 2 bilinear"},
    {3, "gfx_presentfilter", "PresentFilter", TUNING_CHOICE, 0, 0, 2, 1, {"Nearest", "Linear", "Pixel art"},
     "Filter stretching the frame to the window: 0 nearest, 1 linear, 2 pixelart"},
    // Rows the 1997 Options had for the machines of the day, moved off the Modern pages
    // (decided 2026-11-11). They have no console name: they keep their game labels, and the
    // 1997 Options page (the plan's step 10) keeps them where they were.
    {4, "Detail level", "DetailLevel", TUNING_CHOICE, 3, 0, 3, 1, {"Low", "Medium", "High", "Full"},
     "For slow machines: each step down takes away animated water, rain, the far scenery, then shadows."},
    // Named as lba2cc's glossary names it: "Movies at original size / Movies fit to screen".
    {4, "Movies", "FullScreen", TUNING_CHOICE, 1, 0, 1, 1, {"At original size", "Fit to screen"},
     "For slow CD drives: the movies fit to the screen, or play at their original size."},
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
