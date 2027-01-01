#include "notify.h"
#include "anim.h"
#include "app.h"
#include "gfx.h"
#include "images.h"
#include "metrics.h"
#include "text.h"
#include "ui_draw.h"
#include <cairo.h>
#include <gio/gio.h>
#include <math.h>
#include <string.h>

#define S(v) ((v) * s)
#define PX(name) (M.name * s)

/* ---- transient toast (top-right) -------------------------------------- */

static struct { char *icon, *text; double at; } note = {.at = -100};

void notify_ex(const char *icon, const char *text, Sound sound)
{
    g_free(note.icon);
    g_free(note.text);
    note.icon = g_strdup(icon);
    note.text = g_strdup(text);
    double now = g_get_monotonic_time() / 1e6;
    note.at = now;
    if (app.now < now)
        app.now = now;
    if (sound < SND_COUNT)
        audio_play(sound);
    if (app.wake)
        app.wake();
}

void notify(const char *icon, const char *text)
{
    notify_ex(icon, text, SND_COUNT);
}

const char *notify_text(void) { return notify_active() ? note.text : NULL; }

bool notify_active(void) { return note.text && app.now - note.at < M.NOTE_S; }

void notify_draw(int w, int h, float s)
{
    (void)h;
    if (!notify_active())
        return;
    float t = (float)(app.now - note.at);
    float a = smooth01(t / 0.3f) * smooth01((M.NOTE_S - t) / 0.4f);
    const Text *tx = text_get(note.text, PX(PX_HINT), PX(NOTE_TEXT_W), 5, ALIGN_LEFT);
    float nw = PX(NOTE_W), nh = fmaxf(PX(NOTE_H), tx->h + 2 * S(M.NOTE_TEXT_Y));
    float x = roundf(w - S(1920 - M.NOTE_X)), y = roundf(PX(NOTE_Y));
    const Tex *plate = asset_tex("notification.background");
    if (plate)
        draw_nine_patch(plate, x, y, nw, nh, S(plate->w / 3.0f), WHITE(a));
    else
        gfx_rect(x, y, nw, nh, (Color){0.10f, 0.11f, 0.13f, 0.82f * a});
    if (note.icon)
        image_draw_builtin(note.icon, x + S(55), y + S(55), PX(NOTE_ICON), WHITE(a), 0);
    gfx_tex(&tx->tex, roundf(x + S(110) - tx->pad), roundf(y + S(M.NOTE_TEXT_Y) - tx->pad), tx->tex.w,
            tx->tex.h, WHITE(a));
}

/* ---- persistent status cards (bottom-right) --------------------------- */

typedef struct {
    char *id;
    char *title;
    char *sub;
    char *art_path;
    char *fallback;
    bool has_progress;
    float progress;
    char *time_left;
    char *time_right;
} CardEntry;

static GPtrArray *cards;

static void card_free(void *p)
{
    CardEntry *c = p;
    g_free(c->id);
    g_free(c->title);
    g_free(c->sub);
    g_free(c->art_path);
    g_free(c->fallback);
    g_free(c->time_left);
    g_free(c->time_right);
    g_free(c);
}

static CardEntry *card_find(const char *id, int *out_idx)
{
    if (!cards || !id)
        return NULL;
    for (unsigned i = 0; i < cards->len; i++) {
        CardEntry *c = cards->pdata[i];
        if (!g_strcmp0(c->id, id)) {
            if (out_idx)
                *out_idx = (int)i;
            return c;
        }
    }
    return NULL;
}

