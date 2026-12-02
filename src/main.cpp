// LBA2 Options menu prototype on lba2cc's LIB386.
//
//   lba2menu [--data DIR] [--size WxH] [--first | --options] [--saves N] [--headless] [--fixed-dt MS]
//            [--script FILE] [--do "cmd; cmd"] [--stdin] [--control FILE] [--trace FILE]
//            [--switch name=v ...]
//   lba2menu --selftest [--size WxH] [--combo name=v,name=v ...] [--only PAGE] [--no-again] [--layout-only]
//
// It starts on the game menu before a game, as a fresh install, or with N fake saves (--saves 20:
// a returning player). --first is a fresh install, as the start is (a fresh install asks nothing
// and opens on the game menu, decided 2026-11-16); --options in a game, with Options
// open as the Options key opens them in play (Esc goes back to the game), as the prototype
// started before it had the game menu.
//
// --do: commands as a script would hold them, separated by ';', run after --script.
// Without --headless the window stays up afterwards, on the screen they lead to.
//
// --selftest: walk every chip of the Controls page and every row of every page at
// this size, for each switch combination (tools/sweep.py's, or the --combo
// ones), check that everything fits, then walk the menu by its keys and check
// what they do (Esc goes back, values come back, presets, binding a key). Print
// each problem with the command line that shows it, and exit 1 if there were any.
// --only keeps one page; --layout-only skips the walks by keys.
//
// --control FILE: lines appended to FILE run as commands while the window is up,
// so a driver can steer a session someone is watching. Replies go to stdout.
//
// Commands (from --script, and from stdin with --stdin), one per line:
//   key <name> [count]   press a key: up down left right enter esc tab del f1..f12
//   press <name>         a raw key for rebinding: an SDL key name ("J", "Left Alt",
//                        "Keypad 5") or pad:<a|b|x|y|lb|rb|lt|rt|start|back|ls|rs|dpad-up|lstick-left...>
//   wait <frames>        let frames pass
//   mouse <x> <y>        move the pointer there, in the canvas's logical pixels
//   click [right]        press the left (or right) button and let go a frame later
//   tap <x> <y>          a finger there: pressed and let go a frame later, as touch
//   wheel <notches>      turn the wheel, up positive
//   mousedown, mouseup   hold the left button, let it go (a drag: mousedown, mouse X Y, mouseup)
//   state                print the state as one JSON line: "state {...}"
//   shot <path> [scale]  write the screen as a PNG (logical size x scale)
//   switch <name> <v>    overlay padnames keyboard whole
//   set <setting> <v>    a fake setting by id (see `state`)
//   open <page name>     jump to a page ("Display and graphics", "Keys and buttons", "original", ...)
//   size <WxH>           another screen size, in place: the page, cursor and values stay
//   quit
#include "OPTIONS_HOST.H"
#include "OPTIONS.H"
#include "selftest.h"
#include "shot.h"
#include "OPTIONS_TRACE.H"
#include "video_logo.h"
#include "OPTIONS_UI.H"

#include <PLATFORM/PLATFORM.H>
#include <SYSTEM/WINDOW.H>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <chrono>
#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// The web page puts the player's game files here before it starts us (web/shell.html).
static const char *kDefaultData = "/game";
// The loop stays as it is; each frame hands control back to the browser until it draws again.
EM_ASYNC_JS(void, WaitForBrowserFrame, (), { await new Promise(function (r) { requestAnimationFrame(function () { r(); }); }); });
#else
static const char *kDefaultData = "~/code/lba-hacking/assets/lba2-activision-us-cd";
#endif


struct Runner {
    std::vector<std::string> lines;
    size_t next;
    U32 waitFrames;
    bool quit;
};

static void SwitchScreen(U32 w, U32 h, bool sizeWindow);

