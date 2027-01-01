/* Display Settings: backlight, overscan, and the log on the internal panel. */
#include "boot.h"
#include "settings.h"
#include "wl.h"
#include "util.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
#include <glib-unix.h>
#ifdef __linux__
#include <sys/inotify.h>
#endif
#include <unistd.h>
#endif

static char *light;         /* name below /sys/class/backlight */
static int want = -1;
static bool sending;

static int read_int(const char *file)
{
    char *p = g_build_filename("/sys/class/backlight", light, file, NULL), *v = read_file_line(p);
    int n = v ? atoi(v) : -1;
    g_free(p);
    g_free(v);
    return n;
}

static int percent(void)
{
    static bool looked;
    if (!looked) {
        looked = true;
        GDir *d = g_dir_open("/sys/class/backlight", 0, NULL);
        light = d ? g_strdup(g_dir_read_name(d)) : NULL;
        if (d)
            g_dir_close(d);
    }
    if (!light || !have_program("brightnessctl"))
        return -1;
    int max = read_int("max_brightness"), cur = read_int("brightness");
    return max > 0 && cur >= 0 ? (int)lround(cur * 100.0 / max) : -1;
}

static void send(void);

static void sent(bool ok, const char *out, void *u)
{
    (void)ok, (void)out, (void)u;
    sending = false;
    if (want >= 0)
        send();
    else
        ui_rebuild("set:display");
}

static void send(void)
{
    char v[16];
    g_snprintf(v, sizeof v, "%d%%", want);
    want = -1;
    sending = true;
    proc_change(ARGV("brightnessctl", "-q", "-c", "backlight", "-d", light, "set", v), 4000, sent, NULL);
}

static void set_light(const char *arg, int v)
{
    (void)arg;
    want = v;
    if (!sending)
        send();
}

/* Never below 5 %: a black panel could not be put right again. */
static void act_light(Item *it) { panel_slider(it->title, "display", MAX(5, percent()), 5, 5, set_light); }

static void set_overscan(const char *arg, int v)
{
    (void)arg;
    config_set_int("overscan", v);
    ui_rebuild("set:display");
}

static void act_overscan(Item *it)
{
    int cur = config_int("overscan", 0);
    panel_begin(it->title);
    for (int i = 0; i <= 5; i++) {
        char t[16];
        g_snprintf(t, sizeof t, "%d%%", i);
        panel_add(i ? t : SYS("msg_off", "Off"), i == cur, set_overscan, NULL, i);
    }
    panel_show();
}

static const char *seconds(int n)
{
    static char t[24];
    g_snprintf(t, sizeof t, n == 1 ? "%d second" : "%d seconds", n);
    return n ? t : SYS("msg_off", "Off");
}

static void set_delay(const char *arg, int v)
{
    (void)arg;
    config_set_int("boot_delay", v);
    ui_rebuild("set:display");
}

static void act_delay(Item *it)
{
    int cur = boot_delay();
    panel_begin(it->title);
    for (int i = 0; i <= 10; i++)
        panel_add(seconds(i), i == cur, set_delay, NULL, i);
    panel_show();
}

static const char *const GAMEBOOT_LABELS[3] = {"Standard (4.92)", "0.90 OG", "0.90 Normal"};

static void set_gameboot_style(const char *arg, int v)
{
    (void)arg;
    config_set_int("gameboot_style", CLAMP(v, 0, 2));
    ui_rebuild("set:display");
}

static void act_gameboot_style(Item *it)
{
    int cur = CLAMP(config_int("gameboot_style", 1), 0, 2);
    panel_begin(it->title);
    for (int i = 0; i < 3; i++)
        panel_add(GAMEBOOT_LABELS[i], i == cur, set_gameboot_style, NULL, i);
    panel_show();
}

/* ---- log screen (docs/CONTRACT.md) ------------------------------------ */

#define LOG_STATE "zrn-xmb-log.state" /* there while the log is on the panel */

