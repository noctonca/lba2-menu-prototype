// The bench's answer to the text door (OPTIONS_TEXT.H): the generated tables, in CP850 (lang.cpp),
// and the game's own TEXT.HQR for the 1997 rows (host.cpp). In lba2cc the same call is
// answered by its MENU_LABELS and MENU_HELP tables and GetMultiText.
#include "OPTIONS_TEXT.H"

#include "OPTIONS_HOST.H"
#include "OPTIONS_LANG.H"
#include "OPTIONS_UI.H"

#include <assert.h>

// ui.cpp: a text named by its English, in the language asked for. Kept out of OPTIONS_UI.H,
// which is lba2cc's as it is (there the same lookup is OPTIONS_UI.CPP's own).
const char *Ui_TrIn(const char *s, int lang);

const char *MenuText_In(MenuText t, int lang) {
    assert(lang >= 0 && lang < LANG_COUNT && "a Text language");
    switch (t.from) {
    case TEXT_LABEL:
        assert(t.id < MENU_LABEL_COUNT && "a MENU_LABEL_* id");
        return Lang_LabelText(t.id, lang);
    case TEXT_HELP:
        assert(t.id < MENU_HELP_COUNT && "a MENU_HELP_* id");
        return Lang_Text(t.id, lang);
    case TEXT_HQR:
        return Host_SysText(t.id, lang);
    case TEXT_RAW:
        return t.s ? t.s : "";
    case TEXT_EN_LABEL:
        return t.s ? Ui_TrIn(t.s, lang) : "";
    case TEXT_EN_HELP:
        return t.s ? Lang_Tr(t.s, lang) : "";
    default:
        return "";
    }
}
