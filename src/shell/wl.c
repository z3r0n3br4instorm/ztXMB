#include "wl.h"
#include "app.h"
#include "boot.h"
#include "gamepad.h"
#include "notify.h"
#include "pages.h"
#include "scene.h"
#include "ui_state.h"
#include "util.h"
#include "wave.h"
#include "shell-wlr-layer-shell-unstable-v1-client.h"
#include "shell-zrn-xmb-v1-client.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <errno.h>
#include <glib-unix.h>
#include <linux/input-event-codes.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-cursor.h>
#include <wayland-egl.h>
#include <xkbcommon/xkbcommon.h>

typedef struct {
    struct wl_output *output;
    uint32_t global;
    char *name;
    int scale;
    struct wl_surface *surface;
    struct zwlr_layer_surface_v1 *layer;
    struct wl_egl_window *window;
    struct wl_callback *frame;
    EGLSurface egl;
    int w, h;                /* logical size */
    int set_layer, set_kbd;  /* last values sent, -1 = none */
    bool set_opaque;
    bool set_passthrough;
} Out;

static struct {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct wl_seat *seat;
    struct wl_keyboard *keyboard;
    struct wl_pointer *pointer;
    struct zwlr_layer_shell_v1 *shell;
    uint32_t shell_version, manager_name;
    struct zrn_xmb_manager_v1 *manager;
    EGLDisplay egl;
    EGLContext ctx;
    EGLConfig conf;
    GPtrArray *outs;         /* Out*; the first one carries the menu */
    char *wish;              /* config: name of the output for the menu */
    bool ready, started, boot, was_overlay, kbd_focus;
    int rc;
    GMainLoop *loop;

    struct xkb_context *xkb;
    struct xkb_keymap *keymap;
    struct xkb_state *state;
    int rate;
    unsigned repeat;
    uint32_t repeat_key;
    struct wl_callback *repeat_ask; /* the compositor has nothing older for us */

    GPtrArray *secondaries; /* char*; refreshed by get_secondaries */
    GPtrArray *apps;        /* AppEntry*; last get_apps answer */
    GPtrArray *apps_build;  /* AppEntry*; being built by mgr_app_info */
    char *primary;          /* cached from get_primary */
    struct wl_cursor_theme *cursors;
    struct wl_surface *cursor;
    uint32_t enter_serial;
    unsigned cursor_timer;
    bool cursor_shown;
    double x, y;
    Out *under;
    /* one display query at a time */
    GPtrArray *disp_pending;
    DisplayDone disp_done;
    void *disp_user;
    int wheel;               /* 1/120 notches */
    double scroll;
    bool discrete;
} C;

static void draw(Out *o);

/* ---- layer, keyboard, opacity ----------------------------------------- */

static bool menu_out(const Out *o) { return C.outs->len && C.outs->pdata[0] == o; }

/* Double-buffered state: takes effect with the next commit. */
static bool apply_state(Out *o)
{
    bool main = menu_out(o), changed = false;
    bool leaving = app.mode == MODE_HIDDEN && C.was_overlay && ui.visible.x > 0.004f;
    bool over = main && (app.mode == MODE_OVERLAY || leaving || (app.mode == MODE_HIDDEN && notify_active()));
    int layer = over ? ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY : ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND;
    int kbd = !main || app.mode == MODE_HIDDEN ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE
            : app.have_manager ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE
            /* On other compositors apps must be able to take the keyboard. */
            : C.shell_version >= 4 ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND
                                   : ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE;
    if (o->set_layer != layer && (o->set_layer >= 0 ? C.shell_version >= 2 : true)) {
        if (o->set_layer >= 0)
            zwlr_layer_surface_v1_set_layer(o->layer, layer);
        o->set_layer = layer;
        changed = true;
    }
    if (o->set_kbd != kbd) {
        zwlr_layer_surface_v1_set_keyboard_interactivity(o->layer, kbd);
        o->set_kbd = kbd;
        changed = true;
    }
    bool opaque = app.mode == MODE_HOME;
    if (o->set_opaque != opaque) {
        struct wl_region *r = NULL;
        if (opaque) {
            r = wl_compositor_create_region(C.compositor);
            wl_region_add(r, 0, 0, INT32_MAX, INT32_MAX);
        }
        wl_surface_set_opaque_region(o->surface, r);
        if (r)
            wl_region_destroy(r);
        o->set_opaque = opaque;
        changed = true;
    }
    bool passthrough = app.mode == MODE_HIDDEN;
    if (o->set_passthrough != passthrough) {
        struct wl_region *r = passthrough ? wl_compositor_create_region(C.compositor) : NULL;
        wl_surface_set_input_region(o->surface, r);
        if (r)
            wl_region_destroy(r);
        o->set_passthrough = passthrough;
        changed = true;
    }
    return changed;
}

/* ---- frames ----------------------------------------------------------- */

static void frame_done(void *data, struct wl_callback *cb, uint32_t time)
{
    (void)time;
    Out *o = data;
    wl_callback_destroy(cb);
    o->frame = NULL;
    draw(o);
}

static const struct wl_callback_listener frame_listener = {frame_done};

