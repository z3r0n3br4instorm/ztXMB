/* Sound Settings: volume and output device (wpctl), key tone, start-up sound. */
#include "audio.h"
#include "settings.h"
#ifdef __APPLE__
#include "sound_mac.h"
#endif
#include "util.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int id; char *name; bool current; } Sink;

static struct {
    bool known, muted;
    int volume;
    GPtrArray *sinks;
    int want;       /* volume still to be sent, -1 = none */
    bool sending;
} A = {.want = -1};

static void sink_free(void *p)
{
    g_free(((Sink *)p)->name);
    g_free(p);
}

#ifdef __APPLE__
static void add_sink(int id, const char *name, bool current)
{
    Sink *k = g_new(Sink, 1);
    *k = (Sink){id, g_strdup(name), current};
    g_ptr_array_add(A.sinks, k);
}

static void read_device(void)
{
    A.known = sound_mac_get(&A.volume, &A.muted);
    if (A.sinks)
        g_ptr_array_free(A.sinks, TRUE);
    A.sinks = g_ptr_array_new_with_free_func(sink_free);
    sound_mac_outputs(add_sink);
}

void sound_refresh(void) { ui_rebuild("set:sound"); } /* it reads, see sound_populate() */

static void set_volume(const char *arg, int v)
{
    (void)arg;
    char text[16];
    g_snprintf(text, sizeof text, "%d%%", v);
    A.volume = v;
    if (!proc_pretend(ARGV("volume", text)))
        sound_mac_set(v);
    ui_rebuild("set:sound");
}

static void set_mute(const char *arg, int on)
{
    (void)arg;
    if (!proc_pretend(ARGV("mute", on ? "1" : "0")))
        sound_mac_mute(on);
    sound_refresh();
}

static void set_sink(const char *id, int n)
{
    (void)n;
    if (!proc_pretend(ARGV("output", id)))
        sound_mac_choose(atoi(id));
    sound_refresh();
}
#else
/* "Volume: 0.45 [MUTED]" */
static void got_volume(bool ok, const char *out, void *u)
{
    (void)u;
    const char *v = ok ? strstr(out, "Volume:") : NULL;
    A.known = v != NULL;
    if (v) {
        A.volume = (int)lround(g_ascii_strtod(v + 7, NULL) * 100);
        A.muted = strstr(v, "MUTED") != NULL;
    }
    ui_rebuild("set:sound");
}

/* Lines of the "Sinks:" block: " |  *   49. Name of the device [vol: 0.40]" */
static void got_status(bool ok, const char *out, void *u)
{
    (void)u;
    if (!ok)
        return;
    GPtrArray *s = g_ptr_array_new_with_free_func(sink_free);
    char **lines = g_strsplit(out, "\n", -1);
    bool in = false;
    for (char **l = lines; *l; l++) {
        if (strstr(*l, "Sinks:")) {
            in = true;
            continue;
        }
        if (!in)
            continue;
        const char *num = *l;
        while (*num && !g_ascii_isdigit(*num) && *num != '[')
            num++;
        char *end;
        long id = strtol(num, &end, 10);
        if (end == num || *end != '.')
            break; /* the empty line that ends the block */
        char *name = g_strdup(end + 1), *vol = strrchr(name, '[');
        if (vol)
            *vol = 0;
        Sink *k = g_new(Sink, 1);
        *k = (Sink){id, g_strstrip(name), memchr(*l, '*', num - *l) != NULL};
        g_ptr_array_add(s, k);
    }
    g_strfreev(lines);
    if (A.sinks)
        g_ptr_array_free(A.sinks, TRUE);
    A.sinks = s;
    ui_rebuild("set:sound");
}

void sound_refresh(void)
{
    if (!have_program("wpctl"))
        return;
    proc_run(ARGV("wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"), 4000, got_volume, NULL);
    proc_run(ARGV("wpctl", "status"), 4000, got_status, NULL);
}

/* One wpctl at a time; a held key only changes what is sent next. */
static void send_volume(void);

