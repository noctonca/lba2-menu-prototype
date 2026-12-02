// The bench's answer to the look door (OPTIONS_LOOK.H): Zilla Slab and the game font, the intro's
// logo with the cc, the wordmark and its fire, the proportional scale, the game drawn in code.
// lba2cc does not take this file; it answers the same calls with what it has.
#include "OPTIONS_LOOK.H"

#include "OPTIONS_INTERNAL.H"

#include "OPTIONS_PIECES.H"
#include "game_scene.h"
#include "prop_scale.h"
#include "screen_font.h"
#include "screen_picture.h"
#include "video_logo.h"
#include "word_fire.h"

#include <SVGA/SCREEN.H>

#include <string.h>

void Look_BeginFrame() {
    ScreenFont_SetSubpixel(g_menuSwZsub != 0);
    PropScale_BeginFrame();
    ScreenFont_Set(MenuSettings_Value(S_FONT));
    ScreenFont_BeginFrame();
    VideoLogo_BeginFrame();
    VideoLogo_SetIdle(g_menuSwVideologo);
    VideoLogo_SetCc(g_menuSwLogocc != 0);
}

void Look_GameBehind(float keep) {
    GameScene_Draw((U8 *)Log + TabOffLine[0], TabOffLine[1] - TabOffLine[0], Host_LogicalW(), Host_LogicalH(),
                   Game_Spot(), keep);
    ScreenPicture_NoPicture(0);
}

bool Look_LegendCanFit() { return PropScale_CanFit(); }
void Look_OverlayBegin() { VideoLogo_NoteBegin(); }
void Look_OverlayEnd() { VideoLogo_NoteEnd(); }

// A save's picture, drawn from where it left the game.
const U8 *Look_SavePicture(const GameSpot &spot) {
    static U8 picture[SAVE_PICTURE_W * SAVE_PICTURE_H];
    GameScene_Picture(picture, spot);
    return picture;
}

// The game menu is titled with the product's name, never translated (the maintainer,
// 2026-11-16; the game's logo was tried and kept for later).
#define PRODUCT_NAME "LBA2 Classic Community"

// The name as a wordmark (chosen from a mock-up, 2026-11-16): LBA large in gold, the 2 raised
// as the game's logo has it (LBA and a raised 2), and CLASSIC COMMUNITY in small spaced capitals under it,
// its capitals 8 above the first row, in the 56 px a title takes. The game font has one size:
// there, the name on one line.
struct MarkSize {
    S32 cap, supCap, supGap, subCap, subSpacing, gap, shadow, subShadow;
    float rim, supRim;  // the gold rim round LBA and round the 2
};
static const MarkSize kMarkTitle = {32, 18, 2, 10, 3, 6, 4, 2, 1.5f, 0.75f};
// In the save picture's place, 1.8 times as large, so the name fills it as the picture does
// (chosen in play over 1 and 1.5, the maintainer, 2026-11-16: at a title's size it was 1.5
// times the rows' capitals, under 40% of the place's height). The 2 keeps its 2 px gap: scaled,
// the gap after the A was 14 screen px at 1080p against 10 between L and B.
static const MarkSize kMarkPlace = {58, 32, 2, 18, 5, 11, 7, 4, 2.7f, 1.35f};
enum { MARK_ROW_GAP = 8 };
enum { INK_GOLD = 107, INK_PALE = 191 };  // the menu palette's (247,187,87) and (187,223,227)
static const char kMarkSub[] = "CLASSIC COMMUNITY";

static S32 MarkSubWidth(const MarkSize &m) {
    S32 w = 0;
    for (const char *c = kMarkSub; *c; c++) {
        const char one[2] = {*c, 0};
        w += ScreenFont_SmallWidth(one, m.subCap) + (c[1] ? m.subSpacing : 0);
    }
    return w;
}

// CLASSIC COMMUNITY, its shadow then its letters, the top of its capitals at subTop.
static void DrawMarkSub(S32 xSub, S32 subTop, const MarkSize &m) {
    for (int pass = 0; pass < 2; pass++) {
        const S32 ds = pass ? 0 : m.subShadow;
        S32 x = xSub;
        for (const char *c = kMarkSub; *c; c++) {
            const char one[2] = {*c, 0};
            ScreenFont_SmallText(x + ds, subTop + ds, one, pass ? INK_PALE : INK_BLACK, m.subCap);
            x += ScreenFont_SmallWidth(one, m.subCap) + m.subSpacing;
        }
    }
}

static bool LogoOn() { return g_menuSwVideologo && ScreenFont_On() && VideoLogo_Ready(); }

