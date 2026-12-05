#include "OPTIONS_UI.H"

#include "OPTIONS_PIECES.H"
#include "OPTIONS_HOST.H"
#include "screen_font.h"
#include "prop_scale.h"

#include <SVGA/BOX.H>
#include <SVGA/CLIP.H>
#include <SVGA/FONT.H>
#include <SVGA/GRAPH.H>
#include <SVGA/FIL_LINE.H>
#include <SVGA/PLOT.H>
#include <SVGA/SCREEN.H>

#include "OPTIONS_LANG.H"
#include "pad_icons.h"

#include <iterator>
#include <set>
#include <string>
#include <math.h>
#include <stdio.h>
#include <string.h>

extern "C" U8 Font8x8[256 * 8];

void Ui_RowBackground(S32 x0, S32 y0, S32 x1, S32 y1, RowFill fill) {
    GamePieces_BackupCorners(x0, y0, x1, y1);
    switch (fill) {
    case FILL_CURSOR:
        GamePieces_FireBar(x0, y0, x1, y1, PLASMA_CURSOR);
        break;
    case FILL_CURRENT:
        GamePieces_FireBar(x0, y0, x1, y1, PLASMA_CURRENT);
        break;
    default:
        GamePieces_Shade(x0, y0, x1, y1, MENU_SHADE_LVL);
        break;
    }
    GamePieces_Frame(x0, y0, x1, y1);
}

void Ui_Panel(S32 x0, S32 y0, S32 x1, S32 y1, S32 level) {
    GamePieces_BackupCorners(x0, y0, x1, y1);
    GamePieces_Shade(x0, y0, x1, y1, level);
    GamePieces_Frame(x0, y0, x1, y1);
}

// The game-font texts are drawn and measured in the Text language: one place, so every
// width the layout and the checks take is the translated one. A text with letters that
// lang/menu.tsv lacks is drawn as it is and noted for the self test.
static int s_lang;
static std::set<std::string> s_missed;

void Ui_SetLang(int lang) { s_lang = lang; }
int Ui_Lang() { return s_lang; }

// What a translation has nothing to do with: no letters, or a number first (a
// resolution, the version).
static bool HasLetters(const char *s) {
    if (*s >= '0' && *s <= '9')
        return false;
    for (; *s; s++)
        if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z'))
            return true;
    return false;
}

static const char *TrWhole(const char *s, int lang) {
    if (const char *t = Lang_Label(s, lang))
        return t;
    if (HasLetters(s))
        s_missed.insert(s);
    return s;
}

// A text named by its English, in a language: the Text language for what is drawn (Ui_Tr),
// another for a caller that names one (MenuText_In).
const char *Ui_TrIn(const char *s, int lang) {
    if (lang <= 0 || !s)
        return s;
    if (const char *t = Lang_Label(s, lang))
        return t;
    // A marked text, "Name (current)", "Name (changed)" or "1920 x 1080 (native)": the text and the mark each
    // on its own.
    static const char *const kMarks[] = {"(current)", "(changed)", "(native)"};
    const size_t n = strlen(s);
    for (const char *mark : kMarks) {
        const size_t m = strlen(mark);
        if (n > m + 1 && s[n - m - 1] == ' ' && !strcmp(s + n - m, mark)) {
            static char marked[4][256];
            static int at;
            char *out = marked[at++ & 3];
            std::string name(s, n - m - 1);
            snprintf(out, sizeof marked[0], "%s %s", Ui_TrIn(name.c_str(), lang), TrWhole(mark, lang));
            return out;
        }
    }
    // A one-column row, "Label: Value": each side on its own.
    const char *colon = strstr(s, ": ");
    if (!colon)
        return TrWhole(s, lang);
    static char ring[8][256];
    static int next;
    char *out = ring[next++ & 7];
    std::string label(s, colon - s);
    snprintf(out, sizeof ring[0], "%s: %s", TrWhole(label.c_str(), lang), TrWhole(colon + 2, lang));
    return out;
}

const char *Ui_Tr(const char *s) { return Ui_TrIn(s, s_lang); }

