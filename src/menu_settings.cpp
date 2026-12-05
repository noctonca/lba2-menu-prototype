// The prototype's settings and presets: example values held in memory, nothing written.
// What the menu asks of them is in OPTIONS_SETTINGS.H; lba2cc answers the same calls from its
// settings tables.
#include "OPTIONS_SETTINGS.H"

#include "OPTIONS_BINDINGS.H"
#include "OPTIONS_HOST.H"
#include "OPTIONS.H"
#include "OPTIONS_PARTS.H"
#include "OPTIONS_TRACE.H"
#include "OPTIONS_UI.H"

#include <stdio.h>
#include <string.h>





// Example values only: the prototype's settings live in memory.
static const Setting kSettings[S_COUNT] = {
    {"text_lang", LABEL(MENU_LABEL_TEXT), K_CHOICE, 5,
     {LABEL(MENU_LABEL_ENGLISH), LABEL(MENU_LABEL_FRANCAIS), LABEL(MENU_LABEL_DEUTSCH), LABEL(MENU_LABEL_ESPANOL),
      LABEL(MENU_LABEL_ITALIANO), LABEL(MENU_LABEL_PORTUGUES)}, 0, 0, false,
     HELP(MENU_HELP_TEXT_LANG), NO_TEXT},
    // None plays the game without voices, as `LanguageCD: None` does in a 1997 lba2.cfg
    // (EPmager, 2026-12). lba2cc offers only the languages its data has voices for.
    {"voice_lang", LABEL(MENU_LABEL_VOICES), K_CHOICE, 3,
     {LABEL(MENU_LABEL_ENGLISH), LABEL(MENU_LABEL_FRANCAIS), LABEL(MENU_LABEL_DEUTSCH), LABEL(MENU_LABEL_NONE)}, 0, 0,
     false, HELP(MENU_HELP_VOICE_LANG), NO_TEXT},
    {"subtitles", LABEL(MENU_LABEL_SUBTITLES), K_TOGGLE, 1, {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 1, 1, false,
     HELP(MENU_HELP_SUBTITLES), NO_TEXT},
    // What the menu is drawn over (asked for 2026-11-11). Blue is menu palette 181, the
    // picture's second most common colour (picked over 196); rows and the band darken it
    // as they darken the picture. Twinsun is the holomap's planet turning once in three minutes on
    // stars (src/twinsun.cpp; asked for 2026-11-11). Off is black.
    {"background", LABEL(MENU_LABEL_BACKGROUND), K_CHOICE, 3,
     {LABEL(MENU_LABEL_PICTURE), LABEL(MENU_LABEL_BLUE), LABEL(MENU_LABEL_TWINSUN), LABEL(MENU_LABEL_OFF)}, 0, 0, false,
     HELP(MENU_HELP_BACKGROUND), HELP(MENU_HELP_BACKGROUND_MORE)},
    // The menu's letters (asked for 2026-11-11): the game font, or Zilla Slab Bold drawn at
    // the screen's resolution (src/screen_font.cpp), the face lba2cc's parked HD UI overlay chose.
    // Bold over Medium and the size, decided after play (2026-11-11).
    {"font", LABEL(MENU_LABEL_FONT), K_CHOICE, 1, {LABEL(MENU_LABEL_GAME), LABEL(MENU_LABEL_ZILLA_SLAB)}, 0, 0, false,
     HELP(MENU_HELP_FONT), HELP(MENU_HELP_FONT_MORE)},
    // Not a stored value: the row shows the screen in use and steps it through
    // Host_SizeAt's list, as F2 does. g_val keeps its fresh value; the screen is the
    // engine's, which presets (prototype only, kLook), Reset settings and their undo set.
    {"resolution", LABEL(MENU_LABEL_RESOLUTION), K_CHOICE, 9,
     {RAW("640 x 480"), RAW("768 x 480"), RAW("1024 x 480"), RAW("1280 x 720"), RAW("1280 x 800"),
      RAW("1920 x 1080"), RAW("2400 x 1080"), RAW("2560 x 1440"), RAW("3440 x 1440"), RAW("3840 x 2160")},
     5, 5, false, HELP(MENU_HELP_RESOLUTION), NO_TEXT},
    // Not a stored value either: the row shows the window as it is and turns it.
    {"fullscreen", LABEL(MENU_LABEL_FULLSCREEN), K_TOGGLE, 1,
     {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 1, 1, false,
     HELP(MENU_HELP_FULLSCREEN), NO_TEXT},
    {"vsync", LABEL(MENU_LABEL_VSYNC), K_TOGGLE, 1, {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 1, 1, false,
     HELP(MENU_HELP_VSYNC), HELP(MENU_HELP_VSYNC_MORE)},
    // Not kept in lba2.cfg: off at every start, as the console's fps and the SPEED code have it.
    {"fps", LABEL(MENU_LABEL_FRAME_RATE), K_TOGGLE, 1, {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 0, 0, false,
     HELP(MENU_HELP_FPS), HELP(MENU_HELP_FPS_MORE)},
    // Detail level and Videos (the films' size) were here: settings for 1997's machines, they
    // went to More options' From 1997 group (2026-11-11), which went when the groups became
    // lba2cc's (2026-12-03). The plan's 1997 Options page keeps them.
    {"image", LABEL(MENU_LABEL_IMAGE), K_CHOICE, 1, {LABEL(MENU_LABEL_CLASSIC), LABEL(MENU_LABEL_SMOOTH)}, 0, 0, false,
     HELP(MENU_HELP_IMAGE), HELP(MENU_HELP_IMAGE_MORE)},
    // The four volumes are the 1997 game's own texts, TEXT.HQR 23, 19, 20, 21, as lba2cc's
    // Sound page shows them today (decided 2026-12-01).
    {"master", HQR(23), K_SLIDER, 127,
     {0}, 100, 100, false, HELP(MENU_HELP_MASTER), NO_TEXT},
    {"sfx", HQR(19), K_SLIDER, 127,
     {0}, 100, 100, false, HELP(MENU_HELP_SFX), NO_TEXT},
    {"voices", HQR(20), K_SLIDER, 127,
     {0}, 110, 110, false, HELP(MENU_HELP_VOICES), NO_TEXT},
    {"music", HQR(21), K_SLIDER, 127,
     {0}, 90, 90, false, HELP(MENU_HELP_MUSIC), NO_TEXT},
    // ReverseStereo, back from More options' former From 1997 group (EPmager, 2026-11-11): speakers
    // or headphones the wrong way round are not a 1997 machine's limit. The 1997 game's label.
    {"reverse_stereo", LABEL(MENU_LABEL_REVERSE_STEREO), K_TOGGLE, 1,
     {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 0, 0, false, HELP(MENU_HELP_REVERSE_STEREO), NO_TEXT},
    // The names the prompts give the pad's buttons (EPmager, 2026-11-11: a Switch pad in a
    // browser showed Xbox names). Auto takes the connected pad's family, Xbox when none or
    // unknown; the others hold one. Was the prototype's F11 switch, which now steps it.
    {"button_names", LABEL(MENU_LABEL_BUTTON_NAMES), K_CHOICE, 3,
     {LABEL(MENU_LABEL_AUTO), LABEL(MENU_LABEL_XBOX), LABEL(MENU_LABEL_PLAYSTATION), LABEL(MENU_LABEL_NINTENDO)}, 0, 0,
     false,
     HELP(MENU_HELP_BUTTON_NAMES), HELP(MENU_HELP_BUTTON_NAMES_MORE)},
    {"cam_out", LABEL(MENU_LABEL_OUTDOORS_CAMERA), K_CHOICE, 1,
     {LABEL(MENU_LABEL_CLASSIC), LABEL(MENU_LABEL_AUTO)}, 0, 0, true,
     HELP(MENU_HELP_CAM_OUT), HELP(MENU_HELP_CAM_OUT_MORE)},
    {"cam_in", LABEL(MENU_LABEL_INDOORS_CAMERA), K_CHOICE, 1,
     {LABEL(MENU_LABEL_CLASSIC), LABEL(MENU_LABEL_FOLLOW)}, 0, 0, true,
     HELP(MENU_HELP_CAM_IN), NO_TEXT},
    // AllCameras, the 1997 "scenario cameras" (lba2cc's Movie camera, on Advanced options there):
    // off skips the outdoor shots that cut once as the hero walks in; held shots and interiors
    // stay. Camera behavior, not a machine's limit, so it sits with the cameras (2026-11-11).
    {"movie_cam", LABEL(MENU_LABEL_MOVIE_CAMERA), K_TOGGLE, 1,
     {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 1, 1, false,
     HELP(MENU_HELP_MOVIE_CAM), HELP(MENU_HELP_MOVIE_CAM_MORE)},
    {"invert", LABEL(MENU_LABEL_INVERT_CAMERA), K_TOGGLE, 1, {LABEL(MENU_LABEL_OFF), LABEL(MENU_LABEL_ON)}, 0, 0, false,
     HELP(MENU_HELP_INVERT), NO_TEXT},
    {"sensitivity", LABEL(MENU_LABEL_CAMERA_SPEED), K_SLIDER, 10, {0}, 5, 5, false,
     HELP(MENU_HELP_SENSITIVITY), NO_TEXT},
    // lba2cc's Fix retail bugs row (RetailFixes): one label with More options' group, and the
    // words today's Advanced options gives its values. lba2cc's row also has Custom.
    {"fix_bugs", LABEL(MENU_LABEL_MORE_GROUP_FIX_RETAIL), K_TOGGLE, 1,
     {LABEL(MENU_LABEL_RETAIL_FIXES_NO), LABEL(MENU_LABEL_RETAIL_FIXES_YES)}, 1, 0, true,
     HELP(MENU_HELP_FIX_BUGS), HELP(MENU_HELP_FIX_BUGS_MORE)},
};

static int g_val[S_COUNT];
static int g_preset;  // 0 Modern, 1 Classic

static const MenuText kPresetNames[2] = {LABEL(MENU_LABEL_MODERN), LABEL(MENU_LABEL_CLASSIC)};

// The languages: Reset settings leaves them as they are (the menu plan), so a player who
// reads French still reads French after a reset.
static bool IsLanguage(int s) { return s == S_TEXT_LANG || s == S_VOICE_LANG; }

// A preset also sets the look (asked for 2026-11-12, prototype only), so choosing one shows
// the difference. Classic: the 1997 picture, the game font, Classic cameras, 640 x 480.
// Modern: Twinsun, Zilla Slab, Auto and Follow cameras, the screen the prototype started at
// (the display's own size on a console). The plan has presets set the rules only; a real
// port may leave the screen alone.

struct LookDef {
    int s;
    int modern, classic;
};
static const LookDef kLook[] = {
    {S_BACKGROUND, 2, 0},  // Twinsun / Picture
    {S_FONT, 1, 0},        // Zilla Slab / Game
    {S_CAM_OUT, 1, 0},     // Auto / Classic
    {S_CAM_IN, 1, 0},      // Follow / Classic
};
static const int kLookCount = (int)(sizeof kLook / sizeof kLook[0]);

static const LookDef *Look(int s) {
    for (int i = 0; i < kLookCount; i++)
        if (kLook[i].s == s)
            return &kLook[i];
    return NULL;
}

static bool PresetSets(int s) { return kSettings[s].presetSets || Look(s); }

// What a fresh install has (= Modern).
static int FreshValue(int s) {
    const LookDef *l = Look(s);
    return l ? l->modern : kSettings[s].fresh;
}

static int PresetValue(int preset, int s) {
    if (!PresetSets(s))
        return FreshValue(s);
    if (preset != 1)
        return FreshValue(s);
    const LookDef *l = Look(s);
    return l ? l->classic : kSettings[s].classic;
}

// The screen: Classic's is 640 x 480, Modern's the native size as it is when Modern is
// chosen (EPmager, 2026-11-11: Modern took the launch size, which can be smaller).
struct ScreenSize {
    U32 w, h;
};

static ScreenSize ScreenNow() { return ScreenSize{Host_PhysW(), Host_PhysH()}; }
static ScreenSize NativeScreen() {
    ScreenSize n;
    Host_NativeSize(&n.w, &n.h);
    return n;
}
static bool SameScreen(ScreenSize a, ScreenSize b) { return a.w == b.w && a.h == b.h; }
static ScreenSize PresetScreen(int preset) { return preset == 1 ? ScreenSize{640, 480} : NativeScreen(); }

// A preset, Reset settings or an undo can cross between the one column and the wide layout
// in the middle of a frame; the view starts its scroll again at once, as at any crossing.
static void SetScreenTo(ScreenSize to) {
    if (SameScreen(to, ScreenNow()))
        return;
    if (Host_SetScreen(to.w, to.h, true))
        Menu_NoteScreen();
    Menu_SyncView();
}

// "Changed": the player's values differ from the chosen preset in a setting presets set,
// or a tuning value differs from its default (a preset puts every one back). The player's
// settings, on Options or on More options, and the screen do not mark the preset changed.
static bool PresetChanged() {
    for (int s = 0; s < S_COUNT; s++)
        if (PresetSets(s) && g_val[s] != PresetValue(g_preset, s))
            return true;
    return Tuning_PresetChanged();
}

// A settings backup, taken before a preset or Reset settings changes anything, which its
// undo row puts back. What the undo puts back and what its help names both come from the
// Covers functions, so the help names exactly what the undo changes (2026-11-11: the help
// named the five settings presets set while the undo put back every setting).
//   A preset's backup covers what presets set: their settings, the tuning values, the
//   preset and (prototype only) the screen. A player's setting changed since stays, as the
//   menu plan's Undo preset has it.
//   Reset's covers what Reset changes: every setting but the languages, every More options
//   row, the bindings, the preset and the screen.
struct Backup {
    bool have;
    bool reset;
    int val[S_COUNT];
    int exp[TUNING_MAX];
    int binds[BINDINGS_MAX];
    int preset;
    ScreenSize screen;
};
static Backup g_presetBackup;  // the preset page's Undo preset
static Backup g_resetBackup;   // the Advanced page's Undo reset

static bool CoversSetting(const Backup &b, int s) { return b.reset ? !IsLanguage(s) : PresetSets(s); }
static bool CoversExp(const Backup &b, int i) { return b.reset || Tuning_PresetsSet(i); }

static void TakeBackup(Backup &b, bool reset) {
    b.have = true;
    b.reset = reset;
    memcpy(b.val, g_val, sizeof g_val);
    Tuning_Get(b.exp);
    MenuBindings_Get(b.binds);
    b.preset = g_preset;
    b.screen = ScreenNow();
}

static const MenuText kPresetBackupNames[2] = {LABEL(MENU_LABEL_MODERN_PRESET), LABEL(MENU_LABEL_CLASSIC_PRESET)};

// What the undo would change, in the order its help names it: the preset, the settings
// (Resolution for the screen), the bindings, the More options rows. Settings in the Text
// language, More options' rows by their console names. None: the undo row is not offered.
static int BackupDiffers(const Backup &b, const char **names) {
    if (!b.have)
        return 0;
    int n = 0;
    if (b.preset != g_preset)
        names[n++] = MenuText_In(kPresetBackupNames[b.preset], Ui_Lang());
    for (int s = 0; s < S_COUNT; s++) {
        const bool differs = s == S_RESOLUTION ? !SameScreen(b.screen, ScreenNow())
                                               : CoversSetting(b, s) && b.val[s] != g_val[s];
        if (differs)
            names[n++] = MenuText_In(kSettings[s].label, Ui_Lang());
    }
    if (b.reset) {
        int now[BINDINGS_MAX];
        MenuBindings_Get(now);
        if (memcmp(b.binds, now, sizeof(int) * MenuBindings_Count()) != 0)
            names[n++] = MenuText_In(LABEL(MENU_LABEL_KEYS_BUTTONS), Ui_Lang());
    }
    int now[TUNING_MAX];
    Tuning_Get(now);
    for (int i = 0; i < Tuning_Count(); i++)
        if (CoversExp(b, i) && b.exp[i] != now[i])
            names[n++] = Tuning_Row(i).name;
    return n;
}

static bool UndoOffered(const Backup &b) {
    const char *names[BACKUP_DIFF_MAX];
    return BackupDiffers(b, names) > 0;
}

static void RestoreBackup(Backup &b) {
    for (int s = 0; s < S_COUNT; s++)
        if (CoversSetting(b, s))
            g_val[s] = b.val[s];
    int exp[TUNING_MAX];
    Tuning_Get(exp);
    for (int i = 0; i < Tuning_Count(); i++)
        if (CoversExp(b, i))
            exp[i] = b.exp[i];
    Tuning_Put(exp);
    if (b.reset)
        MenuBindings_Put(b.binds);
    g_preset = b.preset;
    b.have = false;
    SetScreenTo(b.screen);
}

static void ApplyPreset(int p) {
    if (!g_presetBackup.have)
        TakeBackup(g_presetBackup, false);
    g_preset = p;
    for (int s = 0; s < S_COUNT; s++)
        if (PresetSets(s))
            g_val[s] = PresetValue(p, s);
    Tuning_PresetDefaults();  // the tuning values; the player's rows on More options stay
    SetScreenTo(PresetScreen(p));
    Menu_Trace("apply preset=%s", MenuText_En(kPresetNames[p]));
}

// Every setting but the languages back as a fresh install has it, every More options row,
// the bindings and the preset (the menu plan's Reset settings).
static void ResetSettings() {
    bool fresh = g_preset == 0 && !Tuning_AnyChanged() && MenuBindings_AreDefault();
    for (int s = 0; s < S_COUNT; s++)
        fresh = fresh && (IsLanguage(s) || g_val[s] == FreshValue(s));
    fresh = fresh && SameScreen(ScreenNow(), NativeScreen());
    if (!fresh)  // a second reset with nothing changed keeps the first one's undo
        TakeBackup(g_resetBackup, true);
    for (int s = 0; s < S_COUNT; s++)
        if (!IsLanguage(s))
            g_val[s] = FreshValue(s);
    Tuning_Defaults();
    MenuBindings_PutDefaults();
    g_preset = 0;
    g_presetBackup.have = false;
    SetScreenTo(NativeScreen());
    Menu_Trace("reset settings");
}

static const char *ValueText(int s, char *buf, size_t n, int lang) {
    const Setting &st = kSettings[s];
    if (s == S_RESOLUTION) {
        const bool native = SameScreen(ScreenNow(), NativeScreen());
        snprintf(buf, n, "%u x %u%s%s", (unsigned)Host_PhysW(), (unsigned)Host_PhysH(), native ? " " : "",
                 native ? MenuText_In(LABEL(MENU_LABEL_MARK_NATIVE), lang) : "");
    } else if (s == S_FULLSCREEN) {
        snprintf(buf, n, "%s", MenuText_In(st.names[Host_Fullscreen() ? 1 : 0], lang));
    } else if (st.kind == K_SLIDER) {
        snprintf(buf, n, "%d", g_val[s]);
    } else {
        snprintf(buf, n, "%s", MenuText_In(st.names[g_val[s]], lang));
    }
    return buf;
}

// "Changed is a colour": differs from a fresh install, or for a setting presets
// set, from the chosen preset.
static bool ValueChanged(int s) {
    if (s == S_RESOLUTION || s == S_FULLSCREEN)
        return false;  // the player's screen, not a choice a preset makes
    return g_val[s] != PresetValue(g_preset, s);
}

static void ChangeSetting(int s, int dir) {
    if (s == S_RESOLUTION) {
        if (Host_StepScreen(dir))
            Menu_NoteScreen();
        return;
    }
    if (s == S_FULLSCREEN) {
        if (Host_SetFullscreen(!Host_Fullscreen()))
            Menu_NoteScreen();
        return;
    }
    const Setting &st = kSettings[s];
    int v = g_val[s];
    if (st.kind == K_SLIDER) {
        int step = st.max >= 100 ? 8 : 1;
        v += dir * step;
        if (v < 0)
            v = 0;
        if (v > st.max)
            v = st.max;
    } else if (st.kind == K_STEPS) {
        v += dir;
        if (v < 0)
            v = 0;
        if (v > st.max)
            v = st.max;
    } else {
        v = (v + dir + st.max + 1) % (st.max + 1);
    }
    if (v != g_val[s]) {
        g_val[s] = v;
        char buf[32];
        Menu_Trace("set %s=%s", st.id, ValueText(s, buf, sizeof buf, 0));
    }
}

// ───────────────────────────── What the menu asks ─────────────────────────────

const Setting &MenuSettings_Def(int s) { return kSettings[s]; }
int MenuSettings_Value(int s) { return g_val[s]; }
bool MenuSettings_Put(int s, int value) {
    if (value < 0 || value > kSettings[s].max)
        return false;
    g_val[s] = value;
    return true;
}
void MenuSettings_Step(int s, int dir) { ChangeSetting(s, dir); }
const char *MenuSettings_ValueText(int s, char *buf, size_t n, int lang) { return ValueText(s, buf, n, lang); }
bool MenuSettings_Changed(int s) { return ValueChanged(s); }
void MenuSettings_Fresh() {
    for (int s = 0; s < S_COUNT; s++)
        g_val[s] = FreshValue(s);
    g_preset = 0;
}
int *MenuSettings_Slot(int s) { return &g_val[s]; }

int Presets_Chosen() { return g_preset; }
MenuText Presets_Name(int preset) { return kPresetNames[preset]; }
bool Presets_Changed() { return PresetChanged(); }
void Presets_Apply(int preset) { ApplyPreset(preset); }
void MenuSettings_ResetAll() { ResetSettings(); }

static Backup &BackupOf(int which) { return which == BACK_RESET ? g_resetBackup : g_presetBackup; }
int Presets_UndoNames(int which, const char **names) { return BackupDiffers(BackupOf(which), names); }
bool Presets_UndoOffered(int which) { return UndoOffered(BackupOf(which)); }
void Presets_Undo(int which) { RestoreBackup(BackupOf(which)); }
void Presets_ForgetBackups() { g_presetBackup.have = g_resetBackup.have = false; }