// The intro's logo for the name (switch videologo), centred on cx between top and bottom
// (both included), as wide as its height makes it. In the picture's place with logosub,
// CLASSIC COMMUNITY keeps the bottom of that space and the logo takes what is above it.
// still: the logo at rest, no build-in and no ripple, as the game menu in play has it.
static void DrawLogoTitle(S32 cx, S32 top, S32 bottom, const MarkSize &m, bool still) {
    S32 logoBottom = bottom, l = cx, r = cx;
    if (g_menuSwLogosub && !still) {
        // The line's cell reaches half a capital under its baseline, and its shadow further:
        // all of it stays above `bottom`, or the row drawn under it would take it off the screen.
        const S32 subTop = bottom + 1 - m.subShadow - (m.subCap + m.subCap / 2), wSub = MarkSubWidth(m);
        DrawMarkSub(cx - wSub / 2, subTop, m);
        logoBottom = subTop - m.gap - 1;
        l = cx - wSub / 2, r = cx - wSub / 2 + wSub - 1;
    }
    const S32 h = logoBottom - top + 1, w = (S32)(h * VideoLogo_Aspect() + 0.5f);
    const S32 x0 = cx - w / 2, x1 = x0 + w - 1;
    VideoLogo_Queue(x0, top, x1, logoBottom, still);
    Menu_Record("title", PRODUCT_NAME, "", FILL_SHADE, x0 < l ? x0 : l, top, x1 > r ? x1 : r, bottom).textLeft = x0 < l ? x0 : l;
}

// Over x0..x1, its last line MARK_ROW_GAP above firstRow.
static void DrawProductTitle(S32 x0, S32 x1, S32 firstRow, const MarkSize &m) {
    const S32 CAP = m.cap, SUP_CAP = m.supCap, SUP_GAP = m.supGap, SUB_CAP = m.subCap, GAP = m.gap, SHADOW = m.shadow,
              SUB_SHADOW = m.subShadow;
    const S32 cx = (x0 + x1 + 1) / 2;
    if (!ScreenFont_On()) {
        Ui_Title(x0, x1, firstRow - ROW_PITCH, PRODUCT_NAME, true);
        Menu_Record("title", PRODUCT_NAME, "", FILL_SHADE, x0, firstRow - ROW_PITCH, x1, firstRow - ROW_PITCH + TEXT_LINE_H)
            .textLeft = cx - Ui_TextWidthAsIs(PRODUCT_NAME) / 2;
        return;
    }
    if (LogoOn() && &m == &kMarkTitle) {
        // In play: the logo smaller, in a title's pitch less the gap to the first row, and
        // at rest (the maintainer, 2026-11-17).
        DrawLogoTitle(cx, firstRow - ROW_PITCH, firstRow - MARK_ROW_GAP - 1, m, true);
        return;
    }
    const S32 subTop = firstRow - MARK_ROW_GAP - SUB_CAP;
    const S32 top = subTop - GAP - CAP;
    const S32 wLba = ScreenFont_SmallWidth("LBA", CAP), wSup = ScreenFont_SmallWidth("2", SUP_CAP);
    // LBA centred on the line under it, the 2 hanging right of it as a superscript does.
    const S32 wMark = wLba + SUP_GAP + wSup, xMark = cx - wLba / 2;
    const S32 wSub = MarkSubWidth(m), xSub = cx - wSub / 2;
    // Fire in LBA and the 2 (word_fire.h), over their box; the shadows stay black.
    WordFire_Frame(xMark, top, xMark + wMark - 1, top + CAP - 1);
    for (int pass = 0; pass < 2; pass++) {  // the shadows, then the letters over them
        const S32 d = pass ? 0 : SHADOW, ds = pass ? 0 : SUB_SHADOW;
        if (pass) {
            // The 2's rim half LBA's: at its size a full one left little fire inside (the
            // maintainer, 2026-11-16).
            ScreenFont_SmallTextFilled(xMark, top, "LBA", INK_GOLD, CAP, m.rim);
            ScreenFont_SmallTextFilled(xMark + wLba + SUP_GAP, top, "2", INK_GOLD, SUP_CAP, m.supRim);
        } else {
            ScreenFont_SmallText(xMark + d, top + d, "LBA", INK_BLACK, CAP);
            ScreenFont_SmallText(xMark + wLba + SUP_GAP + d, top + d, "2", INK_BLACK, SUP_CAP);
        }
        S32 x = xSub;
        for (const char *c = kMarkSub; *c; c++) {
            const char one[2] = {*c, 0};
            ScreenFont_SmallText(x + ds, subTop + ds, one, pass ? INK_PALE : INK_BLACK, SUB_CAP);
            x += ScreenFont_SmallWidth(one, SUB_CAP) + m.subSpacing;
        }
    }
    const S32 l = xMark < xSub ? xMark : xSub, r = xMark + wMark > xSub + wSub ? xMark + wMark : xSub + wSub;
    Menu_Record("title", PRODUCT_NAME, "", FILL_SHADE, l, top, r - 1, subTop + SUB_CAP - 1).textLeft = l;
}