static bool RunCommand(Runner &r, const char *line) {
    char cmd[32] = "", a[512] = "", b[64] = "";
    int n = sscanf(line, "%31s %511s %63s", cmd, a, b);
    if (n <= 0 || cmd[0] == '#')
        return true;
    Menu_Trace("cmd %s", line);
    if (!strcmp(cmd, "key")) {
        UiKey k;
        if (!Host_KeyByName(a, &k)) {
            printf("err unknown key %s\n", a);
            return false;
        }
        int count = n >= 3 ? atoi(b) : 1;
        // One press a frame, so each one is an edge.
        Host_Inject(k);
        for (int i = 1; i < count; i++) {
            char again[64];
            snprintf(again, sizeof again, "key %s", a);
            r.lines.insert(r.lines.begin() + (long)r.next, std::string("wait 1"));
            r.lines.insert(r.lines.begin() + (long)r.next + 1, std::string(again));
            r.next += 0;
        }
        r.waitFrames = 1;
    } else if (!strcmp(cmd, "pad")) {
        // A pad button as a pad gives it (a, b, dpad-down ...): the raw press and its menu key.
        if (!Host_InjectPad(a)) {
            printf("err unknown pad button %s\n", a);
            return false;
        }
        r.waitFrames = 1;
    } else if (!strcmp(cmd, "press")) {
        const char *name = line + 5;
        while (*name == ' ')
            name++;
        if (!Host_InjectRaw(name)) {
            printf("err unknown raw key %s\n", name);
            return false;
        }
        r.waitFrames = 1;
    } else if (!strcmp(cmd, "mouse")) {
        if (n < 3) {
            printf("err mouse needs x y\n");
            return false;
        }
        Host_InjectPointer(atoi(a), atoi(b));
        r.waitFrames = 1;
    } else if (!strcmp(cmd, "tap")) {
        if (n < 3) {
            printf("err tap needs x y\n");
            return false;
        }
        Host_InjectTap(atoi(a), atoi(b));
        r.waitFrames = 2;  // down, then up
    } else if (!strcmp(cmd, "click")) {
        Host_InjectClick(n >= 2 && !strcmp(a, "right"));
        r.waitFrames = 2;  // down, then up
    } else if (!strcmp(cmd, "mousedown") || !strcmp(cmd, "mouseup")) {
        Host_InjectButton(!strcmp(cmd, "mousedown"));
        r.waitFrames = 1;
    } else if (!strcmp(cmd, "wheel")) {
        int notches = n >= 2 ? atoi(a) : 1;
        Host_InjectWheel(notches);
        r.waitFrames = (U32)(notches < 0 ? -notches : notches);
    } else if (!strcmp(cmd, "wait")) {
        r.waitFrames = (U32)atoi(a);
    } else if (!strcmp(cmd, "measure")) {
        printf("measure ");
        Menu_WriteMeasure(stdout);
    } else if (!strcmp(cmd, "widths")) {
        // widths FILE [VOICE_W]: each line "tag<TAB>text" (CP850, as TEXT.HQR holds it);
        // prints the text's width in the game font and the voice lines it needs.
        FILE *in = fopen(a, "rb");
        if (!in) {
            printf("err cannot open %s\n", a);
            return false;
        }
        S32 voiceW = n >= 3 ? atoi(b) : 620;
        char buf[2048];
        while (fgets(buf, sizeof buf, in)) {
            buf[strcspn(buf, "\r\n")] = 0;
            char *tab = strchr(buf, '\t');
            if (!tab)
                continue;
            *tab = 0;
            printf("width %s\t%d\t%d\n", buf, (int)Ui_TextWidthAsIs(tab + 1), (int)MenuVoice_Lines(tab + 1, voiceW));
        }
        fclose(in);
    } else if (!strcmp(cmd, "state")) {
        printf("state ");
        Menu_WriteState(stdout);
    } else if (!strcmp(cmd, "shot")) {
        int scale = n >= 3 ? atoi(b) : 1;
        bool ok = Shot_Write(a, Host_Palette(), scale);
        printf("%s %s\n", ok ? "shot" : "err shot", a);
    } else if (!strcmp(cmd, "shotscreen")) {
        bool ok = Host_ShotScreen(a);
        printf("%s %s\n", ok ? "shotscreen" : "err shotscreen", a);
    } else if (!strcmp(cmd, "logoframe")) {
        // logoframe <path.png> <video frame> [scale] [ring 0|1] [background rrggbb]: the logo as the
        // intro frames it at that moment, to compare with the video's frames.
        int scale = 1, ring = 1;
        unsigned bg = 0;
        float frame = (float)atof(b);
        sscanf(line, "%*s %*s %*s %d %d %x", &scale, &ring, &bg);
        scale = scale < 1 ? 1 : scale > 16 ? 16 : scale;
        std::vector<unsigned> px((size_t)320 * scale * 200 * scale, 0xff000000u | bg);
        VideoLogo_RenderVideoFrame((U32 *)px.data(), (U32)scale, frame, ring != 0);
        bool ok = Shot_WriteArgb(a, 320 * scale, 200 * scale, px.data());
        printf("%s %s\n", ok ? "logoframe" : "err logoframe", a);
    } else if (!strcmp(cmd, "logobench")) {
        // logobench <scale> [video frame] [ring 0|1]: milliseconds to draw one whole video frame
        // at `scale`, by default the build-in's busiest moment (164: both rings over the logo).
        if (!strcmp(a, "init")) {  // logobench init: milliseconds to build the field from the SVG
            const auto i0 = std::chrono::steady_clock::now();
            VideoLogo_Init();
            printf("logobench init %.2f ms\n", std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - i0).count());
            return true;
        }
        const int scale = atoi(a) < 1 ? 1 : atoi(a) > 16 ? 16 : atoi(a);
        std::vector<unsigned> px((size_t)320 * scale * 200 * scale, 0xff000000u);
        const auto t0 = std::chrono::steady_clock::now();
        enum { RUNS = 20 };
        const float frame = n >= 3 ? (float)atof(b) : 164.0f;
        int ring = 1;
        sscanf(line, "%*s %*s %*s %d", &ring);
        for (int i = 0; i < RUNS; i++)
            VideoLogo_RenderVideoFrame((U32 *)px.data(), (U32)scale, frame, ring != 0);
        printf("logobench %dx%d %.2f ms a frame\n", 320 * scale, 200 * scale, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() / RUNS);
    } else if (!strcmp(cmd, "switch")) {
        if (!Menu_SetSwitch(a, atoi(b)))
            printf("err unknown switch %s\n", a);
    } else if (!strcmp(cmd, "set")) {
        if (!Menu_Set(a, atoi(b)))
            printf("err bad setting %s %s\n", a, b);
    } else if (!strcmp(cmd, "open")) {
        // Page names may have spaces: take the rest of the line.
        const char *name = line + 4;
        while (*name == ' ')
            name++;
        if (!Menu_Open(name))
            printf("err unknown page %s\n", name);
    } else if (!strcmp(cmd, "size")) {
        unsigned sw, sh;
        if (sscanf(a, "%ux%u", &sw, &sh) != 2) {
            printf("err size wants WxH\n");
            return false;
        }
        SwitchScreen(sw, sh, true);
    } else if (!strcmp(cmd, "quit")) {
        r.quit = true;
    } else {
        printf("err unknown command %s\n", cmd);
        return false;
    }
    fflush(stdout);
    return true;
}

