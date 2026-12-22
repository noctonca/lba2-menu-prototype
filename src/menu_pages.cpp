// The pages as data: the row tables of Options and of the game menu, Load game and Save game.
#include "OPTIONS.H"

#include "OPTIONS_INTERNAL.H"
#include "OPTIONS_WHATSNEW.H"

#include <stdio.h>

// What a build off main says: lba2cc's LBA2_VERSION_STRING and the commit's first 7. A release
// says its number alone. An example; the prototype has no build of its own to name.
const char *kMenuVersion = "0.13.3-dev 011394f";
const char *kMenuVersionString = "0.13.3-dev";  // LBA2_VERSION_STRING alone, as the log's first line has it
const char *kMenuCommit = "011394fbc247";

// The preset row: "Preset: Improved", the page's own name (2026-11-11, after playing on the
// Xbox: "Improved settings" read as a page of settings, not the preset).
const char *Menu_FormatPresetRow(char *buf, size_t n, int preset, bool changed, int lang) {
    static const MenuText kNames[2][2] = {{LABEL(MENU_LABEL_IMPROVED), LABEL(MENU_LABEL_IMPROVED_CHANGED)},
                                          {LABEL(MENU_LABEL_ORIGINAL), LABEL(MENU_LABEL_ORIGINAL_CHANGED)}};
    snprintf(buf, n, "%s: %s", MenuText_In(LABEL(MENU_LABEL_PRESET), lang),
             MenuText_In(kNames[preset][changed ? 1 : 0], lang));
    return buf;
}

static bool UndoPresetOffered() { return Presets_UndoOffered(BACK_PRESET); }
static bool UndoResetOffered() { return Presets_UndoOffered(BACK_RESET); }
int Menu_ButtonNames() { return MenuSettings_Value(S_PADNAMES); }
static bool AutoCamera() { return MenuSettings_Value(S_CAM_OUT) == 1; }  // Invert and speed only mean something with it

#define SETTING_ROW(s) {R_SETTING, NO_TEXT, s, NO_TEXT, NULL, NULL, NO_TEXT}
#define AUTO_CAMERA_ROW(s) {R_SETTING, NO_TEXT, s, NO_TEXT, NULL, AutoCamera, HELP(MENU_HELP_NEEDS_AUTO_CAMERA)}
// The 1997 rows take the game's own text from TEXT.HQR by number, as GAMEMENU.CPP does.
#define RETURN_ROW {R_RETURN, HQR(26), 0, NO_TEXT, NULL, NULL, NO_TEXT}  // "Return to previous menu"

static const Row kHubRows[] = {
    {R_RETURN, LABEL(MENU_LABEL_RETURN_GAME), 0, HELP(MENU_HELP_RETURN_GAME), NULL, NULL, NO_TEXT},
    // A trial (OPTIONS_WHATSNEW.H): there while something on it is still unseen. First, so it is in
    // view where the game menu's line sends the player; Options still opens on the preset row
    // (OpeningRow), as it always has.
    {R_CATEGORY, LABEL(MENU_LABEL_WHATS_NEW), P_WHATSNEW, HELP(MENU_HELP_WHATS_NEW), WhatsNew_Offered, NULL, NO_TEXT},
    {R_PRESET_ROW, NO_TEXT, P_PRESET, HELP(MENU_HELP_PRESET), NULL, NULL, NO_TEXT},
    {R_CATEGORY, LABEL(MENU_LABEL_LANGUAGE_INTERFACE), P_LANG, HELP(MENU_HELP_LANGUAGE_INTERFACE), NULL, NULL, NO_TEXT},
    {R_CATEGORY, LABEL(MENU_LABEL_DISPLAY_GRAPHICS), P_DISPLAY, HELP(MENU_HELP_DISPLAY_GRAPHICS), NULL, NULL, NO_TEXT},
    {R_CATEGORY, LABEL(MENU_LABEL_SOUND), P_SOUND, HELP(MENU_HELP_SOUND), NULL, NULL, NO_TEXT},
    {R_CATEGORY, LABEL(MENU_LABEL_CONTROLS_CAMERA), P_CONTROLS, HELP(MENU_HELP_CONTROLS_CAMERA), NULL, NULL, NO_TEXT},
    {R_CATEGORY, LABEL(MENU_LABEL_ADVANCED_RESET), P_ADVANCED, HELP(MENU_HELP_ADVANCED_RESET), NULL, NULL, NO_TEXT},
};

