/* The clock is virtual: every frame is 1/60 s. Before each script word the
 * main loop runs until subprocesses and loading are finished, so results do
 * not depend on the speed of the machine. Script words, separated by commas:
 *   up down left right enter back menu pageup pagedown   a key press
 *   waitN      N milliseconds          shot[:NAME]       write NAME.png now
 *   app:TITLE  an app opened           noapp             it closed
 *   toggle     Super / Guide button    nosync            stop waiting for loads
 *   click:X:Y  mouse click             notify:TEXT       on-screen message
 *   square start space   the other buttons               type:TEXT  typed on a keyboard
 *   sleep:N    N milliseconds of real time, for programs that run on
 *   state      print what is in front and where the cursor is
 *   perf:N     time N frames          bare             only the background */
#include "app.h"
#include "gfx.h"
#include "offscreen.h"
#include "notify.h"
#include "images.h"
#include "scene.h"
#include "pages_state.h"
#include "ui_state.h"
#include "util.h"
#include <EGL/egl.h>
#ifndef __APPLE__
#include <EGL/eglext.h>
#endif
#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const OffscreenOptions *O;
static double t;
static bool sync_on = true, bare;

#ifdef __APPLE__
static bool egl_start(void) { return gfx_offscreen(O->w, O->h); }
#else
/* The first graphics card that works, for drivers without the platform below. */
static EGLDisplay device_display(void)
{
    PFNEGLGETPLATFORMDISPLAYEXTPROC get =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    PFNEGLQUERYDEVICESEXTPROC query = (PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
    EGLDeviceEXT dev[8];
    EGLint n = 0;
    if (!get || !query || !query(8, dev, &n))
        return EGL_NO_DISPLAY;
    for (int i = 0; i < n; i++) {
        EGLDisplay d = get(EGL_PLATFORM_DEVICE_EXT, dev[i], NULL);
        if (d && eglInitialize(d, NULL, NULL))
            return d;
    }
    return EGL_NO_DISPLAY;
}

static bool egl_start(void)
{
    PFNEGLGETPLATFORMDISPLAYEXTPROC get =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay d = get ? get(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL) : EGL_NO_DISPLAY;
    if (!d || !eglInitialize(d, NULL, NULL)) {
        d = device_display();
        if (!d)
            return false;
    }
    EGLConfig conf;
    EGLContext c = gfx_context(d, EGL_PBUFFER_BIT, &conf);
    const EGLint size[] = {EGL_WIDTH, O->w, EGL_HEIGHT, O->h, EGL_NONE};
    EGLSurface s = c != EGL_NO_CONTEXT ? eglCreatePbufferSurface(d, conf, size) : EGL_NO_SURFACE;
    return c != EGL_NO_CONTEXT && eglMakeCurrent(d, s, s, c);
}
#endif

static bool quick, wanted; /* quick: only pictures are drawn, for slow machines */

static void pump(void)
{
    gint64 until = g_get_monotonic_time() + 8 * G_USEC_PER_SEC;
    do {
        while (g_main_context_iteration(NULL, FALSE))
            ;
        if (!sync_on || (!jobs_pending() && !procs_pending()))
            break;
        g_usleep(1000);
    } while (g_get_monotonic_time() < until);
}

static void frame(void)
{
    t += 1 / 60.0;
    scene_step(t);
    if (quick && !wanted)
        return;
    if (scene_visible()) {
        scene_draw(O->w, O->h, !bare);
    } else {
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glFlush();
    for (GLenum e; (e = glGetError()) != GL_NO_ERROR;)
        g_printerr("GL error 0x%x at %.2f s\n", e, t);
}

static void run_ms(int ms)
{
    for (int i = 0; i < MAX(1, ms * 60 / 1000); i++) {
        while (g_main_context_iteration(NULL, FALSE))
            ;
        frame();
    }
}

/* What an app behind the overlay might look like. */
static void fake_app(cairo_t *cr)
{
    cairo_set_source_rgb(cr, 0.93, 0.93, 0.90);
    cairo_paint(cr);
    for (int i = 0; i < 12; i++) {
        cairo_set_source_rgb(cr, i % 3 == 0, 0.3 + (i % 4) * 0.2, i % 2);
        cairo_rectangle(cr, O->w * (i % 4) / 4.0 + 20, O->h * (i / 4) / 3.0 + 20, O->w / 5.0, O->h / 5.0);
        cairo_fill(cr);
    }
}

static void shot(const char *name)
{
    wanted = true;
    if (!sync_on)
        frame();
    if (sync_on) { /* let pictures that were asked for a moment ago appear */
        for (int i = 0; i < 3; i++) {
            pump();
            frame();
        }
    }
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, O->w, O->h);
    uint8_t *px = g_malloc((size_t)O->w * O->h * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, O->w, O->h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    uint8_t *d = cairo_image_surface_get_data(s);
    int stride = cairo_image_surface_get_stride(s);
    for (int y = 0; y < O->h; y++) {
        const uint8_t *in = px + (size_t)(O->h - 1 - y) * O->w * 4;
        uint32_t *out = (uint32_t *)(void *)(d + (size_t)y * stride);
        for (int x = 0; x < O->w; x++, in += 4)
            out[x] = (uint32_t)in[3] << 24 | in[0] << 16 | in[1] << 8 | in[2];
    }
    g_free(px);
    cairo_surface_mark_dirty(s);
    cairo_surface_t *rgb = cairo_image_surface_create(CAIRO_FORMAT_RGB24, O->w, O->h);
    cairo_t *cr = cairo_create(rgb);
    if (app.running)
        fake_app(cr);
    cairo_set_source_surface(cr, s, 0, 0);
    cairo_paint(cr);
    cairo_destroy(cr);
    char *file = g_strdup_printf("%s/%s.png", O->out, name);
    cairo_status_t st = cairo_surface_write_to_png(rgb, file);
    if (st != CAIRO_STATUS_SUCCESS)
        g_printerr("%s: %s\n", file, cairo_status_to_string(st));
    g_free(file);
    cairo_surface_destroy(rgb);
    cairo_surface_destroy(s);
    wanted = false;
}

static void perf(int n)
{
    glFinish();
    gint64 cpu = 0, from = g_get_monotonic_time();
    for (int i = 0; i < n; i++) {
        gint64 a = g_get_monotonic_time();
        frame();
        cpu += g_get_monotonic_time() - a;
    }
    glFinish();
    printf("perf (%s): %d frames, %.2f ms a frame, %.2f ms of it on the CPU\n", glGetString(GL_RENDERER), n,
           (g_get_monotonic_time() - from) / 1000.0 / n, cpu / 1000.0 / n);
}

/* One line, for tests: "state column=... item=..." and what lies over it. */
static void state(void)
{
    const Item *it = ui_selected();
    GString *s = g_string_new("state");
    g_string_append_printf(s, " column=%s item=%s", ui_level()->key, it ? it->title : "");
    if (it && it->sub)
        g_string_append_printf(s, " (%s)", it->sub);
    if (ui.panel.open && !ui.panel.slider) {
        const PanelEntry *e = ui.panel.entries->pdata[ui.panel.sel];
        g_string_append_printf(s, " panel=%s of", e->label);
        for (unsigned i = 0; i < ui.panel.entries->len; i++)
            g_string_append_printf(s, "%s%s", i ? "|" : " ", ((PanelEntry *)ui.panel.entries->pdata[i])->label);
    }
    if (page.open && page.kind == PAGE_SELECT) {
        const SelectRow *r = page.rows->pdata[page.sel];
        g_string_append_printf(s, " list=%s row=%s marked=%d/%u button=%d", page.title, r->name, select_marked(),
                               page.rows->len, page.button);
    } else if (page.open && page.kind == PAGE_CHOICE) {
        const SelectRow *r = page.rows->len ? page.rows->pdata[page.sel] : NULL;
        g_string_append_printf(s, " choice=%s row=%s/%s/%s of %u", page.question, r ? r->name : "", r && r->info ? r->info : "",
                               r && r->note ? r->note : "", page.rows->len);
    } else if (page.open && page.kind == PAGE_TEXT) {
        g_string_append_printf(s, " text=%s", page.text->str);
    } else if (page.open) {
        g_string_append_printf(s, " progress=%.2f %s", page.part, page.status ? page.status : "");
    }
    if (ui.dlg.open)
        g_string_append_printf(s, " dialog=%s", ui.dlg.body ? ui.dlg.body : ui.dlg.title);
    if (notify_text())
        g_string_append_printf(s, " message=%s", notify_text());
    g_strdelimit(s->str, "\n", '/');
    puts(s->str);
    fflush(stdout);
    g_string_free(s, TRUE);
}

static void word(const char *w)
{
    static const struct { const char *name; Button b; } keys[] = {
        {"up", B_UP}, {"down", B_DOWN}, {"left", B_LEFT}, {"right", B_RIGHT}, {"enter", B_CROSS},
        {"back", B_CIRCLE}, {"menu", B_TRIANGLE}, {"pageup", B_PAGE_UP}, {"pagedown", B_PAGE_DOWN},
        {"square", B_SQUARE}, {"start", B_START}, {"space", B_SPACE}};
    for (unsigned i = 0; i < G_N_ELEMENTS(keys); i++)
        if (!strcmp(w, keys[i].name)) {
            scene_button(keys[i].b, false);
            run_ms(100);
            return;
        }
    if (g_str_has_prefix(w, "wait"))
        run_ms(atoi(w + 4));
    else if (g_str_has_prefix(w, "shot"))
        shot(w[4] == ':' ? w + 5 : "shot");
    else if (g_str_has_prefix(w, "app:"))
        app_state_changed(app.running + 1, "test", w + 4, "");
    else if (!strcmp(w, "noapp"))
        app_state_changed(0, "", "", "");
    else if (!strcmp(w, "toggle"))
        app_menu_toggle();
    else if (!strcmp(w, "state"))
        state();
    else if (!strcmp(w, "nosync"))
        sync_on = false;
    else if (!strcmp(w, "quick"))
        quick = true;
    else if (!strcmp(w, "bare"))
        bare = true;
    else if (g_str_has_prefix(w, "notify:"))
        notify("caution", w + 7);
    else if (g_str_has_prefix(w, "type:"))
        scene_type(EDIT_TEXT, w + 5, false);
    else if (g_str_has_prefix(w, "sleep:")) {
        gint64 until = g_get_monotonic_time() + atoi(w + 6) * 1000LL;
        while (g_get_monotonic_time() < until) {
            run_ms(16);
            g_usleep(10000);
        }
    } else if (g_str_has_prefix(w, "perf:"))
        perf(MAX(1, atoi(w + 5)));
    else if (g_str_has_prefix(w, "click:")) {
        int x = 0, y = 0;
        sscanf(w + 6, "%d:%d", &x, &y);
        ui_click(x, y, 0);
        run_ms(100);
    } else {
        g_printerr("script: unknown word \"%s\"\n", w);
    }
}

int offscreen_run(const OffscreenOptions *o)
{
    O = o;
    if (!egl_start()) {
        g_printerr("no offscreen EGL display\n");
        return 1;
    }
    g_mkdir_with_parents(o->out, 0755);
    app.have_manager = true;
    app.hints = HINT_SONY;
    if (!scene_init(o->boot))
        return 1;
    pump();
    frame();
    char **words = g_strsplit(o->script ? o->script : "wait2500", ",", -1);
    for (char **w = words; *w; w++) {
        pump();
        if (**w)
            word(*w);
    }
    g_strfreev(words);
    for (int i = 0; i < o->frames; i++) {
        char name[32];
        g_snprintf(name, sizeof name, "frame-%04d", i);
        frame();
        shot(name);
    }
    GLenum err = glGetError();
    if (err)
        g_printerr("GL error 0x%x\n", err);
    return err != 0;
}