static std::string ExpandHome(const char *p) {
    if (p[0] == '~') {
        const char *home = getenv("HOME");
        return std::string(home ? home : "") + (p + 1);
    }
    return p;
}

// A new screen size, in place; the toast says what it is.
static void SwitchScreen(U32 w, U32 h, bool sizeWindow) {
    if (Host_SetScreen(w, h, sizeWindow))
        Menu_NoteScreen();
}

#ifndef LBA2_PROTO_SDL
// A console has no terminal: what the prototype says goes to lba2menu.log in
// the app's LocalState, with the platform layer's own messages.
static void PlatformToStderr(void *, PlatformLogLevel, const char *message) {
    fprintf(stderr, "platform: %s\n", message);
}

static void LogToLocalState() {
    char *dir = g_platform.host.pref_path("LBA2CC", "lba2menu");
    if (!dir)
        return;
    std::string path = std::string(dir) + "lba2menu.log";
    g_platform.host.free_memory(dir);
    if (freopen(path.c_str(), "w", stderr))
        setvbuf(stderr, NULL, _IONBF, 0);
    if (freopen(path.c_str(), "a", stdout))
        setvbuf(stdout, NULL, _IONBF, 0);
    Platform_SetLogOutput(PlatformToStderr, NULL);
}
#endif

