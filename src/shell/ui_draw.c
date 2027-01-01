/* Drawing of the cross menu, the side panel and the dialogs. Every length
 * comes from metrics.h in 1080p pixels and goes through S(). */
#include "gameboot.h"
#include "games.h"
#include "gamescan.h"
#include "icons.h"
#include "media.h"
#include "musicplayer.h"
#include "notify.h"
#include "pages.h"
#include "status.h"
#include "text.h"
#include "ui_draw.h"
#include "util.h"
#include "wave.h"
#include <cairo.h>
#include <math.h>
#include <string.h>

static float W, H, s;      /* size of the display area and scale */
static float OX, OY;       /* margins around it: things that touch the edge cover them */
View view;                 /* the same for pages_draw.c */
#define S(v) ((v) * s)
#define PX(name) (M.name * s)

void draw_hit(HitKind k, int i, float x, float y, float w, float h)
{
    if (ui.n_hits < (int)G_N_ELEMENTS(ui.hits))
        ui.hits[ui.n_hits++] = (Hit){k, i, x, y, w, h};
}

/* The centre of capitals for a baseline. */
float draw_middle(float baseline, float px) { return baseline - 0.36f * px; }

/* Light around the selected text: evenly up and down since the selection. */
float draw_glow(double since)
{
    float t = (float)fmod(app.now - since, M.GLOW_PERIOD_S) / M.GLOW_PERIOD_S;
    return lerpf(M.GLOW_LOW, M.GLOW_HIGH, 1 - fabsf(2 * t - 1));
}

/* Texture stretched in three by three parts; corners keep their size. */
void draw_nine_patch(const Tex *t, float x, float y, float w, float h, float corner, Color c)
{
    float xs[4] = {x, x + corner, x + w - corner, x + w};
    float ys[4] = {y, y + corner, y + h - corner, y + h};
    static const float uv[4] = {0, 1 / 3.0f, 2 / 3.0f, 1};
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            gfx_tex_uv(t, xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j],
                       (float[4]){uv[i], uv[j], uv[i + 1], uv[j + 1]}, c);
}

static void separator(float y, float a)
{
    float t = fmaxf(1, roundf(S(2)));
    const Tex *line = asset_tex("line.horizontal");
    y = roundf(y - t / 2);
    if (line)
        gfx_tex(line, -OX, y - t, W + 2 * OX, t * 3, WHITE(a));
    else
        gfx_rect(-OX, y, W + 2 * OX, t, WHITE(a));
}

/* ---- status ----------------------------------------------------------- */

static void draw_battery(float cx, float cy, float a)
{
    float w = roundf(S(30)), h = roundf(S(15)), t = fmaxf(1, roundf(S(2)));
    float x = roundf(cx - w / 2), y = roundf(cy - h / 2);
    Color c = WHITE(a);
    gfx_rect(x, y, w, t, c);
    gfx_rect(x, y + h - t, w, t, c);
    gfx_rect(x, y + t, t, h - 2 * t, c);
    gfx_rect(x + w - t, y + t, t, h - 2 * t, c);
    gfx_rect(x - t * 1.5f, y + h * 0.3f, t * 1.5f, h * 0.4f, c);
    float full = w - 4 * t, fill = full * status.battery / 100.0f;
    if (status.battery <= 10)
        c = (Color){1, 0.35f, 0.25f, a};
    if (status.charging) /* fills up again and again while charging */
        fill += (full - fill) * (float)fmod(app.now, 1.6) / 1.6f;
    gfx_rect(x + 2 * t + (full - fill), y + 2 * t, fill, h - 4 * t, c);
}

/* The round clock beside the time, which is also the busy sign [measured:
 * xmb-spec.md 3]. One state for all places where it is drawn. */
static struct {
    float angle[2], from[2];  /* hour and minute hand, clockwise from 12 */
    float alpha, scale, ring; /* of the hands; size and alpha of the second ring */
    bool busy, carried, was_busy;
    double at, idle_at, wanted_at; /* wanted_at: draw_spinner was used */
    float faded, ring_left;   /* where alpha and ring were when it became idle */
} dial = {.alpha = 1, .scale = 1, .wanted_at = -1};

#define TURN (2 * (float)M_PI)

