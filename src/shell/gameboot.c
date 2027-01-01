/* Timelines for anim_gameboot (selected by config key gameboot_style):
 *   0 = retail 4.92 (see "Start-up" in docs/xmb-spec.md)
 *   1 = 0.90 OG     (default; matches 0.90 OG GAMEBOOT PORT 4.XX/custom_render_plugin.rco)
 *   2 = 0.90 NORMAL (matches 0.90 NORMAL GAMEBOOT PORT 4.XX/custom_render_plugin.rco)
 * The game is started when the logo leaves: its window would otherwise cover it. */
#include "gameboot.h"
#include "anim.h"
#include "app.h"
#include "apps.h"
#include "audio.h"
#include "gfx.h"
#include "images.h"
#include "ui.h"
#include "util.h"
#include <glib.h>

#define LOGO "icons/custom_render_plugin.tex_ps3logo.png"
#define BACK_S 0.4f

typedef struct {
    float logo_in, logo_in_s;
    float logo_out, logo_out_s;
    float resize_out_s;       /* 0.90 NORMAL resizes over 3000 ms while fading out over 150 ms */
    float finished;
    bool mode3_curves;        /* RCO accel=3 (mode3) vs retail mode4/mode1 */
    const char *bg_preset[2]; /* fired in order */
    float bg_at[2], bg_len[2];
} GamebootSpec;

static const GamebootSpec SPECS[3] = {
    [0] = { /* retail 4.92 */
        .logo_in = 0.5f, .logo_in_s = 0.863f,
        .logo_out = 1.6f, .logo_out_s = 0.174f, .resize_out_s = 0.174f,
        .finished = 2.8f, .mode3_curves = false,
        .bg_preset = {"gameboot2", "gameboot3"},
        .bg_at = {0.0f, 0.5f}, .bg_len = {0.25f, 1.25f},
    },
    [1] = { /* 0.90 OG: BG2 -> Delay 2000 -> BG3 -> Delay 1300 -> Fade/Resize 150 -> Finished */
        .logo_in = 0.0f, .logo_in_s = 0.15f,
        .logo_out = 3.3f, .logo_out_s = 0.15f, .resize_out_s = 0.15f,
        .finished = 3.45f, .mode3_curves = true,
        .bg_preset = {"gameboot2", "gameboot3"},
        .bg_at = {0.0f, 2.0f}, .bg_len = {0.25f, 1.25f},
    },
    [2] = { /* 0.90 NORMAL: BG3 -> Delay 100 -> BG2 -> Delay 4000 -> Fade 150 / Resize 3000 -> Delay 500 -> Finished */
        .logo_in = 0.0f, .logo_in_s = 0.15f,
        .logo_out = 4.1f, .logo_out_s = 0.15f, .resize_out_s = 3.0f,
        .finished = 4.6f, .mode3_curves = true,
        .bg_preset = {"gameboot3", "gameboot2"},
        .bg_at = {0.0f, 0.1f}, .bg_len = {1.25f, 0.25f},
    },
};

static struct {
    char **argv, *name;
    double t0;
    int style;
    bool running, waiting;   /* waiting: the game is not started yet */
    double stopped;
    const char *left_preset[2];
    float left_weight[2];    /* background mix when it stopped */
} G = {.stopped = -100, .style = 1};

static const GamebootSpec *spec(void) { return &SPECS[CLAMP(G.style, 0, 2)]; }
static float now(void) { return (float)(app.now - G.t0); }

bool gameboot_running(void) { return G.running; }
bool gameboot_locked(void) { return G.running && now() < spec()->finished; }

void gameboot_start(const char *const *argv, const char *name)
{
    if (!asset_tex(LOGO)) {
        launch_argv(argv, NULL, name);
        return;
    }
    g_strfreev(G.argv);
    g_free(G.name);
    G.argv = g_strdupv((char **)argv);
    G.name = g_strdup(name);
    G.style = CLAMP(config_int("gameboot_style", 1), 0, 2);
    G.t0 = app.now;
    G.running = G.waiting = true;
    ui_launching(name);
    if (config_int("boot_sound", 1))
        audio_play(SND_GAMEBOOT);
}

void gameboot_step(void)
{
    const GamebootSpec *s = spec();
    if (!G.running || !G.waiting || now() < s->logo_out + s->logo_out_s)
        return;
    G.waiting = false;
    if (!launch_argv((const char *const *)G.argv, NULL, G.name))
        ui_launch_done(); /* a dialog says why */
}

void gameboot_presets(const char *presets[2], float weights[2])
{
    const GamebootSpec *s = spec();
    if (G.running) {
        float t = now();
        for (int i = 0; i < 2; i++) {
            presets[i] = s->bg_preset[i];
            weights[i] = smooth01((t - s->bg_at[i]) / s->bg_len[i]);
        }
        return;
    }
    float k = 1 - smooth01((float)(app.now - G.stopped) / BACK_S);
    for (int i = 0; i < 2; i++) {
        presets[i] = G.left_preset[i];
        weights[i] = G.left_weight[i] * k;
    }
}

void gameboot_stop(void)
{
    if (!G.running)
        return;
    gameboot_presets(G.left_preset, G.left_weight);
    G.running = G.waiting = false;
    G.stopped = app.now;
}

void gameboot_draw(int w, int h)
{
    const Tex *t = G.running ? asset_tex(LOGO) : NULL;
    const GamebootSpec *s = spec();
    float at = now();
    float out_a = s->mode3_curves ? mode3((at - s->logo_out) / s->logo_out_s)
                                  : mode1((at - s->logo_out) / s->logo_out_s);
    float out_s = s->mode3_curves ? mode3((at - s->logo_out) / s->resize_out_s)
                                  : out_a;
    float alpha = mode3((at - s->logo_in) / s->logo_in_s) * (1 - out_a);
    if (!t || alpha <= 0.002f)
        return;
    float in_s = s->mode3_curves ? mode3((at - s->logo_in) / s->logo_in_s)
                                 : mode4((at - s->logo_in) / s->logo_in_s, s->logo_in_s);
    float k = lerpf(0.938f, 1, in_s);
    k = lerpf(k, 1.284f, out_s) * fminf(w / 1920.0f, h / 1080.0f);
    float lw = t->w * k, lh = t->h * k;
    gfx_tex(t, (w - lw) / 2, (h - lh) / 2, lw, lh, WHITE(alpha));
}