static void draw(Out *o)
{
    if (!o->window)
        return;
    double now = g_get_monotonic_time() / 1e6;
    bool main = menu_out(o);
    if (main)
        scene_step(now);
    /* Behind an app: stop. No callback is asked for, so nothing runs until
     * wake() is called. Secondary outputs only show the background. */
    bool show = main ? scene_visible() : app.mode != MODE_HIDDEN;
    if (!show) {
        if (apply_state(o))
            wl_surface_commit(o->surface);
        return;
    }
    apply_state(o);
    if (!eglMakeCurrent(C.egl, o->egl, o->egl, C.ctx))
        return;
    scene_draw(o->w * o->scale, o->h * o->scale, main);
    o->frame = wl_surface_frame(o->surface);
    wl_callback_add_listener(o->frame, &frame_listener, o);
    eglSwapBuffers(C.egl, o->egl);
}

/* Draw now, also when the last callback never came (hidden surfaces). */
static void wake(void)
{
    if (!C.outs)
        return;
    for (unsigned i = 0; i < C.outs->len; i++) {
        Out *o = C.outs->pdata[i];
        if (o->frame)
            wl_callback_destroy(o->frame);
        o->frame = NULL;
        draw(o);
    }
}

static gboolean wake_idle(void *unused)
{
    (void)unused;
    wake();
    return G_SOURCE_REMOVE;
}

/* From callbacks deep inside the UI: not in the middle of drawing. */
static void wake_soon(void) { g_idle_add_full(G_PRIORITY_DEFAULT, wake_idle, NULL, NULL); }

static void on_mode(Mode mode)
{
    if (mode == MODE_OVERLAY)
        C.was_overlay = true;
    else if (mode == MODE_HOME)
        C.was_overlay = false;
    wake_soon();
    if (mode == MODE_HIDDEN && C.manager)
        zrn_xmb_manager_v1_focus_app(C.manager);
}

/* egl_start() makes the context current without a surface. A context that is
 * first used that way draws the default framebuffer into GL_NONE. Mesa changes
 * that to the back buffer when a window comes, NVIDIA's driver does not, and
 * then every frame stays black without any error. */
static void draw_to_window(void)
{
    static const GLenum back = GL_BACK;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (gfx_desktop()) {
        void (*draw_buffer)(GLenum) = (void (*)(GLenum))eglGetProcAddress("glDrawBuffer");
        void (*read_buffer)(GLenum) = (void (*)(GLenum))eglGetProcAddress("glReadBuffer");
        if (draw_buffer)
            draw_buffer(GL_BACK);
        if (read_buffer)
            read_buffer(GL_BACK);
    } else if (strncmp((const char *)glGetString(GL_VERSION), "OpenGL ES 2", 11)) {
        void (*draw_buffers)(GLsizei, const GLenum *) =
            (void (*)(GLsizei, const GLenum *))eglGetProcAddress("glDrawBuffers");
        if (draw_buffers)
            draw_buffers(1, &back);
    }
}

/* ---- surfaces --------------------------------------------------------- */

static void out_unsurface(Out *o)
{
    if (o->frame)
        wl_callback_destroy(o->frame);
    o->frame = NULL;
    if (o->egl != EGL_NO_SURFACE) {
        /* Stay current without a surface: textures survive, and for a moment
         * there may be no output at all. */
        eglMakeCurrent(C.egl, EGL_NO_SURFACE, EGL_NO_SURFACE, C.ctx);
        eglDestroySurface(C.egl, o->egl);
    }
    o->egl = EGL_NO_SURFACE;
    if (o->window)
        wl_egl_window_destroy(o->window);
    o->window = NULL;
    if (o->layer)
        zwlr_layer_surface_v1_destroy(o->layer);
    o->layer = NULL;
    if (o->surface)
        wl_surface_destroy(o->surface);
    o->surface = NULL;
    if (C.under == o)
        C.under = NULL;
}

static void layer_configure(void *data, struct zwlr_layer_surface_v1 *l, uint32_t serial, uint32_t w, uint32_t h)
{
    Out *o = data;
    zwlr_layer_surface_v1_ack_configure(l, serial);
    if (!w || !h)
        return;
    bool same = o->window && o->w == (int)w && o->h == (int)h;
    o->w = w;
    o->h = h;
    if (same) {
        wl_surface_commit(o->surface);
        return;
    }
    wl_surface_set_buffer_scale(o->surface, o->scale);
    if (o->window) {
        wl_egl_window_resize(o->window, w * o->scale, h * o->scale, 0, 0);
    } else {
        o->window = wl_egl_window_create(o->surface, w * o->scale, h * o->scale);
        o->egl = eglCreateWindowSurface(C.egl, C.conf, (EGLNativeWindowType)o->window, NULL);
        if (o->egl == EGL_NO_SURFACE || !eglMakeCurrent(C.egl, o->egl, o->egl, C.ctx)) {
            g_printerr("cannot create an EGL surface: 0x%x\n", eglGetError());
            out_unsurface(o);
            return;
        }
        draw_to_window();
        eglSwapInterval(C.egl, 0); /* frame callbacks do the pacing */
    }
    if (o->frame)
        wl_callback_destroy(o->frame);
    o->frame = NULL;
    if (menu_out(o)) /* it is new, or has another mode */
        boot_display(o->name);
    draw(o);
}

static void out_surface(Out *o);

static gboolean surface_again(void *data)
{
    for (unsigned i = 0; i < C.outs->len; i++)
        if (C.outs->pdata[i] == data && !((Out *)data)->surface)
            out_surface(data);
    return G_SOURCE_REMOVE;
}

static void layer_closed(void *data, struct zwlr_layer_surface_v1 *l)
{
    (void)l;
    out_unsurface(data);
    /* Usually the output is going away; if it is not, come back. */
    g_timeout_add(500, surface_again, data);
}