// lba2cc's platform entry calls this: SDL's main on a desktop, the app's view on the Xbox.
int Lba2Main(int argc, char *argv[]) {
#ifndef LBA2_PROTO_SDL
    LogToLocalState();
    for (int i = 0; i < argc; i++)
        fprintf(stderr, "argument %d: %s\n", i, argv[i]);
#endif
    std::string data = ExpandHome(getenv("LBA2_GAME_DIR") ? getenv("LBA2_GAME_DIR") : kDefaultData);
#if defined(__EMSCRIPTEN__)
    U32 w = 0, h = 0, fixedDt = 0;  // the page's canvas, in device pixels
#elif defined(LBA2_PROTO_SDL)
    U32 w = 640, h = 480, fixedDt = 0;
#else
    U32 w = 0, h = 0, fixedDt = 0;  // the display's size
#endif
    bool first = false, options = false, headless = false, live = false, selftest = false;
    const char *script = NULL, *trace = NULL, *control = NULL;
    std::vector<std::string> switches, inline_cmds;
    SelftestOptions test;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : "";
        // --game-dir is lba2cc's name, which the Xbox's entry passes for LocalState\Game.
        if (!strcmp(a, "--data") || !strcmp(a, "--game-dir")) {
            data = ExpandHome(v);
            i++;
        } else if (!strcmp(a, "--size")) {
            unsigned sw, sh;
            if (sscanf(v, "%ux%u", &sw, &sh) == 2) {
                w = sw;
                h = sh;
            }
            i++;
        } else if (!strcmp(a, "--first")) {
            first = true;
            Menu_SetSavesAtStart(0);
        } else if (!strcmp(a, "--options")) {
            options = true;
        } else if (!strcmp(a, "--saves")) {
            Menu_SetSavesAtStart(atoi(v));
            i++;
        } else if (!strcmp(a, "--headless")) {
            headless = true;
        } else if (!strcmp(a, "--fixed-dt")) {
            fixedDt = (U32)atoi(v);
            i++;
        } else if (!strcmp(a, "--script")) {
            script = v;
            i++;
        } else if (!strcmp(a, "--control")) {
            control = v;
            i++;
        } else if (!strcmp(a, "--stdin")) {
            live = true;
        } else if (!strcmp(a, "--trace")) {
            trace = v;
            i++;
        } else if (!strcmp(a, "--switch")) {
            switches.push_back(v);
            i++;
        } else if (!strcmp(a, "--do")) {
            // Split on ';' into script lines.
            std::string all = v;
            size_t at = 0;
            while (at <= all.size()) {
                size_t semi = all.find(';', at);
                std::string cmd = all.substr(at, semi == std::string::npos ? std::string::npos : semi - at);
                size_t b = cmd.find_first_not_of(' '), e = cmd.find_last_not_of(' ');
                if (b != std::string::npos)
                    inline_cmds.push_back(cmd.substr(b, e - b + 1));
                if (semi == std::string::npos)
                    break;
                at = semi + 1;
            }
            i++;
        } else if (!strcmp(a, "--selftest")) {
            selftest = headless = true;
        } else if (!strcmp(a, "--combo")) {
            test.combos.push_back(v);
            i++;
        } else if (!strcmp(a, "--only")) {
            test.only = v;
            i++;
        } else if (!strcmp(a, "--no-again")) {
            test.again = false;
        } else if (!strcmp(a, "--layout-only")) {
            test.layoutOnly = true;
        } else {
            fprintf(stderr, "unknown argument %s\n", a);
            return 2;
        }
    }

    if (selftest && (!switches.empty() || script || !inline_cmds.empty() || first)) {
        fprintf(stderr, "--selftest takes --combo and --only, not --switch, --script, --do or --first\n");
        return 2;
    }
    if (headless) {
#ifdef LBA2_PROTO_SDL
        setenv("SDL_VIDEO_DRIVER", "dummy", 1);
#endif
        if (!fixedDt)
            fixedDt = 16;
    }
    Menu_TraceOpen(trace);
    Menu_TraceQuiet(selftest);

    HostConfig cfg;
    cfg.dataDir = data.c_str();
    cfg.physW = w;
    cfg.physH = h;
    if (!Host_Init(cfg))
        return 1;
    // lba2cc turns vsync on with the renderer, and on the dummy driver SDL fakes it by
    // sleeping a refresh per present: 90% of a headless run. The fixed clock keeps runs
    // repeatable without it (lba2cc does the same for --exit runs, CONTROL.CPP).
    if (headless) {
        Window_SetVSync(0);
        Host_SetHeadless(true);
    }
    if (fixedDt)
        Host_SetFixedDt(fixedDt);
    Menu_Init();
    if (options && !first)
        Menu_Open("Options");
    if (selftest) {
        int result = Selftest_Run(test, argv[0]);
        Host_Shutdown();
        return result;
    }
    for (size_t i = 0; i < switches.size(); i++) {
        char name[32];
        int value;
        if (sscanf(switches[i].c_str(), "%31[^=]=%d", name, &value) == 2)
            Menu_SetSwitch(name, value);
    }

    Runner run;
    run.next = 0;
    run.waitFrames = 0;
    run.quit = false;
    if (script) {
        FILE *f = fopen(script, "r");
        if (!f) {
            fprintf(stderr, "cannot read %s\n", script);
            return 2;
        }
        char line[1024];
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            run.lines.push_back(line);
        }
        fclose(f);
    }
    run.lines.insert(run.lines.end(), inline_cmds.begin(), inline_cmds.end());
    int liveFd = -1;
    if (live) {
#ifdef _WIN32
        fprintf(stderr, "--stdin is not available here; use --control FILE\n");
        return 2;
#else
        liveFd = 0;
        fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK);