int Ui_MissedCount() { return (int)s_missed.size(); }
const char *Ui_MissedAt(int i) {
    std::set<std::string>::const_iterator it = s_missed.begin();
    std::advance(it, i);
    return it->c_str();
}
void Ui_ClearMissed() { s_missed.clear(); }

S32 Ui_TextWidthAsIs(const char *s) { return ScreenFont_On() ? ScreenFont_Width(s) : SizeFont((char *)s); }

S32 Ui_TextInkWidthAsIs(const char *s) {
    if (ScreenFont_On())
        return ScreenFont_InkWidth(s);
    return s[0] ? SizeFont((char *)s) - InterLeave : 0;
}

void Ui_TextAsIs(S32 x, S32 y, const char *s, U8 colour) {
    if (ScreenFont_On()) {
        ScreenFont_Text(x, y, s, colour);
        return;
    }
    if (PropScale_TextOnTop()) {
        PropScale_Text(x, y, x, y, x + SizeFont((char *)s), y + TEXT_LINE_H, [&] {
            ColorFont(colour);
            Font(x, y, s);
        });
        return;
    }
    ColorFont(colour);
    Font(x, y, s);
}

// The 1997 swing (GAMEMENU.CPP DrawOneChoice, "Shake Baby, shake..."): text wider than its
// room is clipped to it, and under the cursor it slides left until its end shows, then back,
// at 48 px a second (InitMove(&MoveChoice, 48)), from the start each time the text changes.
// A fallback: the self test still reports text that does not fit.
enum { SWING_PX_PER_S = 48 };
static char s_swingText[256];
static U32 s_swingStart;

S32 Ui_TextInRoom(S32 x, S32 right, S32 y, const char *s, U8 colour, bool swing) {
    S32 w = Ui_TextWidthAsIs(s), room = right - x + 1;
    if (w <= room) {
        Ui_TextAsIs(x, y, s, colour);
        return w;
    }
    S32 off = 0;
    if (swing) {
        if (strcmp(s, s_swingText) != 0) {
            snprintf(s_swingText, sizeof s_swingText, "%s", s);
            s_swingStart = Host_TimeMs();
        }
        S32 travel = w - room;
        S32 d = (S32)((Host_TimeMs() - s_swingStart) * SWING_PX_PER_S / 1000) % (2 * travel);
        off = d <= travel ? -d : -(2 * travel - d);
    }
    const ClipSave clip;
    SetClip(x > ClipXMin ? x : ClipXMin, ClipYMin, right < ClipXMax ? right : ClipXMax, ClipYMax);
    Ui_TextAsIs(x + off, y, s, colour);
    clip.Restore();
    return w;
}

S32 Ui_TextWidth(const char *s) { return Ui_TextWidthAsIs(Ui_Tr(s)); }
S32 Ui_TextInkWidth(const char *s) { return Ui_TextInkWidthAsIs(Ui_Tr(s)); }
void Ui_Text(S32 x, S32 y, const char *s, U8 colour) { Ui_TextAsIs(x, y, Ui_Tr(s), colour); }

void Ui_TextShadow(S32 x, S32 y, const char *s, U8 colour) {
    Ui_Text(x + 2, y + 4, s, INK_BLACK);
    Ui_Text(x, y, s, colour);
}

static S32 s_backRight;
static bool s_titled;
static S32 s_titleX0, s_titleY;

void Ui_SetBackRight(S32 x1) { s_backRight = x1; }

bool Ui_FirstTitle(S32 *x0, S32 *y) {
    *x0 = s_titleX0, *y = s_titleY;
    return s_titled;
}

// A title's own swing, so it and the cursor's row each keep their place.
static char s_titleSwingText[256];
static U32 s_titleSwingStart;