void notify_card_set(const NotifyCard *in)
{
    if (!in || !in->id || !*in->id || !in->title || !*in->title)
        return;
    if (!cards)
        cards = g_ptr_array_new_with_free_func(card_free);
    CardEntry *c = card_find(in->id, NULL);
    if (!c) {
        c = g_new0(CardEntry, 1);
        c->id = g_strdup(in->id);
        g_ptr_array_add(cards, c);
    }
    g_free(c->title);
    g_free(c->sub);
    g_free(c->art_path);
    g_free(c->fallback);
    g_free(c->time_left);
    g_free(c->time_right);
    c->title = g_strdup(in->title);
    c->sub = g_strdup(in->sub);
    c->art_path = g_strdup(in->art_path);
    c->fallback = g_strdup(in->fallback);
    c->has_progress = in->has_progress;
    c->progress = CLAMP(in->progress, 0.0f, 1.0f);
    c->time_left = g_strdup(in->time_left);
    c->time_right = g_strdup(in->time_right);
}

void notify_card_clear(const char *id)
{
    int idx = -1;
    if (card_find(id, &idx) && idx >= 0)
        g_ptr_array_remove_index(cards, (unsigned)idx);
}

static void draw_marquee_text(const char *str, float px, float x, float y, float max_w,
                              int fb_h, float s, Color col)
{
    if (!str || !*str)
        return;
    const Text *t = text_get(str, px, 0, 1, ALIGN_LEFT);
    if (!t || t->w <= max_w) {
        text_draw(str, px, x, y, max_w, ALIGN_LEFT, col);
        return;
    }
    float gap = S(48);
    float dist = t->w + gap;
    float pause_s = 1.8f;
    float speed = fmaxf(1.0f, S(42));
    float cycle = pause_s + dist / speed;
    float phase = fmodf((float)fmax(0.0, app.now), cycle);
    float off = phase > pause_s ? (phase - pause_s) * speed : 0.0f;

    float clip_top = y - px * 0.9f;
    float clip_h = px * 1.9f;
    int sx = (int)floorf(x);
    int sy = (int)floorf((float)fb_h - (clip_top + clip_h));
    int sw = (int)ceilf(max_w);
    int sh = (int)ceilf(clip_h);
    if (sw <= 0 || sh <= 0)
        return;

    gfx_flush();
    glEnable(GL_SCISSOR_TEST);
    glScissor(sx, sy, sw, sh);
    text_draw(str, px, x - off, y, 0, ALIGN_LEFT, col);
    if (x - off + dist < x + max_w)
        text_draw(str, px, x - off + dist, y, 0, ALIGN_LEFT, col);
    gfx_flush();
    glDisable(GL_SCISSOR_TEST);
}

static const Tex *card_box_tex(int bw, int bh)
{
    static Tex tex;
    static int tw, th;
    if (tex.id && tw == bw && th == bh)
        return &tex;
    if (tex.id)
        gfx_free(&tex);
    tw = bw;
    th = bh;

    cairo_surface_t *cs = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, bw, bh);
    cairo_t *cr = cairo_create(cs);
    double r = 8.0;
    double x0 = 0.5, y0 = 0.5, w = bw - 1.0, h = bh - 1.0;

    cairo_new_sub_path(cr);
    cairo_arc(cr, x0 + w - r, y0 + r, r, -M_PI_2, 0);
    cairo_arc(cr, x0 + w - r, y0 + h - r, r, 0, M_PI_2);
    cairo_arc(cr, x0 + r, y0 + h - r, r, M_PI_2, M_PI);
    cairo_arc(cr, x0 + r, y0 + r, r, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    /* Subtle translucent grey rounded panel matching the music player overlay. */
    cairo_pattern_t *g = cairo_pattern_create_linear(0, y0, 0, y0 + h);
    cairo_pattern_add_color_stop_rgba(g, 0.0, 0.30, 0.31, 0.33, 0.52);
    cairo_pattern_add_color_stop_rgba(g, 1.0, 0.16, 0.17, 0.19, 0.60);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);

    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
    cairo_stroke(cr);

    cairo_destroy(cr);
    cairo_surface_flush(cs);
    tex = gfx_upload(cairo_image_surface_get_data(cs), bw, bh,
                     cairo_image_surface_get_stride(cs), false);
    cairo_surface_destroy(cs);
    return &tex;
}