static void dial_step(GDateTime *now)
{
    double dt = CLAMP(app.now - dial.at, 0, 0.1);
    dial.at = app.now;
    float second = g_date_time_get_minute(now) * 60 + g_date_time_get_second(now);
    float time[2] = {((g_date_time_get_hour(now) % 12) * 3600 + second) / 43200 * TURN, second / 3600 * TURN};
    dial.busy = app.now - dial.wanted_at < 0.2 || games_searching() || gamescan_busy();
    if (dial.busy) {
        if (!dial.was_busy) {
            dial.scale = 1;
            dial.carried = false;
        }
        float step = 4 * (float)dt, ahead = fmodf(dial.angle[0] - dial.angle[1] + 2 * TURN, TURN);
        dial.carried |= ahead <= step;
        dial.angle[1] = fmodf(dial.angle[1] + step, TURN);
        if (dial.carried)
            dial.angle[0] = dial.angle[1];
        dial.alpha = fmaxf(0.25f, dial.alpha - 0.6f * (float)dt);
        dial.scale += (dial.scale < 0.8f ? 1.6f : 2 * (1.55f - dial.scale)) * (float)dt;
        if (dial.scale > 1.5f)
            dial.scale = 0.1f;
        dial.ring = dial.scale <= 1 ? 0.25f + 0.75f * dial.scale : 1.55f - dial.scale;
    } else {
        if (dial.was_busy) {
            dial.idle_at = app.now;
            dial.faded = dial.alpha;
            dial.ring_left = dial.ring;
            memcpy(dial.from, dial.angle, sizeof dial.from);
        }
        float t = (float)(app.now - dial.idle_at), k = dial.idle_at > 0 ? smooth01(t / 0.75f) : 1;
        dial.alpha = lerpf(dial.faded, 1, dial.idle_at > 0 ? clamp01(t / 0.1f) : 1);
        dial.ring = dial.ring_left * (1 - clamp01(t / 0.1f));
        for (int i = 0; i < 2; i++) {
            float way = fmodf(time[i] - dial.from[i] + 2 * TURN, TURN);
            dial.angle[i] = k < 1 ? fmodf(dial.from[i] + way * k, TURN) : time[i];
        }
    }
    dial.was_busy = dial.busy;
}

static void draw_dial(float cx, float cy, float d, float a)
{
    const Tex *shadow = asset_tex("status.busy_shadow"), *ring = asset_tex("status.busy");
    const Tex *hand[2] = {asset_tex("status.busy_small"), asset_tex("status.busy_large")};
    float hw = d * M.DIAL_HAND_W / M.DIAL, sh = roundf(d * M.DIAL_SHADOW / M.DIAL), d2 = d * dial.scale;
    if (!ring || !hand[0] || !hand[1]) {
        image_draw_builtin("dial", cx, cy, d, WHITE(a), 0);
        for (int i = 0; i < 2; i++) {
            float len = d * (i ? 0.30f : 0.20f), at = dial.angle[i];
            gfx_tex_turned(NULL, cx + sinf(at) * len / 2, cy - cosf(at) * len / 2, S(3), len, at,
                           WHITE(a * dial.alpha));
        }
        return;
    }
    if (shadow)
        gfx_tex(shadow, roundf(cx - sh / 2), roundf(cy - sh / 2), sh, sh, WHITE(a));
    gfx_tex(ring, roundf(cx - d / 2), roundf(cy - d / 2), d, d, WHITE(a));
    if (dial.ring > 0.004f)
        gfx_tex(ring, cx - d2 / 2, cy - d2 / 2, d2, d2, WHITE(a * dial.ring));
    for (int i = 0; i < 2; i++)
        gfx_tex_turned(hand[i], cx, cy, hw, d, dial.angle[i], WHITE(a * dial.alpha));
}

static void draw_status(float a)
{
    const Tex *plate = asset_tex("status.background");
    float x = W - PX(STATUS_W), y = PX(STATUS_Y), h = PX(STATUS_H);
    if (plate) {
        /* Two corners on the left; the right side of the picture is open. */
        float t = 1 / 3.0f, k = S(M.STATUS_CORNER), w = PX(STATUS_W) + OX;
        const float px[] = {x, x + k, x + w}, pu[] = {0, t, 2 * t};
        const float py[] = {y, y + k, y + h - k, y + h}, pv[] = {0, t, 2 * t, 1};
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 2; c++)
                gfx_tex_uv(plate, px[c], py[r], px[c + 1] - px[c], py[r + 1] - py[r],
                           (float[4]){pu[c], pv[r], pu[c + 1], pv[r + 1]}, WHITE(a));
    } else {
        gfx_grad(x, y, PX(STATUS_W) + OX, h, WHITE(0), WHITE(0.10f * a), WHITE(0), WHITE(0.10f * a));
        float t = fmaxf(1, roundf(S(1.5f)));
        gfx_grad(x, roundf(y + h), PX(STATUS_W) + OX, t, WHITE(0), WHITE(0.6f * a), WHITE(0), WHITE(0.6f * a));
    }
    GDateTime *now = g_date_time_new_from_unix_local(app_walltime());
    char *day = status_format_date(now), *clock = status_format_clock(now);
    char *year = strstr(day, "/20"); /* the XMB shows day and month only */
    if (year)
        *year = 0;
    char *text = g_strdup_printf("%s %s", g_str_has_prefix(day, "20") ? day + 5 : day, clock);
    float right = W - S(1920 - M.CLOCK_X), px = PX(PX_CLOCK), cy = draw_middle(PX(CLOCK_Y), px);
    text_draw(text, px, right, cy, 0, ALIGN_RIGHT, WHITE(a));
    g_free(text);
    g_free(day);
    g_free(clock);
    float left = W - S(1920), iy = S(M.STATUS_ICON_Y);
    draw_dial(left + S(M.DIAL_X), iy, PX(DIAL), a);
    g_date_time_unref(now);
    if (status.battery >= 0)
        draw_battery(left + S(M.STATUS_ICON_X2), iy, a);
    image_draw_builtin(status.net == NET_WIRED ? "ethernet" : status.net == NET_WIFI ? "wifi" : "offline",
                       left + S(M.STATUS_ICON_X1), iy, PX(STATUS_ICON), WHITE(status.net ? a : a * 0.45f), 0);
}