// Centred on its span; with the corner Back on its line, right of the button: centred on the
// span still when that clears it, else on what the button leaves. Too wide for that room (a
// translation), it swings in it as a long 1997 row does (GAMEMENU.CPP DrawOneChoice), its
// shadow with it.
S32 Ui_Title(S32 x0, S32 x1, S32 y, const char *s, bool asIs) {
    if (!asIs)
        s = Ui_Tr(s);
    if (!s_titled) {
        s_titled = true;
        s_titleX0 = x0, s_titleY = y;
    }
    const S32 w = Ui_TextWidthAsIs(s);
    const S32 from = s_backRight > 0 && s_backRight + 16 > x0 ? s_backRight + 16 : x0;  // the button's edge and a gap
    S32 x = (x0 + x1 + 1) / 2 - w / 2;
    if (x < from)
        x = (from + x1 + 1) / 2 - w / 2;
    if (x >= from) {
        Ui_TextAsIs(x + 4, y + 4, s, INK_BLACK);
        Ui_TextAsIs(x, y, s, INK_WHITE);
        return y + ROW_PITCH;  // the title takes one row's pitch
    }
    if (strcmp(s, s_titleSwingText) != 0) {
        snprintf(s_titleSwingText, sizeof s_titleSwingText, "%s", s);
        s_titleSwingStart = Host_TimeMs();
    }
    const S32 travel = w - (x1 - from + 1);
    const S32 d = (S32)((Host_TimeMs() - s_titleSwingStart) * SWING_PX_PER_S / 1000) % (2 * travel);
    const S32 off = d <= travel ? -d : -(2 * travel - d);
    const ClipSave clip;
    SetClip(from > ClipXMin ? from : ClipXMin, ClipYMin, x1 + 4 < ClipXMax ? x1 + 4 : ClipXMax, ClipYMax);
    Ui_TextAsIs(from + off + 4, y + 4, s, INK_BLACK);
    Ui_TextAsIs(from + off, y, s, INK_WHITE);
    clip.Restore();
    return y + ROW_PITCH;
}

static void Triangle(S32 tipX, S32 yc, S32 dir, U8 colour) {
    // 10 wide, 19 tall, pointing left (dir -1) or right (dir +1): about the
    // weight of the corner arrow sprites at the game font's size.
    for (S32 i = 0; i < 10; i++) {
        S32 x = tipX - dir * i;
        Line(x, yc - i, x, yc + i, colour);
    }
}

void Ui_Arrow(S32 tipX, S32 yc, S32 dir) {
    Triangle(tipX + 1, yc + 2, dir, INK_BLACK);
    Triangle(tipX, yc, dir, INK_WHITE);
}

void Ui_ChangeMarks(S32 leftX, S32 rightX, S32 yc) {
    // Black first, offset like the dialogue shadow at a smaller step.
    Triangle(leftX + 1, yc + 2, -1, INK_BLACK);
    Triangle(rightX + 1, yc + 2, +1, INK_BLACK);
    Triangle(leftX, yc, -1, INK_WHITE);
    Triangle(rightX, yc, +1, INK_WHITE);
}

void Ui_Steps(S32 xRight, S32 yc, S32 count, S32 lit, S32 *outLeft) {
    const S32 w = 22, h = 20, gap = 6;
    S32 x = xRight + 1 - count * w - (count - 1) * gap;
    if (outLeft)
        *outLeft = x;
    for (S32 i = 0; i < count; i++) {
        S32 x0 = x + i * (w + gap), y0 = yc - h / 2;
        S32 x1 = x0 + w - 1, y1 = y0 + h - 1;
        if (i < lit)  // GAMEMENU.CPP: the slider plasma, as the 1997 slider fill
            GamePieces_FireBar(x0 + 1, y0 + 1, x1, y1 - 1, PLASMA_SLIDER);
        else
            GamePieces_Shade(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 4);
        Line(x0, y0, x1, y0, COUL_UP_BLUE);
        Line(x0, y0, x0, y1, COUL_UP_BLUE);
        Line(x1, y0 + 1, x1, y1, COUL_DOWN_BLUE);
        Line(x0 + 1, y1, x1, y1, COUL_DOWN_BLUE);
    }
}

S32 Ui_WordWidth(const char *s, S32 scale) {
    return ScreenFont_On() ? ScreenFont_SmallWidth(s, 7 * scale) : Ui_SmallWidth(s, scale);
}

void Ui_Word(S32 x, S32 y, const char *s, U8 colour, S32 scale) {
    if (ScreenFont_On())
        ScreenFont_SmallText(x, y, s, colour, 7 * scale);
    else
        Ui_Small(x, y, s, colour, scale);
}

