/* The background: the original's scene (wave_scene.h), or a simple ribbon
 * where its data or OpenGL 4.2 are missing, or a picture. */
#include "wave.h"
#include "app.h"
#include "images.h"
#include "metrics.h"
#include "ribbon.h"
#include "util.h"
#include "vis_canyon.h"
#include "wave_scene.h"
#include <EGL/egl.h>
#include <math.h>

#define COMPILERS 4

static enum { UNTRIED, WAITING, ORIGINAL, SIMPLE } kind;
static char *data_dir;
static double first_month, first_hour;
static gint64 begun;

static struct {
    GThread *thread;
    EGLContext ctx[COMPILERS];
    int done;              /* atomic */
} compiler;

static double passed = 1 / 60.0; /* seconds since it was last drawn; the first frame counts */

/* Month 1..12 and the part of it that has passed, as the console counts:
 * 29 February is the 28th [ps3-xmb, LocalClock.h]. */
double wave_month(int month, int day)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int n = days[month - 1];
    return month + (double)(MIN(day, n) - 1) / n;
}

static void simple(void)
{
    kind = SIMPLE;
    ribbon_init();
}

static bool forced(void) { return !g_strcmp0(g_getenv("ZRN_XMB_WAVE"), "original"); }

/* The directory with the original's data, or NULL to draw the simple one. */
static char *original_data(void)
{
    if (!gfx_desktop() || !g_strcmp0(g_getenv("ZRN_XMB_WAVE"), "simple"))
        return NULL;
    if (gfx_software() && !forced()) {
        g_printerr("wave: %s draws without a graphics chip; drawing the simple one\n", glGetString(GL_RENDERER));
        return NULL;
    }
    char *file = asset_path("wave/data/shaders/manifest.json"), *dir = NULL;
    if (file) {
        char *shaders = g_path_get_dirname(file);
        dir = g_path_get_dirname(shaders);
        g_free(shaders);
        g_free(file);
    }
    return dir;
}

static void original(void)
{
    kind = wave_scene_init(data_dir, first_month, first_hour) ? ORIGINAL : UNTRIED;
    gfx_restore();
    if (kind != ORIGINAL)
        simple();
    else
        g_printerr("wave: ready after %.2f s\n", (g_get_monotonic_time() - begun) / 1e6);
    passed = 1 / 60.0;
}

static bool use_context(int i) { return gfx_use_context(compiler.ctx[i]); }
static void drop_context(int i) { gfx_drop_context(compiler.ctx[i]); }

static void *compile(void *unused)
{
    int n = 0;
    while (n < COMPILERS && compiler.ctx[n] != EGL_NO_CONTEXT)
        n++;
    wave_scene_compile(data_dir, first_month, first_hour, n, use_context, drop_context);
    g_atomic_int_set(&compiler.done, 1);
    return unused;
}

static void finish(void)
{
    g_thread_join(compiler.thread);
    compiler.thread = NULL;
    original(); /* quick now */
}

void wave_prepare(const WaveLook *look, bool now)
{
    if (kind != UNTRIED || look->picture)
        return;
    data_dir = original_data();
    if (!data_dir) {
        simple();
        return;
    }
    begun = g_get_monotonic_time();
    first_month = look->month;
    first_hour = look->hour;
    if (!wave_scene_compiled()) {
        for (int i = 0; i < MIN(COMPILERS, (int)g_get_num_processors()); i++)
            if ((compiler.ctx[i] = gfx_second_context()) == EGL_NO_CONTEXT)
                break;
    }
    if (compiler.ctx[0] == EGL_NO_CONTEXT) {
        original();
        return;
    }
    kind = WAITING;
    compiler.thread = g_thread_new("wave", compile, NULL);
    if (now)
        finish();
}

bool wave_busy(void) { return compiler.thread && !g_atomic_int_get(&compiler.done); }

bool wave_ready(void)
{
    if (kind == WAITING && g_atomic_int_get(&compiler.done))
        finish();
    return kind != WAITING;
}

void wave_step(double dt)
{
    passed = fmin(passed + dt, 0.1);
}

static void draw_picture(int w, int h, const WaveLook *look)
{
    const Tex *p = look->picture; /* fill the screen, cut what is over */
    float k = fmaxf((float)w / p->w, (float)h / p->h);
    float cu = (1 - w / (p->w * k)) / 2, cv = (1 - h / (p->h * k)) / 2;
    gfx_rect(0, 0, w, h, BLACK(look->alpha));
    gfx_tex_uv(p, 0, 0, w, h, (float[4]){cu, cv, 1 - cu, 1 - cv},
               WHITE(look->fade * (1 - 0.2f * wave_start_weight(look, "gameboot2")) *
                     (1 - wave_start_weight(look, "gameboot3")) * look->alpha));
    gfx_flush();
}