#endif
    }
    if (control) {
        // A plain file the driver appends lines to; read from where we left off.
        liveFd = open(control, O_RDONLY | O_CREAT | O_TRUNC, 0644);
        if (liveFd < 0) {
            perror(control);
            return 2;
        }
        live = true;
        Menu_Trace("control file %s", control);
    }
    std::string pending;

    while (!run.quit) {
        if (!Host_BeginFrame())
            break;
        Menu_TraceSetFrame(Host_Frame());

        // Commands: the script in order (honouring waits), then whatever arrived on stdin.
        if (run.waitFrames > 0) {
            run.waitFrames--;
        } else {
            while (run.next < run.lines.size() && run.waitFrames == 0 && !run.quit) {
                std::string line = run.lines[run.next++];
                RunCommand(run, line.c_str());
            }
        }
        if (live) {
            char buf[1024];
            ssize_t got;
            while ((got = read(liveFd, buf, sizeof buf)) > 0)
                pending.append(buf, (size_t)got);
            size_t nl;
            while ((nl = pending.find('\n')) != std::string::npos) {
                std::string line = pending.substr(0, nl);
                pending.erase(0, nl + 1);
                run.lines.push_back(line);
            }
            if (got == 0 && !control && pending.empty() && run.next >= run.lines.size() && headless)
                run.quit = true;  // stdin closed
        }

        // The prototype's own keys.
        if (Host_Pressed(KEY_F1)) {
            if (Host_ShiftHeld())  // What's new: off, after an update, a fresh install
                Menu_SetSwitch("whatsnew", (Menu_GetSwitch("whatsnew") + 1) % 4);
            else
                Menu_SetSwitch("overlay", !Menu_GetSwitch("overlay"));
        }
        if (Host_Pressed(KEY_F3))
            Menu_SetSwitch("greencurrent", !Menu_GetSwitch("greencurrent"));
        if (Host_Pressed(KEY_F4))
            Menu_SetSwitch("longhelp", !Menu_GetSwitch("longhelp"));
        if (Host_Pressed(KEY_F11))
            Menu_SetSwitch("padnames", Menu_GetSwitch("padnames") + 1);
        if (Host_Pressed(KEY_F10)) {
            if (Host_ShiftHeld())  // Resume game's opening; turned on, it plays from the build-in
                Menu_SetSwitch("opening", !Menu_GetSwitch("opening"));
            else
                Menu_SetSwitch("roleink", !Menu_GetSwitch("roleink"));
        }
        if (Host_Pressed(KEY_F5))
            Menu_SetSwitch("propscale", Menu_GetSwitch("propscale") + (Host_ShiftHeld() ? -1 : 1));
        if (Host_Pressed(KEY_F7))  // straight between the last two compared, 1 and 5
            Menu_SetSwitch("propscale", Menu_GetSwitch("propscale") == 5 ? 1 : 5);
        if (Host_Pressed(KEY_F8))
            Menu_SetSwitch("legendfit", !Menu_GetSwitch("legendfit"));
        if (Host_Pressed(KEY_F9)) {
            if (Host_ShiftHeld())  // the logo's cc, or the logo as the intro has it
                Menu_SetSwitch("logocc", !Menu_GetSwitch("logocc"));
            else  // the wordmark, then the intro's logo with each of its three idle ripples
                Menu_SetSwitch("videologo", (Menu_GetSwitch("videologo") + 1) % 4);
        }
        if (Host_Pressed(KEY_F6))
            Menu_SetSwitch("zsub", !Menu_GetSwitch("zsub"));
        if (Host_Pressed(KEY_F12))
            Menu_SetSwitch("padicons", !Menu_GetSwitch("padicons"));
        if (Host_Pressed(KEY_F2))
            if (Host_StepScreen(Host_ShiftHeld() ? -1 : 1))
                Menu_NoteScreen();
        U32 dragW, dragH;
        if (Host_WindowResized(&dragW, &dragH))
            SwitchScreen(dragW, dragH, false);

        Menu_Update();
        if (Menu_WantsQuit())
            break;
        Menu_Draw();
        Host_Present();
#ifdef __EMSCRIPTEN__
        if (!headless)
            WaitForBrowserFrame();
#endif

        // A script with no stdin ends a headless run when it runs out.
        if (headless && !live && run.next >= run.lines.size() && run.waitFrames == 0)
            break;
    }
    Menu_Trace("exit");
    Host_Shutdown();
    return 0;
}