S32 Ui_SmallWidth(const char *s, S32 scale) {
    return (S32)strlen(s) * 8 * scale;
}

static void SmallInLog(S32 x, S32 y, const char *s, U8 colour, S32 scale);

void Ui_Small(S32 x, S32 y, const char *s, U8 colour, S32 scale) {
    if (PropScale_TextOnTop()) {
        const S32 n = (S32)strlen(s);
        if (n)
            PropScale_Text(x, y, x, y, x + n * 8 * scale - 1, y + 8 * scale - 1,
                           [&] { SmallInLog(x, y, s, colour, scale); });
        return;
    }
    SmallInLog(x, y, s, colour, scale);
}

static void SmallInLog(S32 x, S32 y, const char *s, U8 colour, S32 scale) {
    U8 *log = (U8 *)Log;
    for (; *s; s++, x += 8 * scale) {
        const U8 *glyph = &Font8x8[(U8)*s * 8];
        for (S32 row = 0; row < 8; row++) {
            U8 bits = glyph[row];
            for (S32 col = 0; col < 8; col++) {
                if (!(bits & (0x80 >> col)))
                    continue;
                for (S32 dy = 0; dy < scale; dy++) {
                    S32 py = y + row * scale + dy;
                    if (py < ClipYMin || py > ClipYMax)
                        continue;
                    for (S32 dx = 0; dx < scale; dx++) {
                        S32 px = x + col * scale + dx;
                        if (px >= ClipXMin && px <= ClipXMax)
                            log[TabOffLine[py] + px] = colour;
                    }
                }
            }
        }
    }
}

// The rows a capital takes in the 8x8 font ('H'): a chip centres these, so every chip in a
// row keeps one baseline whatever its letters.
static void CapRows(S32 *top, S32 *bottom) {
    S32 t = -1, b = -1;
    for (S32 row = 0; row < 8; row++)
        if (Font8x8['H' * 8 + row]) {
            if (t < 0)
                t = row;
            b = row;
        }
    *top = t < 0 ? 0 : t, *bottom = b < 0 ? 7 : b;
}

// Where s's ink starts so that it sits in the middle of a w by h box at x, y.
// pad: the family whose buttons s names (pad_icons.h), whose cells ink as the buttons do.
static void CentreInk(S32 x, S32 y, S32 w, S32 h, const char *s, S32 scale, int pad, S32 *tx, S32 *ty) {
    S32 l, r, t, b;
    if (!PadIcons_InkColumns(s, pad, &l, &r))
        l = 0, r = PadIcons_Width(s, 1, pad) - 1;
    CapRows(&t, &b);
    *tx = x + (w - (r - l + 1) * scale) / 2 - l * scale;
    *ty = y + (h - (b - t + 1) * scale) / 2 - t * scale;
}

static ChipBox s_chips[64];
static int s_chipCount;

void Ui_BeginFrame() {
    s_chipCount = 0;
    s_titled = false;
}

int Ui_ChipBoxes(const ChipBox **out) {
    *out = s_chips;
    return s_chipCount;
}

static void NoteChip(S32 x0, S32 y0, S32 x1, S32 y1, const char *key, S32 scale, bool plain, bool legend, int pad) {
    if (s_chipCount >= (int)(sizeof s_chips / sizeof s_chips[0]))
        return;
    ChipBox &c = s_chips[s_chipCount++];
    c.x0 = x0, c.y0 = y0, c.x1 = x1, c.y1 = y1, c.scale = scale, c.plain = plain, c.legend = legend, c.pad = pad;
    snprintf(c.key, sizeof c.key, "%s", key);
}

S32 Ui_ChipWidth(const char *key, S32 scale, int pad) {
    if (const char *and_ = strchr(key, CHIP_AND[0])) {
        std::string first(key, and_ - key);
        return Ui_ChipWidth(first.c_str(), scale, pad) + CHIP_AND_GAP * scale + Ui_ChipWidth(and_ + 1, scale, pad);
    }
    // A one-letter key is square, as a keycap or a pad's button (EPmager, 2026-11-12); a
    // button drawn as the pad shows it is one letter.
    if (PadIcons_Width(key, 1, pad) == 8)
        return Ui_KeyChipHeight(scale);
    return PadIcons_Width(key, scale, pad) + 8 * scale;
}