/* ---- columns ---------------------------------------------------------- */

static const Level *level_at(int level) { return ui.stack->pdata[level - 1]; }

static bool is_settings(const Level *l) { return g_str_has_prefix(l->key, "set:"); }

/* The columns of game, device, network and system settings stand where the
 * category column was [measured: attribute ch_pos], with their sub-pages. */
static bool home_column(const Level *l)
{
    static const char *const keys[] = {"set:game", "set:system", "set:accessory", "set:network",
                                       "set:bt", "set:pad", "set:wifi"};
    for (unsigned i = 0; i < G_N_ELEMENTS(keys); i++)
        if (g_str_has_prefix(l->key, keys[i]))
            return true;
    return false;
}

/* What one level moves, by category [measured: spec 2a]. */
static bool wide_category(void)
{
    const char *k = ui_category_key();
    return !strcmp(k, "cat:video") || !strcmp(k, "cat:game") || !strcmp(k, "cat:network");
}

static float level_shift(void)
{
    return wide_category() ? M.LEVEL_SHIFT_WIDE
           : !strcmp(ui_category_key(), "cat:photo") ? M.LEVEL_SHIFT_PHOTO : M.LEVEL_SHIFT;
}

/* How far a column has moved to the left with this many levels above it. */
static float moved(float depth)
{
    depth += M.PANEL_SHIFT * ui.panel.show.x;
    return level_shift() * (depth + M.LEVEL_BEYOND * clamp01(depth - 1));
}

/* x of the column of one level, in the present state of all movements. */
static float column_x(int level)
{
    float at = ui.depth_pos.x - level, x = at < 0 ? -level_shift() * at : 0;
    x -= moved(fmaxf(0, at));
    if (level)
        x += (home_column(level_at(level)) ? M.LEVEL_HOME_DX : M.LEVEL_LIST_DX) * (1 - clamp01(at));
    return W * M.FX_CROSS + S(x);
}

typedef struct {
    float x;       /* column centre */
    float alpha;   /* of everything */
    float depth;   /* levels above it */
    bool root, focus, settings, system;
} Column;

/* What stands behind is smaller and nearer to the centre of the screen. */
static float push_back(float *x, float *y, float distance)
{
    float k = 2700 / (2700 + distance);
    *x = W / 2 + (*x - W / 2) * k;
    *y = H / 2 + (*y - H / 2) * k;
    return k;
}

/* Distance of row rel (0 = selected) from the selected row's y. */
static float row_y(float rel, const Column *c)
{
    /* In the category column the rows above jump over the category icons. */
    float n = fabsf(rel), gap = rel < 0 && c->root ? M.ITEM_ABOVE
                                : rel < 0 ? M.ITEM_GAP : lerpf(M.ITEM_GAP, M.SIDE_GAP, clamp01(c->depth));
    float y = n <= 1 ? n * gap : gap + (n - 1) * M.ITEM_STEP;
    return rel < 0 ? -y : y;
}

static const Tex *badge_plate_tex(int bw, int bh)
{
    typedef struct { Tex tex; int w, h; } BadgePlate;
    static GHashTable *cache;
    if (!cache)
        cache = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    char *key = g_strdup_printf("%dx%d", bw, bh);
    BadgePlate *p = g_hash_table_lookup(cache, key);
    if (p) {
        g_free(key);
        return &p->tex;
    }
    p = g_new0(BadgePlate, 1);
    p->w = bw;
    p->h = bh;

    cairo_surface_t *cs = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, bw, bh);
    cairo_t *cr = cairo_create(cs);
    /* Chunky glossy silver-glass pill matching the PS3 codec badge. */
    double r = bh * 0.22;
    double x0 = 0.5, y0 = 0.5, w = bw - 1.0, h = bh - 1.0;

    cairo_new_sub_path(cr);
    cairo_arc(cr, x0 + w - r, y0 + r, r, -M_PI_2, 0);
    cairo_arc(cr, x0 + w - r, y0 + h - r, r, 0, M_PI_2);
    cairo_arc(cr, x0 + r, y0 + h - r, r, M_PI_2, M_PI);
    cairo_arc(cr, x0 + r, y0 + r, r, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    cairo_pattern_t *g = cairo_pattern_create_linear(0, y0, 0, y0 + h);
    cairo_pattern_add_color_stop_rgba(g, 0.00, 0.78, 0.80, 0.82, 1.0);
    cairo_pattern_add_color_stop_rgba(g, 0.22, 0.54, 0.56, 0.58, 1.0);
    cairo_pattern_add_color_stop_rgba(g, 0.55, 0.42, 0.44, 0.46, 1.0);
    cairo_pattern_add_color_stop_rgba(g, 0.85, 0.52, 0.54, 0.56, 1.0);
    cairo_pattern_add_color_stop_rgba(g, 1.00, 0.68, 0.70, 0.72, 1.0);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);

    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.90, 0.92, 0.94, 0.55);
    cairo_stroke(cr);

    cairo_destroy(cr);
    cairo_surface_flush(cs);
    p->tex = gfx_upload(cairo_image_surface_get_data(cs), bw, bh,
                        cairo_image_surface_get_stride(cs), false);
    cairo_surface_destroy(cs);
    g_hash_table_insert(cache, key, p);
    return &p->tex;
}