static const struct zwlr_layer_surface_v1_listener layer_listener = {layer_configure, layer_closed};

static void out_surface(Out *o)
{
    if (o->surface || !C.ready)
        return;
    o->set_layer = o->set_kbd = -1;
    o->set_opaque = false;
    o->set_passthrough = false;
    o->surface = wl_compositor_create_surface(C.compositor);
    bool over = menu_out(o) && app.mode == MODE_OVERLAY;
    o->layer = zwlr_layer_shell_v1_get_layer_surface(C.shell, o->surface, o->output,
        over ? ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY : ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND, "zrn-xmb");
    zwlr_layer_surface_v1_add_listener(o->layer, &layer_listener, o);
    zwlr_layer_surface_v1_set_anchor(o->layer, ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(o->layer, -1);
    apply_state(o);
    wl_surface_commit(o->surface);
}

/* The menu belongs on the wished output, else on the first one. */
static void order_outputs(void)
{
    Out *old = C.outs->len ? C.outs->pdata[0] : NULL;
    for (unsigned i = 1; i < C.outs->len && *C.wish; i++) {
        Out *o = C.outs->pdata[i];
        if (!g_strcmp0(o->name, C.wish)) {
            g_ptr_array_steal_index(C.outs, i);
            g_ptr_array_insert(C.outs, 0, o);
        }
    }
    if (C.outs->len && C.outs->pdata[0] != old) {
        boot_display(((Out *)C.outs->pdata[0])->name);
        wake_soon();
    }
}

static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph,
                            int32_t sub, const char *make, const char *model, int32_t tr)
{ (void)d, (void)o, (void)x, (void)y, (void)pw, (void)ph, (void)sub, (void)make, (void)model, (void)tr; }
static void output_mode(void *d, struct wl_output *o, uint32_t f, int32_t w, int32_t h, int32_t r)
{ (void)d, (void)o, (void)f, (void)w, (void)h, (void)r; }
static void output_description(void *d, struct wl_output *o, const char *t) { (void)d, (void)o, (void)t; }

static void output_scale(void *data, struct wl_output *w, int32_t scale)
{
    (void)w;
    Out *o = data;
    if (o->scale == scale)
        return;
    o->scale = MAX(1, scale);
    if (o->window) {
        wl_egl_window_resize(o->window, o->w * o->scale, o->h * o->scale, 0, 0);
        wl_surface_set_buffer_scale(o->surface, o->scale);
    }
}

static void output_name(void *data, struct wl_output *w, const char *name)
{
    (void)w;
    Out *o = data;
    g_free(o->name);
    o->name = g_strdup(name);
}

static void output_done(void *data, struct wl_output *w)
{
    (void)w;
    order_outputs();
    out_surface(data);
}

static const struct wl_output_listener output_listener = {
    output_geometry, output_mode, output_done, output_scale, output_name, output_description};

static void out_free(Out *o)
{
    out_unsurface(o);
    if (wl_output_get_version(o->output) >= 3)
        wl_output_release(o->output);
    else
        wl_output_destroy(o->output);
    g_free(o->name);
    g_free(o);
}

/* ---- keyboard --------------------------------------------------------- */

static Button button_of(xkb_keysym_t k)
{
    switch (k) {
    case XKB_KEY_Up: case XKB_KEY_KP_Up: return B_UP;
    case XKB_KEY_Down: case XKB_KEY_KP_Down: return B_DOWN;
    case XKB_KEY_Left: case XKB_KEY_KP_Left: return B_LEFT;
    case XKB_KEY_Right: case XKB_KEY_KP_Right: return B_RIGHT;
    case XKB_KEY_Return: case XKB_KEY_KP_Enter: return B_CROSS;
    case XKB_KEY_space: return B_SPACE;
    case XKB_KEY_Escape: case XKB_KEY_BackSpace: case XKB_KEY_XF86Back: return B_CIRCLE;
    case XKB_KEY_Menu: case XKB_KEY_Tab: return B_TRIANGLE;
    case XKB_KEY_Prior: return B_PAGE_UP;
    case XKB_KEY_Next: return B_PAGE_DOWN;
    default: return B_NONE;
    }
}