int g_menuRoleInk = 1;

// The Xbox pad's A green and B red (pad_icons.cpp), so a keyboard's Enter and Esc read as
// the pad's A and B do.
enum : U8 { INK_ROLE_CONFIRM = 140, INK_ROLE_BACK = 74 };

bool Ui_IsRoleInk(U8 c) { return c == INK_ROLE_CONFIRM || c == INK_ROLE_BACK; }

static void ChipBody(S32 x, S32 y, S32 x1, S32 y1, bool cadre, bool lit);
static U8 ChipInk(bool lit, int roles);

S32 Ui_Chip(S32 x, S32 y, const char *key, S32 scale, bool lit, int pad, int roles) {
    if (const char *and_ = strchr(key, CHIP_AND[0])) {
        std::string first(key, and_ - key);
        S32 w = Ui_Chip(x, y, first.c_str(), scale, lit, pad, roles & 3) + CHIP_AND_GAP * scale;
        return w + Ui_Chip(x + w, y, and_ + 1, scale, lit, pad, roles >> 2 & 3);
    }
    S32 w = Ui_ChipWidth(key, scale, pad), h = 8 * scale + 4 * scale;
    S32 x1 = x + w - 1, y1 = y + h - 1;
    ChipBody(x, y, x1, y1, scale > 1, lit);
    // The letters' ink in the middle, not their cells (EPmager, 2026-11-12).
    S32 tx, ty;
    CentreInk(x, y, w, h, key, scale, pad, &tx, &ty);
    PadIcons_Text(tx, ty, key, ChipInk(lit, roles), scale, !lit, pad);
    NoteChip(x, y, x1, y1, key, scale, !lit, true, pad);
    return w;
}

// The fitted legend's chip (switch legendfit): laid out at f times the 1x chip, its box on
// the canvas at that size and its letters drawn at 1x and painted at f by the text layer.
void Ui_ChipFit(float x, float y, const char *key, float f, bool lit, int pad, int roles) {
    if (const char *and_ = strchr(key, CHIP_AND[0])) {
        std::string first(key, and_ - key);
        Ui_ChipFit(x, y, first.c_str(), f, lit, pad, roles & 3);
        Ui_ChipFit(x + (float)(Ui_ChipWidth(first.c_str(), 1, pad) + CHIP_AND_GAP) * f, y, and_ + 1, f, lit, pad,
                   roles >> 2 & 3);
        return;
    }
    const S32 w = Ui_ChipWidth(key, 1, pad), h = Ui_KeyChipHeight(1);
    const S32 x0 = (S32)lrintf(x), y0 = (S32)lrintf(y);
    const S32 x1 = (S32)lrintf(x + (float)w * f) - 1, y1 = (S32)lrintf(y + (float)h * f) - 1;
    ChipBody(x0, y0, x1, y1, f >= 1.5f, lit);
    S32 tx, ty;
    CentreInk(0, 0, w, h, key, 1, pad, &tx, &ty);
    const S32 ax = (S32)lrintf(x + (float)tx * f), ay = (S32)lrintf(y + (float)ty * f);
    const U8 ink = ChipInk(lit, roles);
    PropScale_TextAt(ax, ay, ax + PadIcons_Width(key, 1, pad) - 1, ay + 7, f,
                     [&] { PadIcons_Text(ax, ay, key, ink, 1, !lit, pad); });
    NoteChip(x0, y0, x1, y1, key, f >= 1.5f ? 2 : 1, !lit, true, pad);
}

// A word at f times the 1x size (switch legendfit), as Ui_Word draws it at a whole step.
void Ui_WordFit(S32 x, S32 y, const char *s, U8 colour, float f) {
    if (ScreenFont_On()) {
        ScreenFont_SmallText(x, y, s, colour, (S32)lrintf(7.0f * f));
        return;
    }
    const S32 n = (S32)strlen(s);
    if (n)
        PropScale_TextAt(x, y, x + n * 8 - 1, y + 7, f, [&] { SmallInLog(x, y, s, colour, 1); });
}