static struct { bool on, detailed; int light; } lg;

static char *log_conf(void) { return g_build_filename(g_get_user_config_dir(), "zrn-xmb", "logscreen.conf", NULL); }

static void log_load(void)
{
    char *path = log_conf(), *text = NULL;
    lg.on = true, lg.detailed = false, lg.light = 30;
    g_file_get_contents(path, &text, NULL, NULL);
    char **lines = g_strsplit(text ? text : "", "\n", -1);
    for (char **i = lines; *i; i++) {
        char *eq = strchr(*i, '=');
        if (!eq)
            continue;
        *eq = 0;
        const char *key = g_strstrip(*i), *val = g_strstrip(eq + 1);
        if (!strcmp(key, "enabled"))
            lg.on = strcmp(val, "false") != 0;
        else if (!strcmp(key, "brightness"))
            lg.light = CLAMP(atoi(val), 1, 100);
        else if (!strcmp(key, "detail"))
            lg.detailed = !strcmp(val, "detailed");
    }
    g_strfreev(lines);
    g_free(text);
    g_free(path);
}

static void log_save(void)
{
    char *path = log_conf(), *dir = g_path_get_dirname(path);
    char *text = g_strdup_printf("enabled = %s\nbrightness = %d\ndetail = %s\n", lg.on ? "true" : "false",
                                 lg.light, lg.detailed ? "detailed" : "normal");
    GError *err = NULL;
    g_mkdir_with_parents(dir, 0700);
    if (!g_file_set_contents(path, text, -1, &err)) { /* a new file, renamed over the old one */
        dialog_message(NULL, err->message);
        g_error_free(err);
    }
    g_free(text);
    g_free(dir);
    g_free(path);
    ui_rebuild("set:display");
}

static void set_log(const char *arg, int v)
{
    log_load(); /* somebody may have edited the file */
    if (!strcmp(arg, "on"))
        lg.on = v;
    else if (!strcmp(arg, "light"))
        lg.light = v;
    else
        lg.detailed = v;
    log_save();
}

static void set_log_light(const char *arg, int v)
{
    (void)arg;
    set_log("light", v);
}

static void act_log(Item *it)
{
    panel_begin(it->title);
    panel_add(SYS("msg_on", "On"), lg.on, set_log, "on", 1);
    panel_add(SYS("msg_off", "Off"), !lg.on, set_log, "on", 0);
    panel_show();
}

static void act_log_light(Item *it)
{
    panel_slider(it->title, "display", MAX(5, (lg.light + 2) / 5 * 5), 5, 5, set_log_light);
}

static void act_log_detail(Item *it)
{
    panel_begin(it->title);
    panel_add("Normal", !lg.detailed, set_log, "detail", 0);
    panel_add("Detailed", lg.detailed, set_log, "detail", 1);
    panel_show();
}

#ifdef __linux__
static gboolean runtime_dir_changed(int fd, GIOCondition c, void *unused)
{
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    bool hit = false;
    ssize_t n;
    (void)c, (void)unused;
    while ((n = read(fd, buf, sizeof buf)) > 0)
        for (char *p = buf; p < buf + n;) {
            const struct inotify_event *e = (const void *)p;
            hit |= (e->len && !strcmp(e->name, LOG_STATE)) || (e->mask & IN_Q_OVERFLOW);
            p += sizeof *e + e->len;
        }
    if (hit)
        ui_rebuild("set:display");
    return G_SOURCE_CONTINUE;
}
#endif

/* Also has the rows follow the file from the first look on. */
static bool log_in_use(void)
{
    const char *dir = g_getenv("XDG_RUNTIME_DIR");
    if (!dir || !*dir)
        return false;
#ifdef __linux__
    static int fd = -1;
    if (fd < 0 && (fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC)) >= 0) {
        inotify_add_watch(fd, dir, IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
        g_unix_fd_add(fd, G_IO_IN, runtime_dir_changed, NULL);
    }
#endif
    char *path = g_build_filename(dir, LOG_STATE, NULL);
    bool there = g_file_test(path, G_FILE_TEST_EXISTS);
    g_free(path);
    return there;
}