static void volume_sent(bool ok, const char *out, void *u)
{
    (void)ok, (void)out, (void)u;
    A.sending = false;
    if (A.want >= 0)
        send_volume();
    else if (!app.dry_run)
        sound_refresh();
}

static void send_volume(void)
{
    char v[16];
    g_snprintf(v, sizeof v, "%d%%", A.want);
    A.want = -1;
    A.sending = true;
    proc_change(ARGV("wpctl", "set-volume", "-l", "1.0", "@DEFAULT_AUDIO_SINK@", v), 4000,
                volume_sent, NULL);
}

static void set_volume(const char *arg, int v)
{
    (void)arg;
    A.volume = A.want = v;
    ui_rebuild("set:sound");
    if (!A.sending)
        send_volume();
}

static void changed(bool ok, const char *out, void *u)
{
    (void)ok, (void)out, (void)u;
    sound_refresh();
}

static void set_mute(const char *arg, int on)
{
    (void)arg;
    proc_change(ARGV("wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", on ? "1" : "0"), 4000, changed, NULL);
}

static void set_sink(const char *id, int n)
{
    (void)n;
    proc_change(ARGV("wpctl", "set-default", id), 4000, changed, NULL);
}

#endif

static void act_volume(Item *it) { panel_slider(it->title, "sound", MIN(A.volume, 100), 0, 5, set_volume); }

static void act_mute(Item *it)
{
    panel_begin(it->title);
    panel_add(SYS("msg_on", "On"), A.muted, set_mute, NULL, 1);
    panel_add(SYS("msg_off", "Off"), !A.muted, set_mute, NULL, 0);
    panel_show();
}

static void act_sink(Item *it)
{
    panel_begin(it->title);
    for (unsigned i = 0; A.sinks && i < A.sinks->len; i++) {
        const Sink *s = A.sinks->pdata[i];
        char id[16];
        g_snprintf(id, sizeof id, "%d", s->id);
        panel_add(s->name, s->current, set_sink, id, 0);
    }
    panel_show();
}

static void set_flag(const char *key, int v)
{
    config_set_int(key, v);
    if (!strcmp(key, "sounds"))
        audio_set_key_mode(v);
    ui_rebuild("set:sound");
}

static bool theme_090_has_sound(const char *file)
{
    char *paths[] = {
        g_build_filename(g_get_user_data_dir(), "zrn-xmb", "themes", "0.90-hybrid", "assets", "sounds", file, NULL),
        g_build_filename(g_get_user_data_dir(), "zrn-xmb", "themes", "0.90-classic", "assets", "sounds", file, NULL),
        g_build_filename("/usr/share/zrn-xmb/assets/themes/0.90-hybrid/assets/sounds", file, NULL),
        g_build_filename("/usr/share/zrn-xmb/assets/themes/0.90-classic/assets/sounds", file, NULL),
    };
    bool ok = false;
    for (unsigned k = 0; k < G_N_ELEMENTS(paths); k++) {
        if (!ok && g_file_test(paths[k], G_FILE_TEST_EXISTS))
            ok = true;
        g_free(paths[k]);
    }
    return ok;
}

static bool key_090_available(void)
{
    return theme_090_has_sound("system_plugin.snd_cursor.wav");
}

static const char *key_tone_label(int v)
{
    bool is090 = xmb_theme_is_090();
    if (v == 0)
        return SYS("msg_off", "Off");
    if (is090) {
        if (v == 2)
            return "Standard (4.92)";
        return "Default (0.90)";
    }
    if (v == 3 && key_090_available())
        return "OG (0.90)";
    return "Default (4.92)";
}

static void act_key_tone(Item *it)
{
    int now = config_int("sounds", 1);
    bool is090 = xmb_theme_is_090();
    panel_begin(it->title);
    if (is090) {
        /* 0.90 Classic & 0.90 Hybrid: Default (0.90), Standard (4.92), Off */
        panel_add("Default (0.90)", now == 1 || now == 3, set_flag, "sounds", 1);
        panel_add("Standard (4.92)", now == 2, set_flag, "sounds", 2);
    } else {
        /* 4.92 Retail: Default (4.92), OG (0.90), Off */
        panel_add("Default (4.92)", now == 1 || now == 2, set_flag, "sounds", 1);
        if (key_090_available())
            panel_add("OG (0.90)", now == 3, set_flag, "sounds", 3);
    }
    panel_add(SYS("msg_off", "Off"), now == 0, set_flag, "sounds", 0);
    panel_show();
}

