#include "OPTIONS_LANG.H"

#include "MENU_HELP.H"
#include "MENU_LABELS.H"

#include <SYSTEM/STRING.H>

#include <string>

static_assert(MENU_LANGUAGE_COUNT == LANG_COUNT, "the tables' languages are the Text row's");

// The generated tables are UTF-8, as lba2cc keeps its labels; the game font draws CP850. Each
// table is converted once, the first time it is read, with lba2cc's own converter.
static std::string ToCp850(const char *utf8) {
    char buf[512];
    CopyUtf8ToCp850(buf, sizeof buf, utf8);
    return buf;
}

static const std::string (&Help())[MENU_HELP_COUNT][LANG_COUNT] {
    static std::string t[MENU_HELP_COUNT][LANG_COUNT];
    static bool made;
    if (!made) {
        for (int i = 0; i < MENU_HELP_COUNT; i++)
            for (int l = 0; l < LANG_COUNT; l++)
                t[i][l] = ToCp850(LocalizedMenuHelp[i].lang[l]);
        made = true;
    }
    return t;
}

static const std::string (&Labels())[MENU_LABEL_COUNT][LANG_COUNT] {
    static std::string t[MENU_LABEL_COUNT][LANG_COUNT];
    static bool made;
    if (!made) {
        for (int i = 0; i < MENU_LABEL_COUNT; i++)
            for (int l = 0; l < LANG_COUNT; l++)
                t[i][l] = ToCp850(LocalizedMenuLabels[i].lang[l]);
        made = true;
    }
    return t;
}

const char *Lang_Find(const char *english, int lang) {
    if (lang < 0 || lang >= LANG_COUNT || !english)
        return nullptr;
    for (int i = 0; i < MENU_HELP_COUNT; i++)
        if (Help()[i][0] == english)
            return Help()[i][lang].c_str();
    return nullptr;
}

const char *Lang_Tr(const char *english, int lang) {
    if (lang <= 0)
        return english;
    const char *t = Lang_Find(english, lang);
    return t ? t : english;
}

const char *Lang_Label(const char *english, int lang) {
    if (lang < 0 || lang >= LANG_COUNT || !english)
        return nullptr;
    for (int i = 0; i < MENU_LABEL_COUNT; i++)
        if (Labels()[i][0] == english)
            return Labels()[i][lang].c_str();
    return nullptr;
}

int Lang_Count() { return MENU_HELP_COUNT; }

const char *Lang_Text(int i, int lang) { return Help()[i][lang].c_str(); }

int Lang_LabelCount() { return MENU_LABEL_COUNT; }

const char *Lang_LabelText(int i, int lang) { return Labels()[i][lang].c_str(); }