static void log_rows(Level *l)
{
    char v[16];
    log_load();
    g_snprintf(v, sizeof v, "%d%%", lg.light);
    set_row(l, "log", "Log Screen", "Shows messages of the system and of running programs on the internal screen.",
            lg.on ? SYS("msg_on", "On") : SYS("msg_off", "Off"), act_log);
    set_row(l, "log-light", "Log Screen Brightness", "Adjusts the brightness of the internal screen.", v,
            act_log_light);
    set_row(l, "log-detail", "Log Detail", "Sets how much is logged. Detailed logs can slow down games.",
            lg.detailed ? "Detailed" : "Normal", act_log_detail);
}


/* ---- Displays: resolution, refresh rate, rotation, primary --------------
 *
 * Talks to the compositor over zrn-xmb-v1. The compositor stores the
 * choices in ~/.config/zrn-xmb/display.conf only -- no other desktop
 * environment is touched -- and re-lights the display, moving the apps
 * to the primary one. "Auto" inherits what the compositor already did:
 * an outputs.conf rule, else the EDID-preferred mode at its highest rate.
 * With no compositor behind the menu (another Wayland server) this
 * submenu is empty rather than pretending.
 * ------------------------------------------------------------------------ */

static GPtrArray *disp_cache; /* DisplayInfo*; NULL = not loaded yet */

void displays_changed(void)
{
    /* The compositor applied a change: drop the cache and rebuild. */
    if (disp_cache) {
        g_ptr_array_free(disp_cache, TRUE);
        disp_cache = NULL;
    }
    ui_rebuild("set:displays");
    ui_rebuild("set:display-out");
}

static void displays_done(GPtrArray *infos, void *unused)
{
    (void)unused;
    disp_cache = infos;
    ui_rebuild("set:displays");
}

static DisplayInfo *disp_find(const char *name)
{
    if (!disp_cache) return NULL;
    for (unsigned i = 0; i < disp_cache->len; i++) {
        DisplayInfo *i2 = disp_cache->pdata[i];
        if (g_strcmp0(i2->name, name) == 0) return i2;
    }
    return NULL;
}

static char *fmt_mode(int w, int h, int refresh)
{
    char v[32];
    g_snprintf(v, sizeof v, "%d x %d @ %d Hz", w, h, refresh / 1000);
    return g_strdup(v);
}

static void output_populate(Level *l);
static void act_reset(Item *it);

static void act_display(Item *it) { ui_push("set:display-out", it->title, output_populate, it->arg); }

void displays_populate(Level *l)
{
    if (!display_available()) {
        ui_note(l, "Display settings need the zrn-xmb compositor.");
        return;
    }
    if (!disp_cache) {
        ui_note(l, "Loading displays...");
        display_query(displays_done, NULL);
        return;
    }
    if (!disp_cache->len) {
        ui_note(l, "No displays.");
        return;
    }
    for (unsigned i = 0; i < disp_cache->len; i++) {
        DisplayInfo *d = disp_cache->pdata[i];
        char *v = fmt_mode(d->w, d->h, d->refresh);
        if (d->primary) {
            char *p = g_strdup_printf("%s - Primary", v);
            g_free(v); v = p;
        }
        char *info = g_strdup_printf("%s %s", d->make ? d->make : "", d->model ? d->model : "");
        g_strstrip(info);
        Item *it = set_row(l, d->name, d->name, *info ? info : "Display", v, act_display);
        it->submenu = true;
        it->arg = g_strdup(d->name);
        g_free(v); g_free(info);
    }
    set_row(l, "reset", "Reset All Displays", "Forget every choice here and go back to automatic.", NULL, act_reset);
}