static void draw_row(const Item *it, int i, float rel, const Column *c)
{
    float sel = clamp01(1 - fabsf(rel)), side = 1 - sel;
    float back = c->depth > 0 ? level_shift() * (c->depth + M.LEVEL_BEYOND * clamp01(c->depth - 1)) : 0;
    float x = c->x + S(M.SIDE_DX * back) * side, y = H / 2 + S(M.ITEM_Y - 540 + row_y(rel, c));
    float k = push_back(&x, &y, M.LEVEL_BACK * back * side);
    if (y < -S(110) || y > H + S(110))
        return;
    float a = c->alpha * (it->dim ? 0.6f : 1);
    /* Rows pass behind the category icons. */
    if (c->root && rel < 0 && rel > -1)
        a *= 1 - 0.85f * sinf(-rel * (float)M_PI);
    if (a <= 0.004f)
        return;

    bool wide = it->icon.wide || it->icon.kind == IMG_VIDEO, photo = it->icon.kind == IMG_PHOTO && !wide;
    float dx = wide ? M.ITEM_TEXT_DX_WIDE : photo ? M.ITEM_TEXT_DX_PHOTO
               : c->system ? M.ITEM_TEXT_DX_SYSTEM : c->settings ? M.ITEM_TEXT_DX_SET : it->icon.kind == IMG_NONE ? 0 : M.ITEM_TEXT_DX;
    if (it->icon.kind != IMG_NONE) {
        /* A square box; pictures keep their shape inside it [measured]. */
        float bw = M.ITEM_PHOTO_W, bh = M.ITEM_PHOTO_H;
        if (wide)
            bw = M.ITEM_WIDE_W, bh = M.ITEM_WIDE_H;
        else if (c->settings)
            bw = bh = M.ITEM_ICON_SET;
        else if (it->icon.kind == IMG_BUILTIN)
            bw = bh = M.ITEM_ICON_SEL;
        else if (it->icon.kind == IMG_THEME)
            bw = bh = M.ITEM_ICON_APP;
        k *= S(lerpf(wide ? M.ITEM_SMALL_WIDE : M.ITEM_SMALL, 1, sel));
        float ia = a * fmaxf(0, 1 - M.PARENT_FADE * back / level_shift()) *
                   lerpf(1, wide_category() ? M.SIDE_ALPHA_WIDE : M.SIDE_ALPHA, clamp01(c->depth) * side);
        const Tex *sign = it->loading ? asset_tex("list.loading") : NULL;
        if (sign) {
            float d = roundf(M.ITEM_LOADING * k);
            gfx_tex(sign, roundf(x - d / 2), roundf(y - d / 2), d, d, WHITE(ia));
        } else {
            image_draw_in(&it->icon, x, y, bw * k, bh * k,
                          WHITE(ia * (it->away || it->loading ? M.ITEM_AWAY_ALPHA : 1)), 0);
        }
    }
    float tx = x + S(dx), end = W * M.FX_TEXT_END;
    if (c->focus)
        draw_hit(HIT_ITEM, i, x - S(M.ITEM_ICON_SEL / 2), y - S(M.ITEM_STEP / 2), end - x, S(M.ITEM_STEP));
    float ta = lerpf(M.ITEM_ALPHA, 1, sel) * a * (1 - clamp01(c->depth * 2.5f));
    if (wide) /* pictures speak for themselves [film of 4.92] */
        ta *= sel;
    if (ta <= 0.004f)
        return;

    float px = PX(PX_ITEM), vx = x + PX(VALUE_DX);
    float width = fminf(c->settings ? PX(ITEM_SET_W) : PX(ITEM_TITLE_W), (it->value ? vx - S(24) : end) - tx);
    text_draw_ex(it->title, px, 1, tx, draw_middle(y + PX(ITEM_BASE), px), width, ALIGN_LEFT, WHITE(ta),
                 c->focus ? sel * draw_glow(ui.moved_at) : 0);
    /* The explanation of a setting is there for the selected one only. */
    float sa = c->settings || (c->root && !strcmp(ui_category_key(), "cat:settings")) ? smooth01(sel * 2 - 1) : 1;
    if (it->sub && *it->sub && sa > 0) {
        px = PX(PX_SUB);
        /* Two lines at most, for the selected row [film of 4.92]. */
        const Text *t = text_get(it->sub, px, fminf(c->settings ? PX(ITEM_SET_W) : PX(ITEM_SUB_W), end - tx),
                                 sel > 0.5f ? 2 : 1, ALIGN_LEFT);
        gfx_tex(&t->tex, roundf(tx) - t->pad, roundf(y + PX(ITEM_SUB_BASE)) - roundf(t->base) - t->pad, t->tex.w,
                t->tex.h, WHITE(ta * sa));
    }
    if (it->value) {
        px = PX(PX_VALUE);
        float vy = draw_middle(y + PX(ITEM_VALUE_BASE), px);
        if (it->num == MEDIA_MUSIC && !it->submenu) {
            float bh = roundf(S(24));
            float bw = roundf(bh * (110.0f / 28.0f));
            float bpx = S(16);
            float by = roundf(vy - bh * 0.5f);
            float bx = roundf(vx);
            const Tex *plate = badge_plate_tex((int)bw, (int)bh);
            gfx_tex(plate, bx, by, bw, bh, WHITE(ta));
            text_draw_badge(it->value, bpx, bx + bw * 0.5f, vy, ALIGN_CENTER, WHITE(0.98f * ta));
        } else {
            text_draw(it->value, px, vx, vy, end - vx, ALIGN_LEFT, WHITE(ta));
        }
    }
}

