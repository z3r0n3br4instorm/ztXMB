/* Sound Settings: volume and output device (wpctl, or pactl when
 * there is no PipeWire), key tone, start-up sound. */
#include "audio.h"
#include "settings.h"
#ifdef __APPLE__
#include "sound_mac.h"
#endif
#include "util.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *id; char *name; bool current; } Sink; /* id: wpctl number, pactl Name: */

static struct {
    bool known, muted;
    int volume;
    GPtrArray *sinks;
    int want;       /* volume still to be sent, -1 = none */
    bool sending;
    bool pactl;     /* no wpctl: talk PulseAudio instead */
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
/* pactl: "Volume: front-left: 65536 / 100% ..." + "Mute: yes/no" */
static void got_volume_pactl(bool ok, const char *out, void *u)
{
    (void)u;
    if (!ok)
        return;
    const char *v = strstr(out, "Volume:");
    const char *pct = v ? strchr(v, '/') : NULL;
    if (!pct)
        return;
    A.volume = (int)lround(g_ascii_strtod(pct + 1, NULL));
    A.muted = (const char *)strstr(out, "Mute: yes") != NULL;
    A.known = true;
    ui_rebuild("set:sound");
}

/* pactl list-sinks blocks: Name: <...>, Mute:, Volume: ... / NN%,
 * Flags: ... DEFAULT ... */
static void got_status_pactl(bool ok, const char *out, void *u)
{
    (void)u;
    if (!ok)
        return;
    GPtrArray *s = g_ptr_array_new_with_free_func(sink_free);
    char **blocks = g_strsplit(out, "\n\n", -1);
    for (char **b = blocks; *b; b++) {
        char *name = NULL, *vol = strstr(*b, "Volume:");
        char *pct = vol ? strchr(vol, '/') : NULL;
        if (!pct)
            continue;
        const char *nl = strstr(*b, "Name: <");
        if (nl) {
            const char *v = nl + 7, *gt = strchr(v, '>');
            if (gt)
                name = g_strndup(v, (size_t)(gt - v));
        }
        Sink *k = g_new(Sink, 1);
        *k = (Sink){g_strdup(name ? name : ""), g_strdup(name ? name : "?"),
                    strstr(*b, "Flags:") && strstr(strstr(*b, "Flags:"), "DEFAULT") != NULL};
        g_free(name);
        (void)pct;
        g_ptr_array_add(s, k);
    }
    g_strfreev(blocks);
    if (A.sinks)
        g_ptr_array_free(A.sinks, TRUE);
    A.sinks = s;
    ui_rebuild("set:sound");
}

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
        char *ids = g_strdup_printf("%ld", id);
        *k = (Sink){ids, g_strstrip(name), memchr(*l, '*', num - *l) != NULL};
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
    if (have_program("wpctl"))
        A.pactl = false;
    else if (have_program("pactl"))
        A.pactl = true;
    else
        return;
    if (A.pactl) {
        proc_run(ARGV("pactl", "get-sink-volume", "@DEFAULT_SINK@"), 4000, got_volume_pactl, NULL);
        proc_run(ARGV("pactl", "list-sinks"), 4000, got_status_pactl, NULL);
    } else {
        proc_run(ARGV("wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"), 4000, got_volume, NULL);
        proc_run(ARGV("wpctl", "status"), 4000, got_status, NULL);
    }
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
    if (A.pactl) {
        proc_change(ARGV("pactl", "set-sink-volume", "@DEFAULT_SINK@", v), 4000,
                    volume_sent, NULL);
    } else {
        proc_change(ARGV("wpctl", "set-volume", "-l", "1.0", "@DEFAULT_AUDIO_SINK@", v), 4000,
                    volume_sent, NULL);
    }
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
    if (A.pactl)
        proc_change(ARGV("pactl", "set-sink-mute", "@DEFAULT_SINK@", on ? "1" : "0"), 4000, changed, NULL);
    else
        proc_change(ARGV("wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", on ? "1" : "0"), 4000, changed, NULL);
}

static void set_sink(const char *id, int n)
{
    (void)n;
    if (A.pactl)
        proc_change(ARGV("pactl", "set-default-sink", id), 4000, changed, NULL);
    else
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
        panel_add(s->name, s->current, set_sink, s->id, 0);
    }
    panel_show();
}

static void set_flag(const char *key, int v)
{
    config_set_int(key, v);
    if (!strcmp(key, "sounds"))
        audio_set_muted(!v);
    ui_rebuild("set:sound");
}

static void act_flag(Item *it)
{
    bool on = config_int(it->arg, 1);
    panel_begin(it->title);
    panel_add(SYS("msg_on", "On"), on, set_flag, it->arg, 1);
    panel_add(SYS("msg_off", "Off"), !on, set_flag, it->arg, 0);
    panel_show();
}

static void flag_row(Level *l, const char *key, const char *title, const char *info)
{
    set_row(l, key, title, info, config_int(key, 1) ? SYS("msg_on", "On") : SYS("msg_off", "Off"),
            act_flag)->arg = g_strdup(key);
}

/* The chime of the first system software, when its file is there. */
static bool old_chime(void)
{
    char *p = asset_role("sound.boot_old");
    bool ok = p && g_file_test(p, G_FILE_TEST_EXISTS);
    g_free(p);
    return ok;
}

static void act_boot(Item *it)
{
    int now = config_int("boot_sound", 1);
    panel_begin(it->title);
    panel_add("Standard", now == 1, set_flag, "boot_sound", 1);
    if (old_chime())
        panel_add("Original", now == 2, set_flag, "boot_sound", 2);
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
    flag_row(l, "sounds", SYS("msg_sound_key", "Key Tone"),
             SYS("msg_sound_key_explanation", "Sets whether or not to use key tones on the menu."));
    int boot = config_int("boot_sound", 1);
    set_row(l, "boot_sound", "Start-up Sound", "Sets the sound played when the system or a game starts.",
            boot == 0 ? SYS("msg_off", "Off") : boot == 2 && old_chime() ? "Original" : "Standard", act_boot);
}