static void act_reset(Item *it)
{
    (void)it;
    if (disp_cache) {
        for (unsigned i = 0; i < disp_cache->len; i++) {
            DisplayInfo *d = disp_cache->pdata[i];
            display_set(d->name, "auto", 0, i == 0 ? 2 : 0);
        }
    }
    config_set_str("output", "");
}

/* One display's modes, parsed from the wire list: "WxH@REFRESH[*],...". */
typedef struct { int w, h, refresh; bool preferred; } DispMode;

static void mode_free(DispMode *m) { g_free(m); }

static GPtrArray *parse_modes(const char *text)
{
    GPtrArray *out = g_ptr_array_new_with_free_func((GDestroyNotify)mode_free);
    if (!text) return out;
    char *copy = g_strdup(text);
    for (char *tok = strtok(copy, ","); tok; tok = strtok(NULL, ",")) {
        DispMode *m = g_new0(DispMode, 1);
        char *star = strchr(tok, '*');
        if (star) { m->preferred = true; *star = 0; }
        if (sscanf(tok, "%dx%d@%d", &m->w, &m->h, &m->refresh) == 3 && m->w > 0)
            g_ptr_array_add(out, m);
        else
            g_free(m);
    }
    g_free(copy);
    return out;
}

/* ---- per-display rows: resolution / refresh / rotation / primary ---- */

static void set_resolution(const char *arg, int num)
{
    DisplayInfo *d = disp_find(arg);
    if (!d) return;
    if (num == 0) { /* Auto: inherit outputs.conf rule, else EDID preferred */
        display_set(arg, "auto", -1, 0);
        return;
    }
    GPtrArray *modes = parse_modes(d->modes);
    /* num indexes the distinct sizes, in first-seen order. */
    int seen = 0;
    for (unsigned i = 0; i < modes->len; i++) {
        DispMode *m = modes->pdata[i];
        bool dup = false;
        for (unsigned j = 0; j < i && !dup; j++) {
            DispMode *o = modes->pdata[j];
            dup = o->w == m->w && o->h == m->h;
        }
        if (dup) continue;
        if (++seen == num) {
            char v[32];
            g_snprintf(v, sizeof v, "%dx%d@0", m->w, m->h); /* 0 = any rate */
            display_set(arg, v, -1, 0);
            break;
        }
    }
    g_ptr_array_free(modes, TRUE);
}

static void act_resolution(Item *it)
{
    DisplayInfo *d = disp_find(it->arg);
    if (!d) return;
    panel_begin(it->title);
    panel_add("Auto (best)", false, set_resolution, d->name, 0);
    GPtrArray *modes = parse_modes(d->modes);
    int n = 0;
    for (unsigned i = 0; i < modes->len; i++) {
        DispMode *m = modes->pdata[i];
        bool dup = false;
        for (unsigned j = 0; j < i && !dup; j++) {
            DispMode *o = modes->pdata[j];
            dup = o->w == m->w && o->h == m->h;
        }
        if (dup) continue;
        char v[32];
        g_snprintf(v, sizeof v, "%d x %d", m->w, m->h);
        panel_add(v, m->w == d->w && m->h == d->h, set_resolution, d->name, ++n);
    }
    g_ptr_array_free(modes, TRUE);
    panel_show();
}

static void set_refresh(const char *arg, int num)
{
    DisplayInfo *d = disp_find(arg);
    if (!d) return;
    char v[40];
    g_snprintf(v, sizeof v, "%dx%d@%d", d->w, d->h, num);
    display_set(arg, v, -1, 0);
}

static void act_refresh(Item *it)
{
    DisplayInfo *d = disp_find(it->arg);
    if (!d) return;
    panel_begin(it->title);
    panel_add("Auto (best for this size)", false, set_refresh, d->name, 0);
    GPtrArray *modes = parse_modes(d->modes);
    for (unsigned i = 0; i < modes->len; i++) {
        DispMode *m = modes->pdata[i];
        if (m->w != d->w || m->h != d->h) continue;
        char v[32];
        g_snprintf(v, sizeof v, "%d Hz", m->refresh / 1000);
        panel_add(v, m->refresh == d->refresh, set_refresh, d->name, m->refresh);
    }
    g_ptr_array_free(modes, TRUE);
    panel_show();
}