static void draw_column(Level *l, const Column *c)
{
    if (c->alpha <= 0.004f)
        return;
    int n = l->items->len;
    int first = MAX(0, (int)floorf(l->pos) - 8), last = MIN(n - 1, (int)ceilf(l->pos) + 9);
    for (int i = first; i <= last; i++)
        draw_row(l->items->pdata[i], i, i - l->pos, c);
}

static float category_x(float rel)
{
    return column_x(0) + S(M.CAT_STEP * rel + M.CAT_PUSH * fmaxf(-1, fminf(1, rel)));
}

static void draw_categories(float d, float a)
{
    float back = d > 0 ? level_shift() * d : 0;
    for (unsigned i = 0; i < ui.cats->len; i++) {
        const Level *l = ui.cats->pdata[i];
        float rel = i - ui.cat_pos.x, sel = clamp01(1 - fabsf(rel)), side = 1 - sel;
        float x = category_x(rel) + S(M.CAT_BACK_DX * d) * side;
        float y = H / 2 + S(lerpf(M.CAT_Y_REST - M.CAT_BACK_UP * d, M.CAT_Y, sel) - 540);
        float k = push_back(&x, &y, M.LEVEL_BACK * back * side);
        if (x < -S(120) || x > W + S(120))
            continue;
        float rest = lerpf(M.CAT_ALPHA, M.CAT_BACK_ALPHA, clamp01(d));
        image_draw_builtin(l->icon, x, y, S(k * lerpf(M.CAT_ICON, M.CAT_ICON_SEL, sel)),
                           WHITE(a * lerpf(rest, 1, sel)), 0);
        if (sel > 0)
            text_draw(l->title, PX(PX_CATEGORY), x, H / 2 - S(540) + draw_middle(PX(CAT_LABEL_Y), PX(PX_CATEGORY)), 0,
                      ALIGN_CENTER, WHITE(a * sel * (1 - clamp01(d))));
        if (d < 0.5f)
            draw_hit(HIT_CATEGORY, i, x - S(M.CAT_STEP / 2), y - S(80), S(M.CAT_STEP), S(160));
    }
}

/* A strip of 14 pictures, light runs along it. */
static void draw_arrow(float x, float y, float a)
{
    const Tex *strip = asset_tex("list.submenu_arrow");
    if (!strip) {
        image_draw_builtin("arrow-left", x, y, PX(ARROW), WHITE(a), 0);
        return;
    }
    float w = roundf(PX(ARROW)), at = floorf((float)fmod(app.now * 10, 14)) / 14;
    gfx_tex_uv(strip, roundf(x - w / 2), roundf(y - w / 2), w, w, (float[4]){0, at, 1, at + 1 / 14.0f}, WHITE(a));
}

static void draw_menu(float a)
{
    float d = ui.depth_pos.x;
    a *= lerpf(1, M.PANEL_MENU, ui.panel.show.x);
    draw_categories(d, a);
    /* The category column: neighbours slide in together with their icon. */
    for (unsigned i = 0; i < ui.cats->len; i++) {
        float rel = i - ui.cat_pos.x, near = clamp01(1 - fabsf(rel));
        if (near <= 0)
            continue;
        Column c = {.x = category_x(rel), .alpha = a * near * near, .depth = d,
                    .root = true, .focus = !ui.depth && (int)i == ui.cat};
        draw_column(ui.cats->pdata[i], &c);
    }
    for (int i = 1; i <= (int)ui.stack->len; i++) {
        float at = d - i; /* < 0: coming in, > 0: already a parent */
        Column c = {.x = column_x(i), .alpha = a * clamp01(1 + at), .depth = fmaxf(0, at),
                    .focus = i == ui.depth, .settings = is_settings(level_at(i)),
                    .system = !strcmp(level_at(i)->key, "set:system")};
        draw_column(ui.stack->pdata[i - 1], &c);
        /* The way back: an arrow beside the parent's icon, for this column only. */
        float dx = c.system ? M.ARROW_DX_SYSTEM
                            : level_shift() * (home_column(level_at(i)) ? M.ARROW_AT_HOME : M.ARROW_AT);
        float x = c.x - S(dx), y = H / 2 + S(M.ITEM_Y - 540);
        draw_arrow(x, y, a * clamp01(1 - fabsf(at)));
        if (i == ui.depth)
            draw_hit(HIT_CRUMB, 0, 0, y - S(90), x + S(20), S(180));
    }
}

/* ---- side panel ------------------------------------------------------- */

/* A length on the panel, which stands nearer to the camera. */
#define NEAR(v) S((v) * M.PANEL_NEAR)