/* Chimes available in all themes: 4.92 (Standard), 1.00 (Original), and 0.90. */
static bool chime_090_available(void)
{
    return theme_090_has_sound("boot.wav");
}

static bool old_chime(void)
{
    if (g_file_test("/usr/share/zrn-xmb/assets/sounds/boot_old.wav", G_FILE_TEST_EXISTS))
        return true;
    char *p = asset_role("sound.boot_old");
    bool ok = p && g_file_test(p, G_FILE_TEST_EXISTS);
    g_free(p);
    return ok;
}

static const char *boot_sound_label(int v)
{
    bool is090 = xmb_theme_is_090();
    if (v == 0)
        return SYS("msg_off", "Off");
    if (v == 2 && old_chime())
        return "Original (1.00)";
    if (is090) {
        if (v == 3)
            return "Standard (4.92)";
        return "Default (XMB 0.90)";
    }
    if (v == 4 && chime_090_available())
        return "XMB 0.90";
    return "Default (4.92)";
}

static void act_boot(Item *it)
{
    int now = config_int("boot_sound", 1);
    bool is090 = xmb_theme_is_090();
    panel_begin(it->title);
    if (is090) {
        /* 0.90 Classic & 0.90 Hybrid: Default (XMB 0.90), Standard (4.92), Original (1.00), Off */
        panel_add("Default (XMB 0.90)", now == 1 || now == 4, set_flag, "boot_sound", 1);
        panel_add("Standard (4.92)", now == 3, set_flag, "boot_sound", 3);
        if (old_chime())
            panel_add("Original (1.00)", now == 2, set_flag, "boot_sound", 2);
    } else {
        /* 4.92 Retail: Default (4.92), Original (1.00), XMB 0.90, Off */
        panel_add("Default (4.92)", now == 1 || now == 3, set_flag, "boot_sound", 1);
        if (old_chime())
            panel_add("Original (1.00)", now == 2, set_flag, "boot_sound", 2);
        if (chime_090_available())
            panel_add("XMB 0.90", now == 4, set_flag, "boot_sound", 4);
    }
    panel_add(SYS("msg_off", "Off"), now == 0, set_flag, "boot_sound", 0);
    panel_show();
}

void sound_populate(Level *l)
{
#ifdef __APPLE__
    read_device(); /* takes no time, so the cursor starts on the first row */
#endif
    if (A.known) {
        char v[16];
        g_snprintf(v, sizeof v, "%d%%", A.volume);
        set_row(l, "volume", "Volume", "Adjusts the volume of this system.", v, act_volume);
        set_row(l, "mute", "Mute", "Turns off all sound of this system.",
                A.muted ? SYS("msg_on", "On") : SYS("msg_off", "Off"), act_mute);
    }
    const Sink *cur = NULL;
    for (unsigned i = 0; A.sinks && i < A.sinks->len; i++)
        if (((Sink *)A.sinks->pdata[i])->current)
            cur = A.sinks->pdata[i];
    if (A.sinks && A.sinks->len)
        set_row(l, "sink", SYS("msg_sound_output_setting", "Audio Output Settings"),
                SYS("msg_sound_output_setting_explanation", "Sets the audio output device."),
                cur ? cur->name : NULL, act_sink);
    int sounds = config_int("sounds", 1);
    set_row(l, "sounds", SYS("msg_sound_key", "Key Tone"),
            SYS("msg_sound_key_explanation", "Sets whether or not to use key tones on the menu."),
            key_tone_label(sounds), act_key_tone);
    int boot = config_int("boot_sound", 1);
    set_row(l, "boot_sound", "Start-up Sound", "Sets the sound played when the system or a game starts.",
            boot_sound_label(boot), act_boot);
}