static void ChipBody(S32 x, S32 y, S32 x1, S32 y1, bool cadre, bool lit) {
    // Rounded as the rows are (EPmager, 2026-11-12): at 2x the rows' frame, INVENT.CPP
    // DrawCadre with its 5-pixel corners. A 1x chip is 12 pixels tall, and those corners
    // close round its letters like brackets, so it cuts its corners by 2 pixels.
    if (cadre)
        GamePieces_BackupCorners(x, y, x1, y1);
    if (lit)
        GamePieces_FireBar(x + 1, y + 1, x1, y1 - 1, PLASMA_CURRENT);
    else
        GamePieces_Shade(x + 1, y + 1, x1 - 1, y1 - 1, MENU_SHADE_LVL);
    if (cadre) {
        GamePieces_Frame(x, y, x1, y1);
    } else {
        Line(x + 2, y, x1 - 2, y, COUL_UP_BLUE);
        Line(x, y + 2, x, y1 - 2, COUL_UP_BLUE);
        Line(x1, y + 2, x1, y1 - 2, COUL_DOWN_BLUE);
        Line(x + 2, y1, x1 - 2, y1, COUL_DOWN_BLUE);
        Plot(x + 1, y + 1, COUL_UP_BLUE);
        Plot(x + 1, y1 - 1, COUL_UP_BLUE);
        Plot(x1 - 1, y + 1, COUL_DOWN_BLUE);
        Plot(x1 - 1, y1 - 1, COUL_DOWN_BLUE);
    }
}

static U8 ChipInk(bool lit, int roles) {
    if (!lit && g_menuRoleInk && roles == CHIP_ROLE_CONFIRM)
        return INK_ROLE_CONFIRM;
    if (!lit && g_menuRoleInk && roles == CHIP_ROLE_BACK)
        return INK_ROLE_BACK;
    return lit ? INK_WHITE : INK_CONFIG_MENU;
}

S32 Ui_KeyChipHeight(S32 scale) {
    return 8 * scale + 4 * scale;
}

bool Ui_KeyChip(S32 x, S32 y, S32 w, const char *name, S32 scale, ChipFill fill, bool red, int pad) {
    S32 h = Ui_KeyChipHeight(scale);
    S32 x1 = x + w - 1, y1 = y + h - 1;
    if (fill == CHIP_CURSOR)
        GamePieces_FireBar(x + 1, y + 1, x1, y1 - 1, PLASMA_CURSOR);
    else if (fill == CHIP_WAITING)
        GamePieces_FireBar(x + 1, y + 1, x1, y1 - 1, PLASMA_CURRENT);
    else
        GamePieces_Shade(x + 1, y + 1, x1 - 1, y1 - 1, MENU_SHADE_LVL);
    U8 up = red ? COUL_UP_RED : COUL_UP_BLUE, down = red ? COUL_DOWN_RED : COUL_DOWN_BLUE;
    Line(x, y, x1, y, up);
    Line(x, y, x, y1, up);
    Line(x1, y + 1, x1, y1, down);
    Line(x + 1, y1, x1, y1, down);

    bool empty = !name || !name[0];
    const char *text = empty ? "......" : name;
    S32 inner = w - 8 * scale;
    S32 tw = PadIcons_Width(text, scale, empty ? 0 : pad);
    S32 tx, ty;
    CentreInk(x, y, w, h, text, scale, empty ? 0 : pad, &tx, &ty);
    if (tw > inner)  // too long: from the left, clipped
        tx = x + 4 * scale;
    U8 ink = fill != CHIP_SHADE ? INK_WHITE : empty ? INK_DISABLED : INK_CONFIG_MENU;
    const ClipSave clip;
    SetClip(x + 2, y + 1, x1 - 2, y1 - 1);
    PadIcons_Text(tx, ty, text, ink, scale, fill == CHIP_SHADE, empty ? 0 : pad);
    clip.Restore();
    if (tw <= inner && !empty)
        NoteChip(x, y, x1, y1, text, scale, fill == CHIP_SHADE, false, pad);
    return tw <= inner;
}