static void panel_background(float x, float a)
{
    const Tex *bg = asset_tex("menu.option.background"), *line = asset_tex("menu.option.line");
    float y = -OY, h = H + 2 * OY, w = W + OX - x;
    if (!bg || !line) { /* dark glass with a light left edge */
        gfx_rect(x, y, w, h, BLACK(0.60f * a));
        gfx_grad(x, y, w, h, WHITE(0.16f * a), WHITE(0.02f * a), WHITE(0.16f * a), WHITE(0.02f * a));
        float t = fmaxf(1, roundf(S(2)));
        gfx_grad(x, y, t, h / 2, WHITE(0), WHITE(0), WHITE(0.8f * a), WHITE(0.8f * a));
        gfx_grad(x, y + h / 2, t, h / 2, WHITE(0.8f * a), WHITE(0.8f * a), WHITE(0), WHITE(0));
        return;
    }
    if (M.PANEL_BASE > 0)
        gfx_rect(x, y, w, h, BLACK(M.PANEL_BASE * a));
    gfx_tex(bg, x, y, NEAR(536), h, WHITE(M.PANEL_LIGHT * a));
    gfx_tex(line, x, y, fmaxf(1, roundf(NEAR(4))), h, WHITE(a));
}

static void draw_slider(float x, float w, float a)
{
    const Panel *p = &ui.panel;
    float y = H * 0.5f, h = roundf(S(8)), bw = w - 2 * PX(PANEL_PAD);
    x += PX(PANEL_PAD);
    if (p->icon)
        image_draw_builtin(p->icon, x + S(30), y - S(90), S(110), WHITE(a), 0);
    char v[16];
    g_snprintf(v, sizeof v, "%d%%", p->value);
    text_draw(v, PX(PX_ITEM), x + bw, y - S(56), 0, ALIGN_RIGHT, WHITE(a));
    y = roundf(y);
    gfx_rect(x, y, bw, h, WHITE(0.22f * a));
    float fill = bw * clamp01(p->bar.x);
    gfx_grad(x, y, fill, h, WHITE(0.75f * a), WHITE(a), WHITE(0.55f * a), WHITE(0.8f * a));
    float k = S(9);
    gfx_rect(roundf(x + fill - k / 2), y - S(8), roundf(k), h + S(16), WHITE(a));
    draw_hit(HIT_SLIDER, 0, x, y - S(30), bw, S(60));
}

static void draw_panel(float a)
{
    Panel *p = &ui.panel;
    float t = mode3(p->fade) * a;
    if (t <= 0.004f)
        return;
    ui.n_hits = 0; /* the menu behind is out of reach */
    int n = p->entries->len, fit = p->options ? M.PANEL_OPTIONS_N : M.PANEL_VALUES_N;
    float px = NEAR(M.PX_PANEL), edge = M.PANEL_VALUES_X;
    if (p->options) {
        float longest = 0;
        for (int i = 0; i < n; i++)
            longest = fmaxf(longest, text_get(((PanelEntry *)p->entries->pdata[i])->label, px, 0, 1, ALIGN_LEFT)->w);
        edge = 960 - M.PANEL_END - M.PANEL_TEXT_DX - longest / NEAR(1);
        edge = CLAMP(edge, 0, M.PANEL_OPTIONS_X);
    }
    float x = roundf(W / 2 + NEAR(edge)), w = W - x, row = NEAR(M.PANEL_ROW);
    panel_background(x, t);
    float left = x + NEAR(M.PANEL_TEXT_DX);
    if (p->slider) {
        draw_slider(x, w, t);
        return;
    }
    /* Options begin at the middle of the screen, settings sit around it. */
    int seen = MIN(n, fit);
    float first = p->options ? H / 2 + row / 2 : H / 2 + NEAR(M.PANEL_VALUES_Y) - (seen - 1) * row / 2;
    float scroll = CLAMP(p->pos.x - (seen - 1) / 2.0f, 0, n - seen);
    const Tex *obi = asset_tex("menu.option.focus");
    for (int i = 0; i < n; i++) {
        const PanelEntry *e = p->entries->pdata[i];
        float at = i - scroll, y = first + at * row;
        float edge = clamp01(at + 1) * clamp01(seen - at);
        if (edge <= 0.004f)
            continue;
        float sel = clamp01(1 - fabsf(i - p->pos.x)), ea = t * edge;
        if (sel > 0 && obi && M.PANEL_FOCUS > 0)
            gfx_tex(obi, x, roundf(y - row / 2), w + OX, roundf(row), WHITE(ea * sel * M.PANEL_FOCUS));
        float tx = left;
        if (e->swatch) {
            float q = roundf(S(24));
            gfx_rect(roundf(tx), roundf(y - q / 2), q, q, WHITE(0.8f * ea));
            gfx_rect(roundf(tx) + 1, roundf(y - q / 2) + 1, q - 2, q - 2, (Color){e->r, e->g, e->b, ea});
            tx += S(40);
        }
        text_draw_ex(e->label, px, 1, tx, y, W - S(40) - tx, ALIGN_LEFT,
                     WHITE(ea * lerpf(0.75f, 1, sel)), sel * draw_glow(ui.moved_at));
        draw_hit(HIT_PANEL, i, x, y - row / 2, w, row);
    }
}