/* A key goes to the text entry or, as a button, to the menu. False: no use. */
static bool key_send(uint32_t key, bool repeat)
{
    xkb_keysym_t k = xkb_state_key_get_one_sym(C.state, key + 8);
    if (app.hints != HINT_KEYS) {
        app.hints = HINT_KEYS; /* physical keyboard touched: auto-hide OSK */
        wake_soon();
    }
    Button b = button_of(k);
    if (!scene_typing()) {
        if (!repeat && (k == XKB_KEY_slash || k == XKB_KEY_XF86Search ||
                        ((xkb_state_mod_name_is_active(C.state, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0) &&
                         (k == XKB_KEY_f || k == XKB_KEY_F || k == XKB_KEY_k || k == XKB_KEY_K)))) {
            if (app.mode != MODE_HIDDEN) {
                search_show();
                wake_soon();
                return true;
            }
        }
        if (b != B_NONE)
            scene_button(b, repeat);
        return b != B_NONE;
    }
    static const struct { xkb_keysym_t sym; EditKey edit; } edits[] = {
        {XKB_KEY_Return, EDIT_OK}, {XKB_KEY_KP_Enter, EDIT_OK}, {XKB_KEY_Escape, EDIT_CANCEL},
        {XKB_KEY_BackSpace, EDIT_BACKSPACE}, {XKB_KEY_Delete, EDIT_DELETE}, {XKB_KEY_Left, EDIT_LEFT},
        {XKB_KEY_Right, EDIT_RIGHT}, {XKB_KEY_Home, EDIT_HOME}, {XKB_KEY_End, EDIT_END}};
    for (unsigned i = 0; i < G_N_ELEMENTS(edits); i++)
        if (edits[i].sym == k) {
            scene_type(edits[i].edit, NULL, repeat);
            return true;
        }
    char text[32];
    if (xkb_state_key_get_utf8(C.state, key + 8, text, sizeof text) <= 0)
        return false;
    scene_type(EDIT_TEXT, text, repeat);
    return true;
}

static void repeat_stop(void)
{
    if (C.repeat)
        g_source_remove(C.repeat);
    C.repeat = 0;
    if (C.repeat_ask)
        wl_callback_destroy(C.repeat_ask);
    C.repeat_ask = NULL;
}

/* The pace is the XMB's; the compositor's setting only switches it off. */
static gboolean repeat_fire(void *unused)
{
    (void)unused;
    C.repeat = 0;
    if (!C.state)
        return G_SOURCE_REMOVE;
    C.repeat = g_timeout_add(ui_repeat_ms(), repeat_fire, NULL);
    key_send(C.repeat_key, true);
    return G_SOURCE_REMOVE;
}

/* A compositor that draws slowly passes the release on late. Its answer comes
 * after that release, which then has stopped this. */
static void repeat_answer(void *d, struct wl_callback *cb, uint32_t data)
{
    (void)d, (void)data;
    wl_callback_destroy(cb);
    C.repeat_ask = NULL;
    C.repeat = g_timeout_add(0, repeat_fire, NULL); /* after what came with it */
}

static gboolean repeat_first(void *unused)
{
    (void)unused;
    static const struct wl_callback_listener listener = {repeat_answer};
    C.repeat = 0;
    C.repeat_ask = wl_display_sync(C.display);
    wl_callback_add_listener(C.repeat_ask, &listener, NULL);
    return G_SOURCE_REMOVE;
}

static void kb_keymap(void *d, struct wl_keyboard *k, uint32_t format, int32_t fd, uint32_t size)
{
    (void)d, (void)k;
    char *text = format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1
               ? mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
    close(fd);
    if (text == MAP_FAILED)
        return;
    struct xkb_keymap *map = xkb_keymap_new_from_buffer(C.xkb, text, strnlen(text, size),
                                                        XKB_KEYMAP_FORMAT_TEXT_V1, 0);
    munmap(text, size);
    if (!map)
        return;
    xkb_state_unref(C.state);
    xkb_keymap_unref(C.keymap);
    C.keymap = map;
    C.state = xkb_state_new(map);
}

static void focus_changed(bool on)
{
    C.kbd_focus = on;
    if (!on)
        repeat_stop();
    /* Without the manager the keyboard focus tells whether an app is used. */
    if (!app.have_manager)
        gamepad_set_active(on, false);
}

static void kb_enter(void *d, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s, struct wl_array *keys)
{
    (void)d, (void)k, (void)serial, (void)s, (void)keys;
    focus_changed(true);
}

static void kb_leave(void *d, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s)
{
    (void)d, (void)k, (void)serial, (void)s;
    focus_changed(false);
}

static void kb_key(void *d, struct wl_keyboard *k, uint32_t serial, uint32_t time, uint32_t key, uint32_t st)
{
    (void)d, (void)k, (void)serial, (void)time;
    if (!C.state)
        return;
    if (st == WL_KEYBOARD_KEY_STATE_RELEASED) {
        if (key == C.repeat_key)
            repeat_stop();
        return;
    }
    if (st != WL_KEYBOARD_KEY_STATE_PRESSED)
        return;
    repeat_stop();
    app.hints = HINT_KEYS;
    if (!key_send(key, false))
        return;
    if (C.rate > 0 && xkb_keymap_key_repeats(C.keymap, key + 8)) {
        C.repeat_key = key;
        C.repeat = g_timeout_add((unsigned)M.KEY_DELAY_MS, repeat_first, NULL);
    }
}

static void kb_mods(void *d, struct wl_keyboard *k, uint32_t serial, uint32_t dep, uint32_t lat, uint32_t lock,
                    uint32_t group)
{
    (void)d, (void)k, (void)serial;
    if (C.state)
        xkb_state_update_mask(C.state, dep, lat, lock, 0, 0, group);
}

static void kb_repeat(void *d, struct wl_keyboard *k, int32_t rate, int32_t delay)
{
    (void)d, (void)k;
    (void)delay;
    C.rate = rate;
}

static const struct wl_keyboard_listener kb_listener = {kb_keymap, kb_enter, kb_leave, kb_key, kb_mods, kb_repeat};

/* ---- pointer ---------------------------------------------------------- */

static gboolean cursor_hide(void *unused)
{
    (void)unused;
    C.cursor_timer = 0;
    C.cursor_shown = false;
    if (C.pointer)
        wl_pointer_set_cursor(C.pointer, C.enter_serial, NULL, 0, 0);
    return G_SOURCE_REMOVE;
}

static void cursor_show(void)
{
    if (C.cursor_timer)
        g_source_remove(C.cursor_timer);
    C.cursor_timer = g_timeout_add(3000, cursor_hide, NULL);
    if (C.cursor_shown || !C.shm)
        return;
    if (!C.cursors) {
        const char *size = g_getenv("XCURSOR_SIZE");
        C.cursors = wl_cursor_theme_load(g_getenv("XCURSOR_THEME"), size ? CLAMP(atoi(size), 16, 128) : 24, C.shm);
        C.cursor = wl_compositor_create_surface(C.compositor);
    }
    struct wl_cursor *c = C.cursors ? wl_cursor_theme_get_cursor(C.cursors, "left_ptr") : NULL;
    if (!c)
        return;
    struct wl_cursor_image *im = c->images[0];
    wl_surface_attach(C.cursor, wl_cursor_image_get_buffer(im), 0, 0);
    wl_surface_damage(C.cursor, 0, 0, im->width, im->height);
    wl_surface_commit(C.cursor);
    wl_pointer_set_cursor(C.pointer, C.enter_serial, C.cursor, im->hotspot_x, im->hotspot_y);
    C.cursor_shown = true;
}

static void pt_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x, wl_fixed_t y)
{
    (void)d, (void)p;
    C.enter_serial = serial;
    C.x = wl_fixed_to_double(x);
    C.y = wl_fixed_to_double(y);
    C.under = NULL;
    for (unsigned i = 0; i < C.outs->len; i++)
        if (((Out *)C.outs->pdata[i])->surface == s)
            C.under = C.outs->pdata[i];
    C.cursor_shown = false;
    cursor_hide(NULL); /* shown at the first real movement */
}