void MenuVoice_Say(MenuVoice &v, const char *text, bool typed) {
    if (strcmp(v.text, text) == 0 && v.typed == typed)
        return;
    strncpy(v.text, text, sizeof v.text - 1);
    v.text[sizeof v.text - 1] = 0;
    v.start = Host_TimeMs();
    v.typed = typed;
    v.page = 0;
}

// Word wrap into lines of the game font, as the dialogue does. "@P" (a word of its own, as
// in TEXT.HQR) ends the line and starts a new window: newPage[l] is set on the line after it.
static bool PageBreakAt(const char *p, const char *text) {
    return p[0] == '@' && p[1] == 'P' && (p[2] == ' ' || p[2] == 0) && (p == text || p[-1] == ' ');
}

static S32 Wrap(const char *text, S32 width, const char **starts, S32 *lens, S32 maxLines, bool *newPage = NULL) {
    S32 lines = 0;
    const char *p = text;
    bool pending = false;
    while (*p && lines < maxLines) {
        for (;;) {
            if (*p == ' ') {
                p++;
            } else if (PageBreakAt(p, text)) {
                pending = true;
                p += 2;
            } else {
                break;
            }
        }
        if (!*p)
            break;
        const char *lineStart = p, *lastBreak = NULL;
        char buf[512];
        S32 n = 0;
        bool over = false;
        while (p[n] && !PageBreakAt(p + n, text)) {
            memcpy(buf, lineStart, n + 1);
            buf[n + 1] = 0;
            if (Ui_TextWidthAsIs(buf) > width) {  // the voice: already in the Text language
                over = true;
                break;
            }
            if (p[n] == ' ')
                lastBreak = p + n;
            n++;
        }
        S32 len = n;
        if (over && lastBreak)
            len = (S32)(lastBreak - lineStart);
        while (len > 0 && lineStart[len - 1] == ' ')
            len--;
        starts[lines] = lineStart;
        lens[lines] = len;
        if (newPage)
            newPage[lines] = lines > 0 && pending;
        pending = false;
        lines++;
        p = lineStart + (len > 0 ? len : n > 0 ? n : 1);
    }
    return lines;
}

S32 MenuVoice_Lines(const char *text, S32 width) {
    const char *starts[VOICE_MAX_LINES];
    S32 lens[VOICE_MAX_LINES];
    return Wrap(text, width, starts, lens, VOICE_MAX_LINES);
}

// Each window's first line: a new one after maxLines lines, or where the text breaks.
static S32 Windows(const bool *newPage, S32 all, S32 maxLines, S32 *first) {
    S32 pages = 0;
    for (S32 l = 0; l < all; l++)
        if (l == 0 || newPage[l] || l - first[pages - 1] >= maxLines)
            first[pages++] = l;
    first[pages] = all;
    return pages > 0 ? pages : 1;
}

static const char kEllipsis[] = "...";

// Lines and windows as the voice shows them: a paged text wraps again short of the
// width by the ellipsis it will carry.
static S32 Layout(const char *text, S32 width, S32 maxLines, const char **starts, S32 *lens, bool *newPage,
                  S32 *first, S32 *all) {
    *all = Wrap(text, width, starts, lens, VOICE_MAX_LINES, newPage);
    S32 pages = Windows(newPage, *all, maxLines, first);
    if (pages > 1) {
        *all = Wrap(text, width - Ui_TextWidthAsIs(kEllipsis), starts, lens, VOICE_MAX_LINES, newPage);
        pages = Windows(newPage, *all, maxLines, first);
    }
    return pages;
}

S32 MenuVoice_Pages(const char *text, S32 width, S32 maxLines) {
    const char *starts[VOICE_MAX_LINES];
    S32 lens[VOICE_MAX_LINES], first[VOICE_MAX_LINES + 1], all;
    bool newPage[VOICE_MAX_LINES];
    return Layout(text, width, maxLines < 1 ? 1 : maxLines, starts, lens, newPage, first, &all);
}

static S32 s_lastPage, s_lastPages;

void MenuVoice_LastPage(S32 *page, S32 *pages) {
    *page = s_lastPage;
    *pages = s_lastPages;
}

// Letters are typed one per 20 ms; a letter takes 13 steps of the colour ramp to settle.
enum { MS_PER_LETTER = 20, RAMP_STEPS = 13 };

