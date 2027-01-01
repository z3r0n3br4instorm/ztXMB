#include "app.h"
#include "audio.h"
#include "boot.h"
#include "offscreen.h"
#include "util.h"
#ifdef __APPLE__
#include "sdl.h"
#else
#include "wl.h"
#endif
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    puts("usage: zrn-xmb-shell [options]\n"
         "  --assets DIR         use only this asset directory (\"none\": no assets)\n"
         "  --no-boot            skip the start-up sequence\n"
         "  --boot               play it even if it was played in this session\n"
#ifdef __APPLE__
         "  --windowed           a window instead of the full screen (Cmd+F switches)\n"
#endif
         "  --dry-run            print commands that change something, do not run them\n"
         "  --time \"YYYY-MM-DD HH:MM\"  pretend the clock says this\n"
         "tests, without a compositor (implies --dry-run):\n"
         "  --render-frames N --out DIR [--size WxH] [--script \"right,down,wait500,enter\"]\n"
         "  --run-tools          run zrn-drives, zrn-games and zrn-files all the same: put stand-ins in PATH\n"
         "  --version");
}

static int64_t parse_time(const char *s)
{
    struct tm tm = {.tm_isdst = -1};
    if (sscanf(s, "%d-%d-%d %d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min) != 5)
        return 0;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    return (int64_t)mktime(&tm) - (int64_t)time(NULL);
}

int main(int argc, char **argv)
{
#ifdef __APPLE__
    mac_environment();
#endif
    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");
    signal(SIGPIPE, SIG_IGN);
    OffscreenOptions o = {.frames = -1, .w = 1920, .h = 1080, .out = "."};
    int boot = -1;
#ifdef __APPLE__
    bool windowed = false;
#endif
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(a, "--no-boot")) {
            boot = 0;
        } else if (!strcmp(a, "--boot")) {
            boot = 1;
#ifdef __APPLE__
        } else if (!strcmp(a, "--windowed")) {
            windowed = true;
#endif
        } else if (!strcmp(a, "--dry-run")) {
            app.dry_run = true;
        } else if (!strcmp(a, "--run-tools")) {
            app.run_tools = true;
        } else if (!strcmp(a, "--version")) {
            puts("zrn-xmb-shell " XMB_VERSION);
            return 0;
        } else if (!strcmp(a, "--help") || !v) {
            usage();
            return strcmp(a, "--help") != 0;
        } else {
            i++;
            if (!strcmp(a, "--assets"))
                asset_set_dir(strcmp(v, "none") ? v : "");
            else if (!strcmp(a, "--time")) {
                app.time_offset = parse_time(v);
                app.has_time_override = true;
            }
            else if (!strcmp(a, "--render-frames"))
                o.frames = atoi(v);
            else if (!strcmp(a, "--out"))
                o.out = v;
            else if (!strcmp(a, "--script"))
                o.script = v;
            else if (!strcmp(a, "--size") && sscanf(v, "%dx%d", &o.w, &o.h) == 2 && o.w >= 320 &&
                     o.h >= 200 && o.w <= 8192 && o.h <= 8192)
                ;
            else {
                usage();
                return 1;
            }
        }
    }
    config_load();
    if (o.frames >= 0) {
        app.offscreen = app.dry_run = true;
        o.boot = boot == 1;
        audio_init(false);
        return offscreen_run(&o);
    }
    audio_init(true);
    bool play = boot >= 0 ? boot == 1 : boot_first_time();
#ifdef __APPLE__
    int rc = sdl_run(play, windowed);
#else
    int rc = wl_run(play);
#endif
    audio_shutdown();
    return rc;
}