static bool draw_scene(int w, int h, const WaveLook *look)
{
    SceneLook s = {.month = look->month, .hour = look->hour, .own_colour = look->own_colour,
                   .colour = {look->base.r * look->level, look->base.g * look->level, look->base.b * look->level}};
    if (M.PARTICLE_HEIGHT_RULE > 0) /* [measured: xmb-spec.md 5.4] */
        s.small_screen = h >= 1080 ? 0 : h >= 720 ? 0.5f : 1;
    float fade = look->fade;
    if (look->booting) {
        s.layer[0].preset = look->boot_preset[0];
        s.layer[0].weight = look->boot_weight[0];
        s.layer[1].preset = look->boot_preset[1];
        s.layer[1].weight = look->boot_weight[1];
        fade = look->boot_wait ? 0 : 1;
        if (look->boot_wait) /* stay frozen at t=0 until start-up actually begins */
            passed = 0;
    }
    s.layer[2].preset = look->start_preset[0];
    s.layer[2].weight = look->start_weight[0];
    s.layer[3].preset = look->start_preset[1];
    s.layer[3].weight = look->start_weight[1];

    gfx_flush();
    Tex t = {wave_scene_draw(w, h, passed, &s), w, h};
    gfx_restore();
    passed = 0;
    if (!t.id)
        return false;
    glViewport(0, 0, w, h);
    gfx_tex_uv(&t, 0, 0, w, h, (float[4]){0, 1, 1, 0}, (Color){fade, fade, fade, look->alpha});
    gfx_flush();
    return true;
}

static bool draw_canyon(int w, int h, const WaveLook *look)
{
    if (!gfx_desktop() || vis_canyon_failed())
        return false;
    if (!vis_canyon_ready() && !vis_canyon_init())
        return false;
    gfx_flush();
    unsigned tex = vis_canyon_draw(w, h, passed);
    gfx_restore();
    passed = 0;
    if (!tex)
        return false;
    Tex t = {tex, w, h};
    float fade = look->fade;
    glViewport(0, 0, w, h);
    gfx_tex_uv(&t, 0, 0, w, h, (float[4]){0, 1, 1, 0}, (Color){fade, fade, fade, look->alpha});
    gfx_flush();
    return true;
}

static bool draw_earth(int w, int h, const WaveLook *look)
{
    if (!gfx_desktop() || vis_earth_failed())
        return false;
    if (!vis_earth_ready() && !vis_earth_init())
        return false;
    gfx_flush();
    unsigned tex = vis_earth_draw(w, h, passed);
    gfx_restore();
    passed = 0;
    if (!tex)
        return false;
    Tex t = {tex, w, h};
    float fade = look->fade;
    glViewport(0, 0, w, h);
    gfx_tex_uv(&t, 0, 0, w, h, (float[4]){0, 1, 1, 0}, (Color){fade, fade, fade, look->alpha});
    gfx_flush();
    return true;
}

void wave_draw(int w, int h, double time, const WaveLook *look)
{
    if (look->earth && draw_earth(w, h, look))
        return;
    if (look->canyon && draw_canyon(w, h, look))
        return;
    vis_canyon_audio_active(false);
    if (look->picture) {
        draw_picture(w, h, look);
        return;
    }
    if (kind == UNTRIED) /* there was a picture until now */
        wave_prepare(look, false);
    if (!wave_ready()) {
        gfx_rect(0, 0, w, h, BLACK(look->alpha));
        return;
    }
    if (kind == ORIGINAL && !draw_scene(w, h, look))
        simple();
    if (kind == SIMPLE)
        ribbon_draw(h, time, look);
}

Color wave_month_colour(int month)
{
    static const float m[12][3] = MONTH_COLOURS;
    month = ((month % 12) + 12) % 12;
    return (Color){m[month][0], m[month][1], m[month][2], 1};
}

float wave_day_level(int hour, int minute)
{
    float day = (hour + minute / 60.0f) / 24.0f;
    float k = 0.5f - 0.5f * cosf(day * 2 * (float)M_PI);
    return M.NIGHT_LEVEL + (M.NOON_LEVEL - M.NIGHT_LEVEL) * k;
}

float wave_night_mix(float h)
{
    /* Hours measured in the background preset; the ramp is linear here. */
    float m;
    if (h < M.NIGHT2DAY_END)
        m = 1 - (h - M.NIGHT2DAY_BEGIN) / (M.NIGHT2DAY_END - M.NIGHT2DAY_BEGIN);
    else if (h < M.DAY2NIGHT_BEGIN)
        m = 0;
    else
        m = (h - M.DAY2NIGHT_BEGIN) / (M.DAY2NIGHT_END - M.DAY2NIGHT_BEGIN);
    return m < 0 ? 0 : m > 1 ? 1 : m;
}