static void set_rotation(const char *arg, int num)
{
    display_set(arg, "keep", num, 0);
}

static void act_rotation(Item *it)
{
    DisplayInfo *d = disp_find(it->arg);
    if (!d) return;
    panel_begin(it->title);
    static const int rots[] = {0, 90, 180, 270};
    for (unsigned i = 0; i < G_N_ELEMENTS(rots); i++) {
        char v[32];
        g_snprintf(v, sizeof v, "%d degrees", rots[i]);
        panel_add(v, rots[i] == d->rotation, set_rotation, d->name, rots[i]);
    }
    panel_show();
}

static void act_primary(Item *it)
{
    /* The compositor moves every app to this display; the shell follows
     * by remembering it as its preferred output (config: output). */
    config_set_str("output", it->arg);
    display_set(it->arg, "keep", -1, 1);
}

void output_populate(Level *l)
{
    DisplayInfo *d = disp_find(l->arg);
    if (!d) {
        ui_note(l, "Display not found. It may have been unplugged.");
        return;
    }
    char *v = fmt_mode(d->w, d->h, d->refresh);
    { Item *it = set_row(l, "resolution", "Resolution", "The picture size. Auto picks the best size for this display.", v, act_resolution); it->arg = g_strdup(d->name); }
    g_free(v);
    char *r = g_strdup_printf("%d Hz", d->refresh / 1000);
    { Item *it = set_row(l, "refresh", "Refresh Rate", "How many pictures per second. Only rates for the current size are offered.", r, act_refresh); it->arg = g_strdup(d->name); }
    g_free(r);
    char *rot = g_strdup_printf("%d degrees", d->rotation);
    { Item *it = set_row(l, "rotation", "Rotation", "Turns the picture. Apps and the menu follow.", rot, act_rotation); it->arg = g_strdup(d->name); }
    g_free(rot);
    { Item *it = set_row(l, "primary", "Primary Display", "The menu and all apps use this display. The other one shows only the wallpaper.", d->primary ? "Primary" : "", act_primary); it->arg = g_strdup(d->name); }
}

static void act_displays(Item *it)
{
    (void)it;
    ui_push("set:displays", "Displays", displays_populate, NULL);
}

void display_populate(Level *l)
{
    char v[16];
    /* Displays first: the native submenu for resolution, refresh,
     * rotation and the primary display. */
    {
        char *wish = config_str("output", "");
        Item *it = set_row(l, "displays", "Displays",
            "Resolution, refresh rate, rotation and the primary display. Changes apply to zrn-xmb only.",
            *wish ? wish : "Automatic", act_displays);
        it->submenu = true;
        g_free(wish);
    }
    bool log = log_in_use();
    if (log)
        log_rows(l);
    int p = log ? -1 : percent(); /* the log screen has the same backlight */
    if (p >= 0) {
        g_snprintf(v, sizeof v, "%d%%", p);
        set_row(l, "light", SYS("msg_brightness", "Brightness"), "Adjusts the brightness of the screen.",
                v, act_light);
    }
    int o = config_int("overscan", 0);
    g_snprintf(v, sizeof v, "%d%%", o);
    set_row(l, "overscan", "Display Area", "Set this option if the edges of the screen are cut off by the TV.",
            o ? v : SYS("msg_off", "Off"), act_overscan);
    set_row(l, "delay", "Start-Up Delay", "Sets how long the screen stays black before the start-up sequence. A TV "
            "needs time to show the picture.", seconds(boot_delay()), act_delay);
    int gs = CLAMP(config_int("gameboot_style", 1), 0, 2);
    set_row(l, "gameboot_style", "Game Start Animation",
            "Selects the animation played when launching a game.",
            GAMEBOOT_LABELS[gs], act_gameboot_style);
}