static void pt_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s)
{
    (void)d, (void)p, (void)serial, (void)s;
    C.under = NULL;
}

static void pt_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y)
{
    (void)d, (void)p, (void)t;
    C.x = wl_fixed_to_double(x);
    C.y = wl_fixed_to_double(y);
    cursor_show();
}

static void pt_button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t, uint32_t b, uint32_t st)
{
    (void)d, (void)p, (void)serial, (void)t;
    if (st != WL_POINTER_BUTTON_STATE_PRESSED || !C.under)
        return;
    if (boot_locked())
        return;
    cursor_show();
    int n = b == BTN_LEFT ? 0 : b == BTN_RIGHT ? 1 : b == BTN_SIDE || b == BTN_BACK ? 2 : -1;
    if (n >= 0 && menu_out(C.under))
        ui_click(C.x * C.under->scale, C.y * C.under->scale, n);
}

static void pt_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t v)
{
    (void)d, (void)p, (void)t;
    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL)
        C.scroll += wl_fixed_to_double(v);
}

static void pt_discrete(void *d, struct wl_pointer *p, uint32_t axis, int32_t n)
{
    (void)d, (void)p;
    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL)
        C.wheel += n * 120, C.discrete = true;
}

static void pt_value120(void *d, struct wl_pointer *p, uint32_t axis, int32_t v)
{
    (void)d, (void)p;
    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL)
        C.wheel += v, C.discrete = true;
}

static void pt_frame(void *d, struct wl_pointer *p)
{
    (void)d, (void)p;
    int steps;
    if (C.discrete) {
        steps = C.wheel / 120;
        C.wheel -= steps * 120;
        C.scroll = 0;
    } else { /* touchpad: about 15 units for a line */
        steps = (int)(C.scroll / 15);
        C.scroll -= steps * 15;
    }
    C.discrete = false;
    if (steps && !boot_locked())
        ui_wheel(steps);
}

static void pt_source(void *d, struct wl_pointer *p, uint32_t s) { (void)d, (void)p, (void)s; }
static void pt_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t a)
{
    (void)d, (void)p, (void)t, (void)a;
    C.scroll = 0;
}
static void pt_direction(void *d, struct wl_pointer *p, uint32_t a, uint32_t r) { (void)d, (void)p, (void)a, (void)r; }

static const struct wl_pointer_listener pt_listener = {
    .enter = pt_enter, .leave = pt_leave, .motion = pt_motion, .button = pt_button, .axis = pt_axis,
    .frame = pt_frame, .axis_source = pt_source, .axis_stop = pt_stop, .axis_discrete = pt_discrete,
    .axis_value120 = pt_value120, .axis_relative_direction = pt_direction};

static void seat_caps(void *d, struct wl_seat *seat, uint32_t caps)
{
    (void)d;
    bool kb = caps & WL_SEAT_CAPABILITY_KEYBOARD, pt = caps & WL_SEAT_CAPABILITY_POINTER;
    if (kb && !C.keyboard) {
        C.keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(C.keyboard, &kb_listener, NULL);
    } else if (!kb && C.keyboard) {
        wl_keyboard_destroy(C.keyboard);
        C.keyboard = NULL;
        repeat_stop();
    }
    if (pt && !C.pointer) {
        C.pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(C.pointer, &pt_listener, NULL);
    } else if (!pt && C.pointer) {
        if (C.cursor_timer)
            g_source_remove(C.cursor_timer);
        C.cursor_timer = 0;
        wl_pointer_destroy(C.pointer);
        C.pointer = NULL;
    }
}

static void seat_name(void *d, struct wl_seat *s, const char *n) { (void)d, (void)s, (void)n; }
static const struct wl_seat_listener seat_listener = {seat_caps, seat_name};

/* ---- manager ---------------------------------------------------------- */

static void mgr_toggle(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    app_menu_toggle();
}

static struct { bool pending; uint32_t running; char *id, *title, *output; } early;
static bool apps_pending, apps_again;