bool MenuVoice_Turn(MenuVoice &v) {
    if (s_lastPages < 2)
        return false;
    v.page = (s_lastPage + 1) % s_lastPages;
    v.start = Host_TimeMs();
    return true;
}

S32 MenuVoice_Draw(const MenuVoice &v, S32 x0, S32 y0, S32 width, S32 maxLines, S32 *needed) {
    const char *starts[VOICE_MAX_LINES];
    S32 lens[VOICE_MAX_LINES], firsts[VOICE_MAX_LINES + 1];
    bool newPage[VOICE_MAX_LINES];
    if (maxLines > VOICE_MAX_LINES)
        maxLines = VOICE_MAX_LINES;
    if (maxLines < 1)
        maxLines = 1;
    S32 all;
    S32 pages = Layout(v.text, width, maxLines, starts, lens, newPage, firsts, &all);
    if (needed)
        *needed = all;
    if (all == 0)
        firsts[1] = 0;

    // The window the player turned to; typing starts again on each.
    S32 elapsed = (S32)(Host_TimeMs() - v.start);
    S32 page = v.page < pages ? v.page : pages - 1;
    s_lastPage = page;
    s_lastPages = pages;

    S32 first = firsts[page];
    S32 lines = firsts[page + 1] - first;
    if (lines < 0)
        lines = 0;

    // The ellipses: "..." before a window after the first, and after one with more to come
    // (its own full stop dropped: "Everything at once...").
    static char marked[VOICE_MAX_LINES][300];
    if (pages > 1 && lines > 0) {
        for (S32 l = 0; l < lines; l++) {
            const char *src = starts[first + l];
            S32 n = lens[first + l] < 280 ? lens[first + l] : 280;
            char *out = marked[l];
            S32 o = 0;
            if (l == 0 && page > 0) {
                memcpy(out, kEllipsis, 3);
                o = 3;
            }
            if (l == lines - 1 && page + 1 < pages && n > 0 && src[n - 1] == '.')
                n--;
            memcpy(out + o, src, n);
            o += n;
            if (l == lines - 1 && page + 1 < pages) {
                memcpy(out + o, kEllipsis, 3);
                o += 3;
            }
            out[o] = 0;
            starts[first + l] = out;
            lens[first + l] = o;
        }
    }

    // Letters shown so far in this window: one per 20 ms. Spaces count, as in the dialogue.
    S32 total = 0;
    for (S32 i = first; i < first + lines; i++)
        total += lens[i];
    S32 shown = v.typed ? elapsed / MS_PER_LETTER : total + RAMP_STEPS;

    S32 index = 0;
    for (S32 l = 0; l < lines; l++) {
        S32 x = x0, y = y0 + l * 38;
        const char *line = starts[first + l];
        for (S32 i = 0; i < lens[first + l]; i++, index++) {
            if (index >= shown)
                return lines;
            char c = line[i];
            S32 age = shown - 1 - index;
            if (age > RAMP_STEPS - 1)
                age = RAMP_STEPS - 1;
            if (ScreenFont_On()) {
                if (c != ' ')
                    ScreenFont_Char(x + 2, y + 4, (U8)c, INK_BLACK);
                x += ScreenFont_Char(x, y, (U8)c, (U8)(DIALOGUE_HERO * 16 + age));
                continue;
            }
            if (PropScale_TextOnTop()) {
                S32 adv = 0;
                char one[2] = {c, 0};
                PropScale_Text(x, y, x, y, x + 2 + SizeFont(one), y + 4 + TEXT_LINE_H, [&] {
                    if (c != ' ') {
                        ColorFont(INK_BLACK);
                        CarFont(x + 2, y + 4, (U8)c);
                        ColorFont(DIALOGUE_HERO * 16 + age);
                    }
                    adv = CarFont(x, y, (U8)c);
                });
                x += c == ' ' ? InterSpace : adv;
                continue;
            }
            if (c != ' ') {
                ColorFont(INK_BLACK);
                CarFont(x + 2, y + 4, (U8)c);
                ColorFont(DIALOGUE_HERO * 16 + age);
            }
            x += CarFont(x, y, (U8)c);
        }
    }
    return lines;
}