void notify_cards_draw(int w, int h, float s, float alpha)
{
    if (!cards || !cards->len || alpha <= 0.01f)
        return;
    float pw = roundf(S(460));
    float ph = roundf(S(104));
    float pad = S(12);
    float gap = S(10);
    float x = roundf(w - pw - S(42));
    float y = h - S(34);

    for (int i = (int)cards->len - 1; i >= 0; i--) {
        const CardEntry *c = cards->pdata[i];
        y = roundf(y - ph);
        gfx_tex(card_box_tex((int)pw, (int)ph), x, y, pw, ph, WHITE(alpha));

        float art_sz = ph - 2 * pad;
        float ax = x + pad, ay = y + pad;
        if (c->art_path && g_file_test(c->art_path, G_FILE_TEST_EXISTS)) {
            IconRef ref = {IMG_PHOTO, c->art_path, c->fallback ? c->fallback : "file-music", false};
            image_draw(&ref, ax + art_sz * 0.5f, ay + art_sz * 0.5f, art_sz, WHITE(alpha), 0);
        } else {
            image_draw_builtin(c->fallback ? c->fallback : "file-music",
                               ax + art_sz * 0.5f, ay + art_sz * 0.5f, art_sz, WHITE(alpha), 0);
        }

        float tx = ax + art_sz + S(14);
        float tw = pw - (tx - x) - pad;
        draw_marquee_text(c->title, S(20), tx, y + S(22), tw, h, s, WHITE(0.96f * alpha));
        if (c->sub && *c->sub)
            draw_marquee_text(c->sub, S(14), tx, y + S(46), tw, h, s, WHITE(0.72f * alpha));

        if (c->has_progress) {
            float bar_y = y + ph - S(18);
            float bar_h = fmaxf(2.0f, S(3));
            gfx_rect(tx, bar_y, tw, bar_h, WHITE(0.22f * alpha));
            if (c->progress > 0.0f)
                gfx_rect(tx, bar_y, tw * c->progress, bar_h, WHITE(0.92f * alpha));
            if (c->time_left || c->time_right) {
                float ty = bar_y - S(10);
                if (c->time_left)
                    text_draw(c->time_left, S(12), tx, ty, tw * 0.45f, ALIGN_LEFT, WHITE(0.65f * alpha));
                if (c->time_right)
                    text_draw(c->time_right, S(12), tx + tw, ty, tw * 0.45f, ALIGN_RIGHT, WHITE(0.65f * alpha));
            }
        }
        y -= gap;
    }
}

/* ---- org.freedesktop.Notifications D-Bus service ---------------------- */

static const char notif_xml[] =
    "<node>"
    "  <interface name='org.freedesktop.Notifications'>"
    "    <method name='GetCapabilities'>"
    "      <arg type='as' name='capabilities' direction='out'/>"
    "    </method>"
    "    <method name='Notify'>"
    "      <arg type='s' name='app_name' direction='in'/>"
    "      <arg type='u' name='replaces_id' direction='in'/>"
    "      <arg type='s' name='app_icon' direction='in'/>"
    "      <arg type='s' name='summary' direction='in'/>"
    "      <arg type='s' name='body' direction='in'/>"
    "      <arg type='as' name='actions' direction='in'/>"
    "      <arg type='a{sv}' name='hints' direction='in'/>"
    "      <arg type='i' name='expire_timeout' direction='in'/>"
    "      <arg type='u' name='id' direction='out'/>"
    "    </method>"
    "    <method name='CloseNotification'>"
    "      <arg type='u' name='id' direction='in'/>"
    "    </method>"
    "    <method name='GetServerInformation'>"
    "      <arg type='s' name='name' direction='out'/>"
    "      <arg type='s' name='vendor' direction='out'/>"
    "      <arg type='s' name='version' direction='out'/>"
    "      <arg type='s' name='spec_version' direction='out'/>"
    "    </method>"
    "    <signal name='NotificationClosed'>"
    "      <arg type='u' name='id'/>"
    "      <arg type='u' name='reason'/>"
    "    </signal>"
    "  </interface>"
    "</node>";