static const Row kPresetRows[] = {
    RETURN_ROW,
    {R_PRESET_CHOICE, LABEL(MENU_LABEL_IMPROVED), 0, HELP(MENU_HELP_IMPROVED), NULL, NULL, NO_TEXT},
    {R_PRESET_CHOICE, LABEL(MENU_LABEL_ORIGINAL), 1, HELP(MENU_HELP_ORIGINAL), NULL, NULL, NO_TEXT},
    {R_BACK_TO_MINE, LABEL(MENU_LABEL_UNDO_PRESET), BACK_PRESET, HELP(MENU_HELP_UNDO_PRESET), UndoPresetOffered, NULL, NO_TEXT},
};

static const Row kLangRows[] = {
    RETURN_ROW, SETTING_ROW(S_TEXT_LANG), SETTING_ROW(S_VOICE_LANG), SETTING_ROW(S_SUBTITLES),
    SETTING_ROW(S_BACKGROUND), SETTING_ROW(S_FONT),
};

static const Row kDisplayRows[] = {
    RETURN_ROW, SETTING_ROW(S_RESOLUTION), SETTING_ROW(S_FULLSCREEN), SETTING_ROW(S_VSYNC),
    SETTING_ROW(S_FPS), SETTING_ROW(S_IMAGE),
};

static const Row kSoundRows[] = {
    RETURN_ROW, SETTING_ROW(S_MASTER), SETTING_ROW(S_SFX), SETTING_ROW(S_VOICES), SETTING_ROW(S_MUSIC),
    SETTING_ROW(S_REVERSE),
};

static const Row kControlsRows[] = {
    RETURN_ROW,
    {R_ACTION, LABEL(MENU_LABEL_KEYS_BUTTONS), A_KEYS, HELP(MENU_HELP_KEYS_BUTTONS), NULL, NULL, NO_TEXT},
    SETTING_ROW(S_PADNAMES),
    SETTING_ROW(S_CAM_OUT),
    SETTING_ROW(S_CAM_IN),
    SETTING_ROW(S_MOVIE_CAM),
    AUTO_CAMERA_ROW(S_INVERT),
    AUTO_CAMERA_ROW(S_SENS),
};

static const Row kAdvancedRows[] = {
    RETURN_ROW,
    SETTING_ROW(S_FIXBUGS),
    // Always offered (decided 2026-11-03): its help carries the warning a switch once did.
    // The page holds every console setting without a row of its own: tuning for finished
    // features and the few unfinished ones, which it marks experimental.
    // Help within 750 px (2026-11-12); an experimental row's own help says it is experimental.
    {R_ACTION, LABEL(MENU_LABEL_MORE_OPTIONS), A_EXP, HELP(MENU_HELP_MORE_OPTIONS), NULL, NULL, NO_TEXT},
    // The row's value is the version, so a bug report can name the build from the menu.
    {R_ACTION, LABEL(MENU_LABEL_CONSOLE), A_CONSOLE, HELP(MENU_HELP_CONSOLE), NULL, NULL, NO_TEXT},
    {R_ACTION, LABEL(MENU_LABEL_RESET_SETTINGS), A_RESET, HELP(MENU_HELP_RESET_SETTINGS), NULL, NULL, NO_TEXT},
    {R_BACK_TO_MINE, LABEL(MENU_LABEL_UNDO_RESET), BACK_RESET, HELP(MENU_HELP_UNDO_RESET), UndoResetOffered, NULL, NO_TEXT},
};

// A fixture: today's Options page from the boot menu, to diff against lba2cc's
// `ui menu-main-options` capture.
static const Row kOriginalRows[] = {
    RETURN_ROW,
    {R_ACTION, LABEL(MENU_LABEL_DISPLAY), 0, NO_TEXT, NULL, NULL, NO_TEXT},
    {R_ACTION, HQR(11), 0, NO_TEXT, NULL, NULL, NO_TEXT},  // "Sound volume"
    {R_ACTION, LABEL(MENU_LABEL_CHOOSE_LANGUAGE), 0, NO_TEXT, NULL, NULL, NO_TEXT},
    {R_ACTION, LABEL(MENU_LABEL_ADVANCED_OPTIONS), 0, NO_TEXT, NULL, NULL, NO_TEXT},
    {R_ACTION, LABEL(MENU_LABEL_CONTROLLER), 0, NO_TEXT, NULL, NULL, NO_TEXT},
};

