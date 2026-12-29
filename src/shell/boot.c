/* Times and curves are those of the original scene script and timeline; see
 * "Start-up" in docs/xmb-spec.md. The logo is a texture lit by a point light
 * that passes from left to right, so it is drawn with a small shader. */
#include "boot.h"
#include "anim.h"
#include "app.h"
#include "audio.h"
#include "gfx.h"
#include "images.h"
#include "metrics.h"
#include "util.h"
#include <fcntl.h>
#include <unistd.h>

#define AUDIO_WAIT 3.0   /* seconds to wait for the sound server */

static struct {
    bool play, logo, started, chime, chime_pending, ready, drawn;
    Sound sound;
    double asked, t0, skipped; /* < 0 = not yet */
    double black;              /* since when the display shows black; < 0 = not yet */
    int delay;                 /* default for this display, in seconds */
    GLuint prog, vbo;
    GLint u_rect, u_light, u_att, u_col, u_alpha;
} B = {.skipped = -1, .black = -1};

bool boot_first_time(void)
{
    const char *dir = g_getenv("XDG_RUNTIME_DIR");
    if (!dir)
        return true;
    char *p = g_build_filename(dir, "zrn-xmb-booted", NULL);
    int fd = open(p, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    g_free(p);
    if (fd < 0)
        return false;
    close(fd);
    return true;
}

void boot_init(bool play)
{
    B.play = play;
    B.asked = app.now;
    int sound = config_int("boot_sound", 1);
    B.chime = play && sound;
    audio_hold(B.chime); /* an HDMI link needs a moment to wake up: silence until then */
    B.sound = sound == 2 ? SND_BOOT_OLD : SND_BOOT;
    B.logo = play && asset_tex("boot.logo") != NULL;
    if (!B.logo)
        return;
    static const char *const at[] = {"pos", NULL};
    B.prog = gfx_program(
        "attribute vec2 pos; uniform vec4 rect; varying vec2 uv, p;\n"
        "void main() { uv = pos; p = vec2(pos.x * 2.0 - 1.0, 1.0 - pos.y * 2.0) * vec2(1.28, 0.64);\n"
        "  gl_Position = vec4(rect.xy + pos * rect.zw, 0.0, 1.0); }\n",
        "precision mediump float; varying vec2 uv, p; uniform sampler2D tex;\n"
        "uniform vec2 light; uniform vec3 att; uniform float col, alpha;\n"
        "void main() { vec4 c = texture2D(tex, uv); float d = distance(p, light);\n"
        "  float l = min(col / max(att.x + att.y * d + att.z * d * d, 0.001), 1.0);\n"
        "  gl_FragColor = c * l * alpha; }\n", at);
    B.u_rect = glGetUniformLocation(B.prog, "rect");
    B.u_light = glGetUniformLocation(B.prog, "light");
    B.u_att = glGetUniformLocation(B.prog, "att");
    B.u_col = glGetUniformLocation(B.prog, "col");
    B.u_alpha = glGetUniformLocation(B.prog, "alpha");
    static const float q[] = {0, 0, 1, 0, 0, 1, 1, 1};
    glGenBuffers(1, &B.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, B.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STATIC_DRAW);
}

void boot_display(const char *name)
{
    static const char *const external[] = {"HDMI", "DP", "DVI", "VGA"};
    int delay = 0;
    for (unsigned i = 0; name && i < G_N_ELEMENTS(external); i++)
        if (g_str_has_prefix(name, external[i]))
            delay = 3;
    /* A TV that is gone for a moment comes back: do not begin on the laptop meanwhile. */
    B.delay = B.started ? delay : MAX(B.delay, delay);
    if (B.started)
        return;
    B.drawn = false; /* nothing was seen on this one yet */
    B.black = -1;
}

int boot_delay(void)
{
    int s = config_int("boot_delay", -1);
    return s < 0 ? B.delay : MIN(s, 10);
}

void boot_ready(void)
{
    if (B.ready)
        return;
    B.ready = true;
    B.asked = app.now;
    if (app.mode != MODE_HOME) /* a program is already in front: no sequence behind it */
        B.play = B.logo = B.chime = false;
}

void boot_drawn(void) { B.drawn = B.ready; }

void boot_step(void)
{
    if (!B.ready || !(B.drawn || app.offscreen))
        return;
    /* The audio server can be slower than the screen: if the visuals
     * started before it was ready, play the chime as soon as it is,
     * instead of dropping it for the whole session. */
    if (B.chime_pending && !app.offscreen && audio_ready()) {
        B.chime_pending = false;
        audio_play(B.sound);
        audio_hold(false);
    }
    if (B.started)
        return;
    /* A TV shows nothing for a while after its mode was set. */
    if (B.black < 0)
        B.black = app.now;
    int wait = B.play ? boot_delay() : 0;
    if (app.now - B.black < wait)
        return;
    /* Picture and sound start together; the screen stays black until then. */
    if (B.chime && !app.offscreen && !audio_ready() && app.now - B.asked < AUDIO_WAIT)
        return;
    B.started = true;
    B.t0 = app.now;
    if (B.chime) {
        if (!app.offscreen && !audio_ready())
            B.chime_pending = true; /* keep the hold until it plays */
        else
            audio_play(B.sound);
    }
    if (!B.chime_pending)
        audio_hold(false);
    if (wait)
        g_printerr("start-up: began after %.2f s of black\n", app.now - B.black);
}

static double now(void) { return B.started ? app.now - B.t0 : 0; }

static float since_skip(void) { return B.skipped < 0 ? 0 : (float)(app.now - B.skipped); }

/* When the menu starts to show; input is unlocked at the same moment
 * [measured: xmb-spec.md 6]. No key skips the sequence. */
static float menu_at(void) { return B.logo ? M.BOOT_MENU_S : B.play ? M.BOOT_SHORT_S : M.INTRO_MENU_AT_S; }

bool boot_locked(void)
{
    return !B.started || (B.skipped < 0 ? now() < menu_at() : since_skip() < 0.15f);
}

void boot_skip(void)
{
    if (!B.ready || !B.play || B.skipped >= 0 || !boot_locked())
        return;
    if (!B.started) {
        B.started = true;
        B.t0 = app.now;
        audio_hold(false);
    }
    B.skipped = app.now;
    audio_boot_stop(0.4f);
}

/* How far the background has come from black to its day look: a hundredth of
 * the rest per frame at 60 Hz, until the blend to the hour takes over
 * [measured: xmb-spec.md 6]. */
static float out_of_black(float t)
{
    return 1 - powf(M.BOOT_BG_KEEP, 60 * CLAMP(t, 0, M.BOOT_HOUR_AT_S));
}

float boot_background(void)
{
    if (!B.started)
        return 0;
    float at = B.play ? 0.6f : 0;
    float t = (float)now();
    float v = B.logo ? lerpf(out_of_black(t), 1, smooth01((t - M.BOOT_HOUR_AT_S) / M.BOOT_HOUR_S)) : smooth01((t - at) / M.INTRO_BG_S);
    return fmaxf(v, smooth01(since_skip() / 0.4f));
}

bool boot_presets(float mix[2])
{
    float t = (float)now();
    if (!B.logo || t > M.BOOT_HOUR_AT_S + M.BOOT_HOUR_S || since_skip() > 1)
        return false;
    float skip = smooth01(since_skip() / 0.4f);
    mix[0] = fmaxf(out_of_black(t), skip);
    mix[1] = fmaxf(smooth01((t - M.BOOT_HOUR_AT_S) / M.BOOT_HOUR_S), skip);
    return true;
}

float boot_menu(void)
{
    if (!B.started)
        return 0;
    float v = smooth01(((float)now() - menu_at()) / M.INTRO_MENU_S);
    return fmaxf(v, smooth01((since_skip() - 0.15f) / 0.4f));
}

/* CSS-style cubic bezier through (x1, y1) and (x2, y2). */
static float bezier(float x, float x1, float y1, float x2, float y2)
{
    x = clamp01(x);
    float lo = 0, hi = 1, t = x;
    for (int i = 0; i < 24; i++) {
        t = (lo + hi) / 2;
        float u = 1 - t, bx = 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t;
        if (bx < x)
            lo = t;
        else
            hi = t;
    }
    float u = 1 - t;
    return 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t;
}

static float ramp(float t, float at, float len) { return clamp01((t - at) / len); }

static void layer(const Tex *t, int w, int h, float alpha, bool lit, float lx, float ly, const float att[3],
                  float col)
{
    if (!t || alpha <= 0.002f)
        return;
    /* The plane model reaches from -1 to 1, scaled by 1.28 x 0.64: at 1080
     * lines 691 pixels for a texture of 700. It stands at x = 1.85, seen by a camera 4 units away with a
     * vertical field of view that covers exactly 4 units. */
    float unit = h / 4.0f, aspect = (float)w / h;
    float cx = (aspect > 1.5f ? 1.85f : 1.25f) * unit * 2 / w;
    float pw = 2.56f * unit * 2 / w, ph = 1.28f * unit * 2 / h;
    float px = 2.0f / w, py = 2.0f / h; /* snap to whole pixels */
    float x = roundf((cx - pw / 2) / px) * px, y = roundf((ph / 2) / py) * py;
    glUseProgram(B.prog);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glUniform4f(B.u_rect, x, y, pw, -ph);
    glUniform2f(B.u_light, lx, ly);
    glUniform3f(B.u_att, lit ? att[0] : 1, lit ? att[1] : 0, lit ? att[2] : 0);
    glUniform1f(B.u_col, lit ? col : 1);
    glUniform1f(B.u_alpha, alpha);
    glBindBuffer(GL_ARRAY_BUFFER, B.vbo);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gfx_dirty();
}

void boot_draw(int w, int h)
{
    float t = (float)now();
    if (!B.logo || !B.started || t > 6)
        return;
    gfx_flush();
    float gone = B.skipped < 0 ? 1 : 1 - clamp01(since_skip() / 0.3f);
    float in = ramp(t, 1.5f, 1.3f), out = bezier(ramp(t, 4.3f, 1.2f), 0.8f, 0, 0.8f, 1);
    float att[3], lx = -3 + 3 * in, ly = 0.5f;
    float from[3] = {1, 0, 0}, mid[3] = {0.1f, 0.1f, 0.1f}, end[3] = {0, 1, 4};
    for (int i = 0; i < 3; i++)
        att[i] = lerpf(lerpf(from[i], mid[i], in), end[i], out);
    lx += 2.25f * out;
    ly += 1.5f * out;
    layer(asset_tex("boot.logo"), w, h, ramp(t, 0, 1.5f) * (1 - out) * gone, true, lx, ly, att, in * (1 - out));
    float blur = bezier(ramp(t, 2.55f, 0.5f), 0.1f, 0, 0.1f, 1) *
                 (1 - bezier(ramp(t, 3.3f, 0.5f), 0.1f, 0, 0.1f, 1));
    layer(asset_tex("boot.logo_blur"), w, h, blur * gone, false, 0, 0, att, 1);
    layer(asset_tex("boot.logo_footer"), w, h, ramp(t, 3.3f, 0.5f) * (1 - out) * gone, false, 0, 0, att, 1);
}