/* ---- dialogs ---------------------------------------------------------- */

void draw_hint_at(float x, float y, Button b, const char *text, float a)
{
    static const struct { Button b; const char *key, *sony, *letter; } glyphs[] = {
        {B_CROSS, "Enter", "btn-cross", "btn-a"}, {B_CIRCLE, "Esc", "btn-circle", "btn-b"},
        {B_TRIANGLE, NULL, "btn-triangle", "btn-y"}, {B_SQUARE, NULL, "btn-square", "btn-x"}};
    unsigned g = 0;
    while (glyphs[g].b != b)
        g++;
    float px = PX(PX_HINT);
    if (app.hints == HINT_KEYS) {
        const char *key = glyphs[g].key;
        if (!key)
            return;
        float kw = text_get(key, px * 0.86f, 0, 1, ALIGN_LEFT)->w + S(18), kh = roundf(S(32));
        float t = fmaxf(1, roundf(S(1.5f))), kx = roundf(x - S(15)), ky = roundf(y - kh / 2);
        kw = roundf(kw);
        gfx_rect(kx, ky, kw, t, WHITE(a));
        gfx_rect(kx, ky + kh - t, kw, t, WHITE(a));
        gfx_rect(kx, ky + t, t, kh - 2 * t, WHITE(a));
        gfx_rect(kx + kw - t, ky + t, t, kh - 2 * t, WHITE(a));
        text_draw(key, px * 0.86f, kx + kw / 2, y, 0, ALIGN_CENTER, WHITE(a));
        x = kx + kw + S(12);
    } else {
        const char *icon = app.hints == HINT_SONY ? glyphs[g].sony : glyphs[g].letter;
        image_draw_builtin(icon, x, y, PX(HINT_ICON), WHITE(a), 0);
        x += PX(HINT_TEXT_DX);
    }
    text_draw(text, px, x, y, 0, ALIGN_LEFT, WHITE(a));
}

void draw_hint(float x, Button b, const char *text, float a)
{
    draw_hint_at(W / 2 + S(x - 960), PX(HINT_Y), b, text, a);
}

void draw_spinner(float cx, float cy, float size, float a)
{
    dial.wanted_at = app.now;
    draw_dial(cx, cy, roundf(size), a);
}

static void info_lines(const Dialog *d, float a)
{
    float row = S(52), px = PX(PX_DIALOG), y = PX(LINE_TOP) + S(64);
    int n = d->lines->len / 2, fit = 11;
    for (int i = 0; i < n; i++) {
        float ly = y + (i - d->scroll) * row;
        if (i < d->scroll || i >= d->scroll + fit)
            continue;
        text_draw(d->lines->pdata[i * 2], px, W / 2 - S(24), ly, W * 0.42f, ALIGN_RIGHT, WHITE(0.75f * a));
        text_draw(d->lines->pdata[i * 2 + 1], px, W / 2 + S(24), ly, W * 0.42f, ALIGN_LEFT, WHITE(a));
    }
    if (n > fit) {
        float top = y - S(20), h = fit * row, k = h * fit / n, sx = W - S(110);
        gfx_rect(sx, top, roundf(S(6)), h, WHITE(0.18f * a));
        gfx_rect(sx, top + (h - k) * d->scroll / (n - fit), roundf(S(6)), k, WHITE(0.7f * a));
    }
}

static void dialog_bar(float y, float a)
{
    const Tex *bar = asset_tex("dialog.bar");
    float t = fmaxf(1, roundf(S(2)));
    if (bar)
        gfx_tex(bar, -OX, roundf(y - t / 2), W + 2 * OX, t, WHITE(0.7f * a));
    else
        separator(y, M.LINE_ALPHA * a);
}

void draw_bars(float a)
{
    gfx_rect(-OX, -OY, W + 2 * OX, H + 2 * OY, (Color){54 / 255.0f, 56 / 255.0f, 54 / 255.0f, 0.45f * a});
    dialog_bar(PX(LINE_TOP), a);
    dialog_bar(PX(LINE_BOTTOM), a);
}

void draw_title(const char *title, const char *icon, float a)
{
    float x = PX(BAR_TEXT_X), px = PX(PX_TITLE);
    if (icon)
        image_draw_builtin(icon, PX(BAR_ICON_X), PX(BAR_ICON_Y), PX(BAR_ICON), WHITE(a), 0);
    text_draw(title, px, x, draw_middle(PX(BAR_TEXT_Y), px), W - 2 * x, ALIGN_LEFT, WHITE(a));
}