static void request_apps(void)
{
    if (!C.manager) return;
    if (apps_pending) { apps_again = true; return; }
    apps_pending = true;
    if (C.apps_build)
        g_ptr_array_free(C.apps_build, TRUE);
    C.apps_build = NULL;
    zrn_xmb_manager_v1_get_apps(C.manager);
}

static void mgr_state(void *d, struct zrn_xmb_manager_v1 *m, uint32_t running, const char *id, const char *title, const char *output)
{
    (void)d, (void)m;
    if (C.started) {
        app_state_changed(running, id, title, output);
        /* Refresh on every state change (focus, output, map, unmap),
         * not only when the count changes: an app that opens without
         * taking focus was invisible until another app quit. */
        request_apps();
        return;
    }
    early.pending = true; /* the menu does not exist yet */
    early.running = running;
    g_free(early.id);
    g_free(early.title);
    g_free(early.output);
    early.id = g_strdup(id);
    early.title = g_strdup(title);
    early.output = g_strdup(output);
}

static void mgr_app_info(void *d, struct zrn_xmb_manager_v1 *m, uint32_t serial,
                         const char *id, const char *title, const char *output)
{
    (void)d, (void)m;
    if (!C.apps_build)
        C.apps_build = g_ptr_array_new_with_free_func((GDestroyNotify)g_free);
    for (unsigned i = 0; i < C.apps_build->len; i++)
        if (((AppEntry *)C.apps_build->pdata[i])->serial == serial)
            return; /* stale stream still answering: never duplicate */
    AppEntry *e = g_new0(AppEntry, 1);
    *e = (AppEntry){.serial = serial, .id = g_strdup(id), .title = g_strdup(title), .output = g_strdup(output)};
    g_ptr_array_add(C.apps_build, e);
}

static void mgr_apps_done(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    if (C.apps)
        g_ptr_array_free(C.apps, TRUE);
    C.apps = C.apps_build;
    C.apps_build = NULL;
    apps_pending = false;
    if (apps_again) {
        apps_again = false;
        request_apps();
    }
}

static void mgr_output_info(void *d, struct zrn_xmb_manager_v1 *m, const char *name,
                             const char *make, const char *model, int32_t w, int32_t h,
                             int32_t refresh, uint32_t rotation, const char *modes, uint32_t primary)
{
    (void)d, (void)m;
    if (!C.disp_pending) return;
    DisplayInfo *i = g_new0(DisplayInfo, 1);
    *i = (DisplayInfo){g_strdup(name), g_strdup(make), g_strdup(model), g_strdup(modes),
                       w, h, refresh, (int)rotation, primary != 0};
    g_ptr_array_add(C.disp_pending, i);
}

static void mgr_outputs_done(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    if (!C.disp_pending) return;
    GPtrArray *infos = C.disp_pending;
    DisplayDone done = C.disp_done;
    void *user = C.disp_user;
    C.disp_pending = NULL, C.disp_done = NULL, C.disp_user = NULL;
    done(infos, user);
}

static void mgr_display_changed(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    /* The primary moved: follow the shell.conf `output` the menu set. */
    g_free(C.wish);
    C.wish = config_str("output", "");
    if (C.started) {
        order_outputs();
        displays_changed();
    }
}

static void mgr_secondary(void *d, struct zrn_xmb_manager_v1 *m, const char *name)
{
    (void)d, (void)m;
    if (!C.secondaries)
        C.secondaries = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(C.secondaries, g_strdup(name));
}

static void mgr_secondaries_done(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    if (!C.secondaries)
        C.secondaries = g_ptr_array_new_with_free_func(g_free);
}

static void mgr_primary_info(void *d, struct zrn_xmb_manager_v1 *m, const char *name)
{
    (void)d, (void)m;
    g_free(C.primary);
    C.primary = g_strdup(name);
}

static void mgr_tiles_changed(void *d, struct zrn_xmb_manager_v1 *m)
{
    (void)d, (void)m;
    if (C.secondaries) {
        g_ptr_array_free(C.secondaries, TRUE);
        C.secondaries = NULL;
    }
}

static struct { void (*cb)(bool found, void *user); void *user; } focus_req;

static void mgr_focus_result(void *d, struct zrn_xmb_manager_v1 *m, uint32_t found)
{
    (void)d, (void)m;
    if (focus_req.cb) {
        void (*cb)(bool, void *) = focus_req.cb;
        void *user = focus_req.user;
        focus_req.cb = NULL;
        focus_req.user = NULL;
        cb(found != 0, user);
    }
}

static bool focus_matching_req(const char *wm_class, const char *id, void (*cb)(bool found, void *user), void *user)
{
    if (!C.manager || zrn_xmb_manager_v1_get_version(C.manager) < 3)
        return false;
    focus_req.cb = cb;
    focus_req.user = user;
    zrn_xmb_manager_v1_focus_matching(C.manager, wm_class ? wm_class : "", id ? id : "");
    return true;
}

static const struct zrn_xmb_manager_v1_listener mgr_listener =
    {mgr_toggle, mgr_state, mgr_focus_result, mgr_app_info, mgr_apps_done, mgr_output_info, mgr_outputs_done,
     mgr_secondary, mgr_secondaries_done, mgr_tiles_changed,
     mgr_primary_info, mgr_display_changed};

static void close_active(void)
{
    if (C.manager)
        zrn_xmb_manager_v1_close_active(C.manager);
}

static bool quit_session(void)
{
    if (!C.manager)
        return false;
    zrn_xmb_manager_v1_quit_session(C.manager);
    return true;
}