// The picture with 1997's frame round it (DrawScreenSave: DrawCadre one pixel outside),
// its top left at x, y.
static void DrawPicture(const U8 *pic, S32 x, S32 y) {
    const S32 x1 = x + SAVE_PICTURE_W - 1, y1 = y + SAVE_PICTURE_H - 1;
    GamePieces_BackupCorners(x - 1, y - 1, x1 + 1, y1 + 1);
    U8 *dst = (U8 *)Log;
    for (S32 j = 0; j < SAVE_PICTURE_H; j++)
        memcpy(dst + TabOffLine[y + j] + x, pic + j * SAVE_PICTURE_W, SAVE_PICTURE_W);
    GamePieces_Frame(x - 1, y - 1, x1 + 1, y1 + 1);
    Menu_Record("picture", "", "", FILL_SHADE, x - 1, y - 1, x1 + 1, y1 + 1);
}

// Resume game's opening: the logo rests this long once built in, then fades into the picture
// over OPEN_FADE_MS (rest chosen by the maintainer, 2026-11-18; the fade by eye).
enum { OPEN_REST_MS = 1500, OPEN_FADE_MS = 500 };
static bool g_openingDue = true;  // once a run, until the picture shows or the cursor leaves
void Menu_ReplayOpening() { g_openingDue = true; }

// The picture centred in its own place: between the last line taken above it (the title's,
// or the edge's) and the first row, the same gap above and below (the odd pixel below);
// the maintainer, 2026-11-16: it sat on the first row and far from Load game's title.
// On the first game menu the picture is Resume game's: on the other rows the product's name
// takes its place, centred in it, so the rows stay where they are (the maintainer, 2026-11-16).
void Look_PictureBetween(const U8 *pic, S32 x, S32 above, S32 firstRow, bool beforeGame) {
    const S32 frameH = SAVE_PICTURE_H + 2, free = firstRow - above - 1 - frameH;
    const S32 y = above + 1 + free / 2 + 1;
    const Row *r = Menu_CursorRow();
    const bool onResume = r && r->type == R_GAME && r->arg == M_RESUME;
    if (pic && g_openingDue) {
        // Resume game's opening: the logo builds in and rests in the picture's place, then
        // cross-fades into the picture, once a run (switch opening; the maintainer, 2026-11-18:
        // the cursor starts on Resume game, so a player resuming never saw the build-in).
        // The cursor off Resume game ends it, and coming back shows the picture.
        const S32 since = beforeGame && onResume && g_menuSwOpening && LogoOn() ? VideoLogo_SinceBuiltMs() : -1;
        if (since >= OPEN_REST_MS + OPEN_FADE_MS || !(beforeGame && onResume && g_menuSwOpening && LogoOn())) {
            g_openingDue = false;
        } else {
            const S32 lx = x - 1 + (SAVE_PICTURE_W + 2) / 2, fx1 = x + SAVE_PICTURE_W, fy1 = y + SAVE_PICTURE_H;
            const bool fading = since >= OPEN_REST_MS;
            if (fading)
                DrawPicture(pic, x, y);  // before the logo is queued: its check sees the picture
            DrawLogoTitle(lx, y - 1, y - 1 + frameH - 1, kMarkPlace, false);
            VideoLogo_Opening(x - 1, y - 1, fx1, fy1, fading ? (float)(since - OPEN_REST_MS) / OPEN_FADE_MS : -1.0f);
            return;
        }
    }
    if (!pic || (Menu_TopPage() == P_MAIN && !onResume)) {
        const MarkSize &m = kMarkPlace;
        if (LogoOn()) {  // the logo fills the picture's place, frame and all
            DrawLogoTitle(x - 1 + (SAVE_PICTURE_W + 2) / 2, y - 1, y - 1 + frameH - 1, m, false);
            return;
        }
        const S32 markH = m.cap + m.gap + m.subCap;
        DrawProductTitle(x - 1 + SAVE_PICTURE_W / 2 - COLUMN_HALF_W, x - 1 + SAVE_PICTURE_W / 2 + COLUMN_HALF_W,
                         y - 1 + (frameH - markH) / 2 + markH + MARK_ROW_GAP, m);
        return;
    }
    DrawPicture(pic, x, y);
}

void Look_ProductTitle(S32 x0, S32 x1, S32 firstRow) { DrawProductTitle(x0, x1, firstRow, kMarkTitle); }