static void draw_dialog(float a)
{
    Dialog *d = &ui.dlg;
    a *= smooth01(d->show.x);
    if (a <= 0.004f)
        return;
    ui.n_hits = 0;
    draw_bars(a);
    a *= d->open ? smooth01((float)(app.now - d->opened - M.DIALOG_TEXT_AT_S) / 0.15f) : 1;
    if (d->title && *d->title)
        draw_title(d->title, d->icon, a);
    const char *enter = tr("system_plugin/msg_enter", "Enter"), *back = tr("system_plugin/msg_back", "Back");
    float cy = H / 2;
    if (d->kind == DLG_INFO) {
        info_lines(d, a);
        draw_hint(M.HINT_X2, B_CIRCLE, back, a);
        return;
    }
    const Text *t = text_get(d->body ? d->body : "", PX(PX_DIALOG), PX(DIALOG_W), 9, ALIGN_CENTER);
    bool confirm = d->kind == DLG_CONFIRM;
    float line = PX(PX_DIALOG) * 1.2f; /* height of the row of buttons */
    float y = cy - (t->h + (confirm ? PX(DIALOG_GAP) + line : 0)) / 2;
    gfx_tex(&t->tex, roundf(W / 2 - t->tex.w / 2.0f), roundf(y - t->pad), t->tex.w, t->tex.h, WHITE(a));
    if (d->kind == DLG_BUSY) {
        draw_spinner(W / 2, y + t->h + S(64), S(56), a);
        if (!dialog_capturing())
            draw_hint(M.HINT_X2, B_CIRCLE, back, a);
        return;
    }
    if (confirm) {
        const char *label[2] = {d->yes ? d->yes : tr("system_plugin/msg_yes", "Yes"),
                                tr("system_plugin/msg_no", "No")};
        float by = y + t->h + PX(DIALOG_GAP) + line / 2, bw[2];
        for (int i = 0; i < 2; i++)
            bw[i] = text_get(label[i], PX(PX_DIALOG), 0, 1, ALIGN_LEFT)->w;
        float both = bw[0] + PX(DIALOG_APART) + bw[1];
        for (int i = 0; i < 2; i++) {
            float x = W / 2 + (i ? both - bw[1] : bw[0] - both) / 2;
            bool on = d->sel == i;
            text_draw_ex(label[i], PX(PX_DIALOG), 1, x, by, 0, ALIGN_CENTER, WHITE(on ? a : 0.55f * a),
                         on ? draw_glow(d->opened) : 0);
            draw_hit(HIT_DIALOG, i, x - S(90), by - S(30), S(180), S(60));
        }
        draw_hint(M.HINT_X1, B_CROSS, enter, a);
        draw_hint(M.HINT_X2, B_CIRCLE, back, a);
    } else {
        draw_hint(M.HINT_X2, B_CIRCLE, back, a);
    }
}

/* ---- everything ------------------------------------------------------- */

void ui_draw(int w, int h, float alpha)
{
    /* Overscan: the menu moves inwards, the background does not. */
    float inset = CLAMP(config_int("overscan", 0), 0, 10) / 100.0f;
    float ox = roundf(w * inset), oy = roundf(h * inset);
    OX = ox;
    OY = oy;
    W = w - 2 * ox;
    H = h - 2 * oy;
    s = fminf(W / 1920.0f, H / 1080.0f);
    view = (View){W, H, s, OX, OY};
    text_scale(s);
    float sizes[] = {PX(CAT_ICON), PX(CAT_ICON_SEL), S(M.ITEM_ICON_SEL * M.ITEM_SMALL), PX(ITEM_ICON_SEL),
                     PX(ITEM_ICON_APP), S(M.ITEM_ICON_APP * M.ITEM_SMALL),
                     PX(ITEM_ICON_SET), S(M.ITEM_ICON_SET * M.ITEM_SMALL), PX(STATUS_ICON),
                     PX(HINT_ICON), PX(BAR_ICON), PX(NOTE_ICON), S(31), S(110), S(56 * 0.16f),
                     PX(ITEM_PHOTO_W), S(M.ITEM_PHOTO_W * M.ITEM_SMALL), PX(ITEM_WIDE_W), S(M.ITEM_WIDE_W * M.ITEM_SMALL_WIDE)};
    image_set_sizes(sizes, G_N_ELEMENTS(sizes));
    ui.n_hits = 0;
    gfx_view(ox, oy);
    GDateTime *now = g_date_time_new_from_unix_local(app_walltime());
    dial_step(now);
    g_date_time_unref(now);

    float a = alpha * ui.visible.x;
    if (musicplayer_open() && a > 0.004f) {
        musicplayer_draw(W, H, s, a);
    } else if (a > 0.004f) {
        float dialog = 1 - smooth01(ui.dlg.show.x), behind = dialog * (1 - page_covers());
        if (ui.launching)
            behind *= 1 - smooth01((float)(app.now - ui.launched_at) / M.LAUNCH_FADE_S);
        if (behind > 0.004f) {
            draw_menu(a * behind);
            draw_status(a * behind);
        }
        draw_panel(a * behind);
        notify_cards_draw(W, H, s, a);
        page_draw(a * dialog);
        if (gameboot_running()) {
            if (!gameboot_locked()) /* the original's busy sign */
                draw_spinner(W / 2 + PX(BUSY_X), H / 2 - PX(BUSY_Y), PX(BUSY_SIZE), a);
        } else if (ui.launching) {
            text_draw(ui.launching, PX(PX_ITEM), W / 2, H * 0.47f, W * 0.7f, ALIGN_CENTER, WHITE(a));
            draw_spinner(W / 2, H * 0.47f + S(80), S(56), a);
        }
        draw_dialog(a);
    }
    for (int i = 0; i < ui.n_hits; i++) {
        ui.hits[i].x += ox;
        ui.hits[i].y += oy;
    }
    notify_draw(W, H, s);
    gfx_view(0, 0);
}