// The 1997 main menu (GAMEMENU.CPP RealGameMainMenu, texts 70 to 75), each row there only when
// BuildGameMainMenu would show it. No help: each row's name says what it does (docs/UX.md,
// "Rows that say what they do"); the voice speaks only when something would be lost.
static const Row kMainRows[] = {
    {R_GAME, HQR(70), M_RESUME, NO_TEXT, Game_CanResume, NULL, NO_TEXT},  // "Resume Game"
    {R_GAME, HQR(71), M_NEW, NO_TEXT, NULL, NULL, NO_TEXT},                // "New Game"
    {R_GAME, HQR(72), M_LOAD, NO_TEXT, Game_HaveSaves, NULL, NO_TEXT},     // "Load Game"
    {R_GAME, HQR(73), M_SAVE, NO_TEXT, Game_InProgress, NULL, NO_TEXT},    // "Save Game"
    {R_GAME, HQR(74), M_OPTIONS, NO_TEXT, NULL, NULL, NO_TEXT},            // "Options Menu"
    {R_GAME, HQR(75), M_QUIT, NO_TEXT, NULL, NULL, NO_TEXT},               // "Quit"
};

#define SAVE_ROW(i) {R_SAVE, NO_TEXT, i, NO_TEXT, NULL, NULL, NO_TEXT}
#define SAVE_ROWS_8(i) SAVE_ROW(i), SAVE_ROW(i + 1), SAVE_ROW(i + 2), SAVE_ROW(i + 3), SAVE_ROW(i + 4), \
    SAVE_ROW(i + 5), SAVE_ROW(i + 6), SAVE_ROW(i + 7)
#define SAVE_ROWS SAVE_ROWS_8(0), SAVE_ROWS_8(8), SAVE_ROWS_8(16), SAVE_ROWS_8(24)
// 1997's order: the named saves, then AUTOSAVE in Load game and the new save's row in Save game.
static const Row kLoadRows[] = {SAVE_ROWS, {R_AUTOSAVE, NO_TEXT, 0, NO_TEXT, Game_HaveAutosave, NULL, NO_TEXT}};
static const Row kSaveRows[] = {SAVE_ROWS, {R_NEW_SAVE, LABEL(MENU_LABEL_NEW_SAVE), 0, NO_TEXT, NULL, NULL, NO_TEXT}};
static_assert(sizeof kLoadRows / sizeof kLoadRows[0] == SAVES_MAX + 1, "a row for every save, and the autosave");
#undef SAVE_ROWS
#undef SAVE_ROWS_8
#undef SAVE_ROW

// The Options pages; Keys and buttons and its groups are filled in from bindings.cpp's tables.
#define PAGE(name, rows) {name, rows, (int)(sizeof rows / sizeof rows[0])}
Page g_menuPages[P_COUNT] = {
    PAGE(LABEL(MENU_LABEL_OPTIONS), kHubRows),
    PAGE(LABEL(MENU_LABEL_PRESET), kPresetRows),
    PAGE(LABEL(MENU_LABEL_LANGUAGE_INTERFACE), kLangRows),
    PAGE(LABEL(MENU_LABEL_DISPLAY_GRAPHICS), kDisplayRows),
    PAGE(LABEL(MENU_LABEL_SOUND), kSoundRows),
    PAGE(LABEL(MENU_LABEL_CONTROLS_CAMERA), kControlsRows),
    PAGE(LABEL(MENU_LABEL_ADVANCED_RESET), kAdvancedRows),
    {RAW("original"), kOriginalRows, (int)(sizeof kOriginalRows / sizeof kOriginalRows[0]), NULL, true},
};
const Page kMenuGamePages[3] = {PAGE(LABEL(MENU_LABEL_GAME_MENU), kMainRows), PAGE(LABEL(MENU_LABEL_LOAD_GAME), kLoadRows),
                            PAGE(LABEL(MENU_LABEL_SAVE_GAME), kSaveRows)};
#undef PAGE