static guint notif_owner_id;
static guint32 notif_next_id = 1;

static void notif_method_call(GDBusConnection *conn, const char *sender,
                              const char *object_path, const char *iface,
                              const char *method, GVariant *params,
                              GDBusMethodInvocation *inv, gpointer user)
{
    (void)conn;
    (void)sender;
    (void)object_path;
    (void)iface;
    (void)user;
    if (!g_strcmp0(method, "GetCapabilities")) {
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE("as"));
        g_variant_builder_add(&b, "s", "body");
        g_dbus_method_invocation_return_value(inv, g_variant_new("(as)", &b));
    } else if (!g_strcmp0(method, "GetServerInformation")) {
        g_dbus_method_invocation_return_value(
            inv, g_variant_new("(ssss)", "zrn-xmb-shell", "ztXMB", XMB_VERSION, "1.2"));
    } else if (!g_strcmp0(method, "CloseNotification")) {
        guint32 id = 0;
        g_variant_get(params, "(u)", &id);
        g_dbus_method_invocation_return_value(inv, NULL);
    } else if (!g_strcmp0(method, "Notify")) {
        const char *app_name = NULL, *app_icon = NULL, *summary = NULL, *body = NULL;
        guint32 replaces_id = 0;
        gint32 timeout = -1;
        GVariantIter *actions = NULL;
        GVariant *hints = NULL;
        g_variant_get(params, "(&su&s&s&sas@a{sv}i)", &app_name, &replaces_id,
                      &app_icon, &summary, &body, &actions, &hints, &timeout);
        if (actions)
            g_variant_iter_free(actions);
        if (hints)
            g_variant_unref(hints);

        guint32 id = replaces_id ? replaces_id : notif_next_id++;
        if (notif_next_id == 0)
            notif_next_id = 1;

        GString *msg = g_string_new(NULL);
        if (summary && *summary)
            g_string_append(msg, summary);
        if (body && *body) {
            if (msg->len)
                g_string_append(msg, "\n");
            g_string_append(msg, body);
        }
        if (!msg->len && app_name && *app_name)
            g_string_append(msg, app_name);

        if (msg->len)
            notify_ex("info", msg->str, SND_OK);
        g_string_free(msg, TRUE);
        g_dbus_method_invocation_return_value(inv, g_variant_new("(u)", id));
    } else {
        g_dbus_method_invocation_return_dbus_error(
            inv, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method");
    }
}

static const GDBusInterfaceVTable notif_vtable = {
    .method_call = notif_method_call,
};

static void on_notif_bus_acquired(GDBusConnection *conn, const char *name, gpointer user)
{
    (void)name;
    (void)user;
    GError *err = NULL;
    GDBusNodeInfo *info = g_dbus_node_info_new_for_xml(notif_xml, &err);
    if (!info) {
        g_warning("notify: introspection xml error: %s", err ? err->message : "?");
        g_clear_error(&err);
        return;
    }
    g_dbus_connection_register_object(conn, "/org/freedesktop/Notifications",
                                      info->interfaces[0], &notif_vtable, NULL, NULL, &err);
    if (err) {
        g_warning("notify: register_object failed: %s", err->message);
        g_clear_error(&err);
    }
    g_dbus_node_info_unref(info);
}

void notify_init(void)
{
    if (notif_owner_id)
        return;
    notif_owner_id = g_bus_own_name(G_BUS_TYPE_SESSION, "org.freedesktop.Notifications",
                                    G_BUS_NAME_OWNER_FLAGS_NONE, on_notif_bus_acquired,
                                    NULL, NULL, NULL, NULL);
}