/* ---- registry --------------------------------------------------------- */

static void reg_global(void *d, struct wl_registry *r, uint32_t name, const char *iface, uint32_t v)
{
    (void)d;
    if (!strcmp(iface, wl_compositor_interface.name)) {
        C.compositor = wl_registry_bind(r, name, &wl_compositor_interface, MIN(v, 4));
    } else if (!strcmp(iface, wl_shm_interface.name)) {
        C.shm = wl_registry_bind(r, name, &wl_shm_interface, 1);
    } else if (!strcmp(iface, zwlr_layer_shell_v1_interface.name)) {
        C.shell_version = MIN(v, 4);
        C.shell = wl_registry_bind(r, name, &zwlr_layer_shell_v1_interface, C.shell_version);
    } else if (!strcmp(iface, zrn_xmb_manager_v1_interface.name)) {
        C.manager = wl_registry_bind(r, name, &zrn_xmb_manager_v1_interface, MIN(v, 6));
        C.manager_name = name;
        app.have_manager = true;
        zrn_xmb_manager_v1_add_listener(C.manager, &mgr_listener, NULL);
    } else if (!strcmp(iface, wl_seat_interface.name) && !C.seat) {
        C.seat = wl_registry_bind(r, name, &wl_seat_interface, MIN(v, 8));
        wl_seat_add_listener(C.seat, &seat_listener, NULL);
    } else if (!strcmp(iface, wl_output_interface.name)) {
        Out *o = g_new0(Out, 1);
        o->output = wl_registry_bind(r, name, &wl_output_interface, MIN(v, 4));
        o->global = name;
        o->scale = 1;
        o->egl = EGL_NO_SURFACE;
        g_ptr_array_add(C.outs, o);
        wl_output_add_listener(o->output, &output_listener, o);
    }
}

static void reg_remove(void *d, struct wl_registry *r, uint32_t name)
{
    (void)d, (void)r;
    for (unsigned i = 0; i < C.outs->len; i++) {
        Out *o = C.outs->pdata[i];
        if (o->global != name)
            continue;
        g_ptr_array_remove_index(C.outs, i);
        out_free(o);
        if (i == 0) /* the menu moves to another output, if there is one */
            boot_display(C.outs->len ? ((Out *)C.outs->pdata[0])->name : NULL);
        if (i == 0 && C.outs->len)
            wake_soon();
        return;
    }
}

static const struct wl_registry_listener reg_listener = {reg_global, reg_remove};

/* ---- EGL -------------------------------------------------------------- */

static bool egl_start(void)
{
    C.egl = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, C.display, NULL);
    if (!C.egl || !eglInitialize(C.egl, NULL, NULL))
        return false;
    C.ctx = gfx_context(C.egl, EGL_WINDOW_BIT, &C.conf);
    return C.ctx != EGL_NO_CONTEXT && eglMakeCurrent(C.egl, EGL_NO_SURFACE, EGL_NO_SURFACE, C.ctx);
}

/* ---- main loop: the display as a GSource ------------------------------ */

typedef struct { GSource base; void *tag; bool reading; } Source;

static void lost(void)
{
    C.rc = 1;
    g_main_loop_quit(C.loop);
}

static gboolean src_prepare(GSource *g, int *timeout)
{
    Source *s = (Source *)g;
    *timeout = -1;
    if (s->reading)
        return FALSE;
    if (wl_display_prepare_read(C.display) != 0)
        return TRUE; /* events are already queued */
    s->reading = true;
    if (wl_display_flush(C.display) < 0 && errno != EAGAIN)
        lost();
    return FALSE;
}

static gboolean src_check(GSource *g)
{
    Source *s = (Source *)g;
    GIOCondition c = g_source_query_unix_fd(g, s->tag);
    if (s->reading) {
        s->reading = false;
        if (c & G_IO_IN) {
            if (wl_display_read_events(C.display) < 0)
                lost();
        } else {
            wl_display_cancel_read(C.display);
        }
    }
    if (c & (G_IO_HUP | G_IO_ERR))
        lost();
    return c != 0;
}

static gboolean src_dispatch(GSource *g, GSourceFunc f, void *u)
{
    (void)g, (void)f, (void)u;
    if (wl_display_dispatch_pending(C.display) < 0)
        lost();
    if (app.quit)
        g_main_loop_quit(C.loop);
    return G_SOURCE_CONTINUE;
}

static GSourceFuncs src_funcs = {.prepare = src_prepare, .check = src_check, .dispatch = src_dispatch};

static gboolean on_signal(void *unused)
{
    (void)unused;
    g_main_loop_quit(C.loop);
    return G_SOURCE_CONTINUE;
}

int wl_run(bool boot)
{
    C.outs = g_ptr_array_new();
    C.wish = config_str("output", "");
    C.boot = boot;
    C.display = wl_display_connect(NULL);
    if (!C.display) {
        g_printerr("no Wayland display\n");
        return 1;
    }
    C.xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    C.registry = wl_display_get_registry(C.display);
    wl_registry_add_listener(C.registry, &reg_listener, NULL);
    wl_display_roundtrip(C.display);
    if (!C.compositor || !C.shell) {
        g_printerr("this compositor has no layer shell (zwlr_layer_shell_v1)\n");
        return 1;
    }
    if (!egl_start()) {
        g_printerr("EGL failed: 0x%x\n", eglGetError());
        return 1;
    }
    app.now = g_get_monotonic_time() / 1e6;
    app.on_mode = on_mode;
    app.wake = wake_soon;
    app.close_active = close_active;
    app.quit_session = quit_session;
    app.focus_matching = focus_matching_req;
    gamepad_init();
    if (!scene_init(boot))
        return 1;
    C.started = true;
    gamepad_set_active(true, false);
    if (early.pending)
        app_state_changed(early.running, early.id, early.title, early.output);

    C.loop = g_main_loop_new(NULL, FALSE);
    C.ready = true;
    order_outputs();
    for (unsigned i = 0; i < C.outs->len; i++)
        out_surface(C.outs->pdata[i]);
    Source *src = (Source *)g_source_new(&src_funcs, sizeof *src);
    src->tag = g_source_add_unix_fd(&src->base, wl_display_get_fd(C.display), G_IO_IN | G_IO_HUP | G_IO_ERR);
    g_source_attach(&src->base, NULL);
    g_unix_signal_add(SIGTERM, on_signal, NULL);
    g_unix_signal_add(SIGINT, on_signal, NULL);
    g_main_loop_run(C.loop);

    if (src->reading)
        wl_display_cancel_read(C.display);
    g_source_destroy(&src->base);
    g_source_unref(&src->base);
    gamepad_shutdown();
    while (C.outs->len) {
        Out *o = C.outs->pdata[0];
        g_ptr_array_remove_index(C.outs, 0);
        out_free(o);
    }
    if (wave_busy()) { /* its thread cannot be stopped, nor may EGL go under it */
        wl_display_flush(C.display);
        _exit(C.rc);
    }
    eglMakeCurrent(C.egl, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(C.egl, C.ctx);
    eglTerminate(C.egl);
    wl_display_flush(C.display);
    wl_display_disconnect(C.display);
    return C.rc;
}

static void display_info_free(DisplayInfo *i)
{
    g_free(i->name); g_free(i->make); g_free(i->model); g_free(i->modes);
    g_free(i);
}

bool display_available(void) { return C.manager != NULL; }

void display_query(DisplayDone done, void *user)
{
    if (!C.manager || C.disp_pending) {
        GPtrArray *empty = g_ptr_array_new_with_free_func((GDestroyNotify)display_info_free);
        done(empty, user);
        return;
    }
    C.disp_pending = g_ptr_array_new_with_free_func((GDestroyNotify)display_info_free);
    C.disp_done = done;
    C.disp_user = user;
    zrn_xmb_manager_v1_get_outputs(C.manager);
}

/* tile_secondaries: ask once, then serve the cache. The options
 * panels that call this build synchronously, so a cache miss just
 * returns what is there (possibly empty) and the next open sees it. */
GPtrArray *tile_secondaries(void)
{
    if (C.manager && !C.secondaries)
        zrn_xmb_manager_v1_get_secondaries(C.manager);
    return C.secondaries;
}

void tile_next(const char *name)
{
    if (C.manager && name && *name)
        zrn_xmb_manager_v1_tile_next(C.manager, name);
}

void tile_assign(const char *name, const char *app_id, int assign)
{
    if (C.manager && name && *name && app_id && *app_id)
        zrn_xmb_manager_v1_tile_assign(C.manager, name, app_id, (uint32_t)assign);
}

void tile_move_active(const char *name)
{
    if (C.manager && name && *name)
        zrn_xmb_manager_v1_tile_move_active(C.manager, name);
}

/* Cached primary display name, or NULL until the compositor answers. */
const char *tile_primary(void)
{
    if (C.manager && !C.primary)
        zrn_xmb_manager_v1_get_primary(C.manager);
    return C.primary;
}

/* Resize the active lone tiled app: 0 full, 1 half, 2 two-thirds, 3 third. */
void tile_resize_active(int mode)
{
    if (C.manager)
        zrn_xmb_manager_v1_tile_resize_active(C.manager, (uint32_t)mode);
}

GPtrArray *app_list(void)
{
    if (C.manager && !C.apps && !apps_pending)
        request_apps();
    return C.apps;
}

void close_app_serial(uint32_t serial)
{
    if (C.manager)
        zrn_xmb_manager_v1_close_app(C.manager, serial);
}

/* Close every serial in a comma-separated list (one app, many windows). */
void close_all_serials(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    char *copy = g_strdup(arg);
    for (char *p = copy; *p; p++)
        if (*p == ',') *p = '\0';
    for (char *p = copy; *p || p == copy; ) {
        if (*p)
            close_app_serial((uint32_t)strtoul(p, NULL, 10));
        p = strchr(p, '\0');
        if (!p) break;
        p++;
    }
    g_free(copy);
}

void tile_move_serial(uint32_t serial, const char *name)
{
    if (C.manager && name && *name)
        zrn_xmb_manager_v1_tile_move_serial(C.manager, serial, name);
}

void tile_resize_serial(uint32_t serial, int mode)
{
    if (C.manager)
        zrn_xmb_manager_v1_tile_resize_serial(C.manager, serial, (uint32_t)mode);
}

void tile_shift_serial(uint32_t serial, int dir)
{
    if (C.manager)
        zrn_xmb_manager_v1_tile_shift_serial(C.manager, serial, (uint32_t)dir);
}

void display_set(const char *name, const char *mode, int rotation, int primary)
{
    if (C.manager)
        zrn_xmb_manager_v1_set_display(C.manager, name, mode,
                                       (uint32_t)(rotation < 0 ? 360 : rotation),
                                       (uint32_t)primary);
}
