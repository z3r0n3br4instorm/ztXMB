/* Drawing of the pages in pages.h, in 1080p pixels like everything else. */
#include "apps.h"
#include "pages_state.h"
#include "status.h"
#include "text.h"
#include "ui_draw.h"
#include "util.h"
#include <math.h>
#include <string.h>

#define S(v) ((v) * view.s)
#define PX(name) (M.name * view.s)
#define X(v) (view.w / 2 + S((v) - 960))

static const char *enter_text(void) { return tr("system_plugin/msg_enter", "Enter"); }
static const char *back_text(void) { return tr("system_plugin/msg_back", "Back"); }

/* ---- list with check marks -------------------------------------------- */

/* A strip of seven pictures, from empty to marked. */
static void draw_check(float x, float y, const SelectRow *r, float a)
{
    const Tex *strip = asset_tex("check");
    float t = clamp01((float)(app.now - r->changed) / M.CHECK_S), w = PX(CHECK_W), h = PX(CHECK_H);
    if (strip) {
        float f = r->on ? ceilf(t * 6) : 0;
        gfx_tex_uv(strip, roundf(x - w / 2), roundf(y - h / 2), w, h, (float[4]){0, f / 7, 1, (f + 1) / 7}, WHITE(a));
        return;
    }
    float q = roundf(S(24)), l = fmaxf(1, roundf(S(2)));
    x = roundf(x - q / 2);
    y = roundf(y - q / 2);
    gfx_rect(x, y, q, l, WHITE(a));
    gfx_rect(x, y + q - l, q, l, WHITE(a));
    gfx_rect(x, y + l, l, q - 2 * l, WHITE(a));
    gfx_rect(x + q - l, y + l, l, q - 2 * l, WHITE(a));
    if (r->on)
        image_draw_builtin("check", x + q / 2, y + q / 2, q, WHITE(a * t), 0);
}

static void draw_select(float a)
{
    int n = page.rows->len, fit = M.SELECT_ROWS, seen = MIN(n, fit), marked = select_marked();
    draw_title(page.title, NULL, a);
    char count[32];
    g_snprintf(count, sizeof count, "%d / %d", marked, n);
    text_draw(count, PX(PX_TITLE), X(1815), draw_middle(PX(BAR_TEXT_Y), PX(PX_TITLE)), 0, ALIGN_RIGHT, WHITE(a));

    float px = PX(PX_DIALOG), small = PX(PX_VALUE), row = PX(SELECT_ROW), top = PX(SELECT_Y);
    float info = page.notes ? M.SELECT_INFO_X : M.SELECT_INFO_ALONE, end = page.notes ? M.SELECT_NOTE_X : M.SELECT_END;
    float scroll = CLAMP(page.pos.x - (seen - 1) / 2.0f, 0, n - seen);
    for (int i = MAX(0, (int)scroll - 1); i < MIN(n, (int)scroll + fit + 2); i++) {
        const SelectRow *r = page.rows->pdata[i];
        float at = i - scroll, y = top + at * row, edge = clamp01(at + 1) * clamp01(seen - at);
        if (edge <= 0.004f)
            continue;
        bool on = page.button < 0 && i == page.sel;
        float ra = a * edge, ta = ra * (on ? 1 : 0.75f);
        draw_check(X(M.SELECT_X), y, r, ra);
        text_draw_ex(r->name, px, 1, X(M.SELECT_NAME_X), y, S(info - M.SELECT_NAME_X - 20), ALIGN_LEFT,
                     WHITE(ta), on ? draw_glow(page.moved) : 0);
        text_draw(r->info, small, X(info), y, S(end - info - 15), ALIGN_LEFT,
                  WHITE(ta));
        text_draw(r->note, small, X(M.SELECT_NOTE_X), y, S(M.SELECT_END - M.SELECT_NOTE_X), ALIGN_LEFT,
                  WHITE(ta * 0.8f));
        draw_hit(HIT_ROW, i, X(M.SELECT_X) - S(30), y - row / 2, S(M.SELECT_END - M.SELECT_X + 30), row);
    }
    if (n > fit) { /* as in the list of a dialog */
        float h = fit * row, y = top - row / 2, k = h * fit / n, x = X(M.SELECT_END + 20);
        gfx_rect(x, y, roundf(S(6)), h, WHITE(0.18f * a));
        gfx_rect(x, y + (h - k) * scroll / (n - fit), roundf(S(6)), k, WHITE(0.7f * a));
    }
    const SelectRow *now = n && page.sel < n ? page.rows->pdata[page.sel] : NULL;
    if (now && now->note)
        text_draw(now->note, small, X(M.SELECT_NAME_X), PX(SELECT_NOTE_Y), S(M.SELECT_END - M.SELECT_NAME_X),
                  ALIGN_LEFT, WHITE(0.8f * a));

    const char *label[SELECT_BUTTONS] = {tr("explore_plugin_full/msg_select_all", "Select All"),
                                         tr("explore_plugin_full/msg_deselect_all", "Clear All"),
                                         tr("explore_plugin_full/msg_ok", "OK")};
    for (int i = 0; i < SELECT_BUTTONS; i++) {
        bool on = page.button == i, off = i == SELECT_OK && page.need_one && !marked;
        float y = PX(SELECT_BUTTON_Y) + i * PX(SELECT_BUTTON_ROW), x = X(M.SELECT_BUTTON_X);
        text_draw_ex(label[i], px, 1, x, y, 0, ALIGN_CENTER, WHITE(a * (off ? 0.3f : on ? 1 : 0.55f)),
                     on && !off ? draw_glow(page.moved) : 0);
        draw_hit(HIT_BUTTON, i, x - S(110), y - S(25), S(220), S(50));
    }
    draw_hint(M.HINT_X1, B_CROSS, enter_text(), a);
    draw_hint(M.HINT_X2, B_CIRCLE, back_text(), a);
}

/* ---- one of several --------------------------------------------------- */

static void draw_choice(float a)
{
    int n = page.rows->len, fit = M.CHOICE_ROWS, seen = MIN(n, fit);
    float px = PX(PX_DIALOG), small = PX(PX_VALUE), row = PX(SELECT_ROW);
    draw_title(page.title, NULL, a);
    const Text *t = text_get(page.question, px, PX(DIALOG_W), 9, ALIGN_CENTER);
    float block = seen ? PX(DIALOG_GAP) + seen * row : 0, y0 = view.h / 2 - (t->h + block) / 2;
    gfx_tex(&t->tex, roundf(view.w / 2 - t->tex.w / 2.0f), roundf(y0 - t->pad), t->tex.w, t->tex.h, WHITE(a));
    float top = y0 + t->h + PX(DIALOG_GAP) + row / 2, l = X(960 - M.CHOICE_W / 2), w = PX(CHOICE_W);
    float scroll = CLAMP(page.pos.x - (seen - 1) / 2.0f, 0, n - seen);
    for (int i = MAX(0, (int)scroll - 1); i < MIN(n, (int)scroll + fit + 2); i++) {
        const SelectRow *r = page.rows->pdata[i];
        float at = i - scroll, y = top + at * row, edge = clamp01(at + 1) * clamp01(seen - at);
        if (edge <= 0.004f)
            continue;
        bool on = i == page.sel;
        float ra = a * edge * (on ? 1 : 0.55f), right = r->info ? text_get(r->info, small, 0, 1, ALIGN_LEFT)->w : 0;
        text_draw_ex(r->name, px, 1, l, y, w - right - S(20), ALIGN_LEFT, WHITE(ra), on ? draw_glow(page.moved) : 0);
        text_draw(r->info, small, l + w, y, 0, ALIGN_RIGHT, WHITE(ra));
        draw_hit(HIT_ROW, i, l - S(20), y - row / 2, w + S(40), row);
    }
    if (n > fit) {
        float h = fit * row, y = top - row / 2, k = h * fit / n, x = l + w + S(30);
        gfx_rect(x, y, roundf(S(6)), h, WHITE(0.18f * a));
        gfx_rect(x, y + (h - k) * scroll / (n - fit), roundf(S(6)), k, WHITE(0.7f * a));
    }
    if (n)
        text_draw(((SelectRow *)page.rows->pdata[page.sel])->note, small, view.w / 2, PX(SELECT_NOTE_Y), PX(DIALOG_W),
                  ALIGN_CENTER, WHITE(0.8f * a));
    draw_hint(M.HINT_X1, B_CROSS, enter_text(), a);
    if (page.back)
        draw_hint(M.HINT_X2, B_CIRCLE, back_text(), a);
}

/* ---- progress --------------------------------------------------------- */

/* A picture whose ends keep their shape. */
static void draw_rod(const Tex *t, float x, float y, float w, float h, float a)
{
    float end = fminf(h * t->w / t->h / 3, w / 2);
    float xs[4] = {x, x + end, x + w - end, x + w};
    for (int i = 0; i < 3; i++)
        gfx_tex_uv(t, xs[i], y, xs[i + 1] - xs[i], h, (float[4]){i / 3.0f, 0, (i + 1) / 3.0f, 1}, WHITE(a));
}

static void draw_progress(float a)
{
    const Text *t = text_get(page.title, PX(PX_DIALOG), PX(DIALOG_W), 4, ALIGN_CENTER);
    float w = PX(BAR_W), h = roundf(PX(BAR_H)), x = roundf(view.w / 2 - w / 2);
    float y = view.h / 2 - (t->h + PX(BAR_GAP) + h) / 2, bar = roundf(y + t->h + PX(BAR_GAP));
    gfx_tex(&t->tex, roundf(view.w / 2 - t->tex.w / 2.0f), roundf(y - t->pad), t->tex.w, t->tex.h, WHITE(a));
    float px = PX(PX_BAR_LABEL), label = bar - PX(BAR_LABEL_GAP) - px / 2;
    if (page.part >= 0) {
        const Tex *base = asset_tex("progress.base"), *slider = asset_tex("progress.slider");
        float part = clamp01(page.part);
        if (base && slider) {
            draw_rod(base, x, bar, w, h, a);
            if (part > 0)
                draw_rod(slider, x, bar, fmaxf(h, w * part), h, a);
        } else {
            gfx_rect(x, bar, w, h, WHITE(0.22f * a));
            gfx_rect(x, bar, w * part, h, WHITE(0.8f * a));
        }
        text_draw(page.status, px, x, label, w, ALIGN_LEFT, WHITE(a));
        char v[16];
        g_snprintf(v, sizeof v, "%d%%", (int)(part * 100));
        text_draw(v, PX(PX_VALUE), view.w / 2, bar + h + S(28), 0, ALIGN_CENTER, WHITE(a));
    } else {
        draw_spinner(view.w / 2, bar + h / 2, S(56), a);
        text_draw(page.status, px, view.w / 2, bar + S(70), w, ALIGN_CENTER, WHITE(a));
    }
    if (page.cancel)
        draw_hint(M.HINT_X2, B_CIRCLE, tr("system_plugin/msg_cancel", "Cancel"), a);
}

/* ---- text entry ------------------------------------------------------- */

/* One band of the panel: left end, middle, right end. The pictures of the
 * middle are one or two pixels wide. */
static void draw_band(int band, float y, float h, float a)
{
    float x = X(960 - M.OSK_W / 2), l = PX(OSK_LEFT), r = PX(OSK_RIGHT), w = PX(OSK_W), side = PX(OSK_SIDE_W);
    float xs[5] = {x, x + l, x + w - r, x + w, 0};
    int n = 3;
    if (band == 2) { /* with the column of keys */
        xs[2] = x + w - r - side;
        xs[3] = x + w - r;
        xs[4] = x + w;
        n = 4;
    }
    float bottom = roundf(y + h);
    y = roundf(y);
    for (int i = 0; i < n; i++) {
        char name[40];
        g_snprintf(name, sizeof name, "icons/osk_plugin.tbase%dx%d.png", band, i);
        const Tex *t = asset_tex(name);
        float from = roundf(xs[i]), to = roundf(xs[i + 1]);
        /* The picture on the right ends in the panel's shadow. */
        if (band == 2 && i == 2) {
            /* Uniform darkened backdrop covering all 4 side buttons (Delete/Shift/Symbols/OK). */
            gfx_rect(from, y, to - from, bottom - y, (Color){0.22f, 0.23f, 0.25f, 0.92f * a});
            gfx_rect(from, y, fmaxf(1, roundf(S(1))), bottom - y, BLACK(0.28f * a));
        } else if (t)
            gfx_tex_uv(t, from, y, to - from, bottom - y,
                       t->w <= 2 ? (float[4]){0.5f, 0, 0.5f, 1} : (float[4]){0, 0, 1, 1}, WHITE(a));
        else
            gfx_rect(from, y, to - from, bottom - y, (Color){0.45f, 0.46f, 0.48f, a});
    }
}

/* The part of the text around the cursor that fits. */
static void draw_input(float x, float y, float w, float a)
{
    float px = PX(PX_DIALOG);
    GString *dots = page.secret ? g_string_new(NULL) : NULL;
    size_t cursor = page.at;
    if (dots) {
        glong n = g_utf8_strlen(page.text->str, -1);
        cursor = g_utf8_strlen(page.text->str, page.at) * strlen("*");
        while (n--)
            g_string_append(dots, "*");
    }
    const char *text = dots ? dots->str : page.text->str, *from = text;
    char *before = g_strndup(text, cursor);
    const char *b = before;
    while (*b && text_get(b, px, 0, 1, ALIGN_LEFT)->w > w - S(8))
        b = g_utf8_next_char(b);
    from = text + (b - before);
    text_draw(from, px, x, y, w, ALIGN_LEFT, WHITE(a));
    float cx = x + (*b ? text_get(b, px, 0, 1, ALIGN_LEFT)->w : 0);
    g_free(before);
    if (dots)
        g_string_free(dots, TRUE);
    if (fmod(app.now - page.moved, 1) < 0.6)
        gfx_rect(roundf(cx) + 1, roundf(y - px * 0.6f), fmaxf(1, roundf(S(2))), roundf(px * 1.2f), WHITE(a));
}

static void draw_key(int row, int col, const char *text, float px, float x, float y, float w, float h, bool lit,
                     float a)
{
    bool on = page.row == row && (row == KEY_ROWS || page.col == col);
    float gap = S(3);
    if (on)
        gfx_rect(roundf(x + gap), roundf(y + gap), roundf(w - 2 * gap), roundf(h - 2 * gap), WHITE(0.35f * a));
    else if (lit)
        gfx_rect(roundf(x + gap), roundf(y + gap), roundf(w - 2 * gap), roundf(h - 2 * gap), WHITE(0.15f * a));
    text_draw_ex(text, px, 1, x + w / 2, y + h / 2, w, ALIGN_CENTER, WHITE(a), on ? draw_glow(page.moved) : 0);
    draw_hit(HIT_KEY, KEY_INDEX(row, col), x, y, w, h);
}

static void draw_search_results(float x, float y, float w, float a)
{
    if (!page.search || !page.search_hits || page.search_hits->len == 0)
        return;
    float row_h = S(42);
    float avail = view.h - y - S(24);
    int fit = MAX(1, (int)((avail - S(8)) / row_h));
    int total = (int)page.search_hits->len;
    int n = MIN(total, MIN(fit, 8));
    int start = 0;
    if (page.search_sel >= n)
        start = page.search_sel - n + 1;
    if (start + n > total)
        start = MAX(0, total - n);
    float total_h = n * row_h + S(8);
    gfx_rect(roundf(x), roundf(y), roundf(w), roundf(total_h), (Color){0.08f, 0.09f, 0.11f, 0.88f * a});
    for (int i = 0; i < n; i++) {
        int idx = start + i;
        DesktopApp *da = page.search_hits->pdata[idx];
        float ry = y + S(4) + i * row_h;
        bool on = (idx == page.search_sel);
        if (on)
            gfx_rect(roundf(x + S(8)), roundf(ry + S(2)), roundf(w - S(16)), roundf(row_h - S(4)),
                     WHITE(0.24f * a));
        float icon_sz = S(26);
        if (da->icon && *da->icon) {
            IconRef ref = {IMG_THEME, da->icon, "app", false};
            image_draw(&ref, x + S(30), ry + row_h * 0.5f, icon_sz, WHITE(a), 0);
        } else {
            image_draw_builtin("app", x + S(30), ry + row_h * 0.5f, icon_sz, WHITE(a), 0);
        }
        text_draw(da->name, PX(PX_DIALOG), x + S(54), ry + row_h * 0.5f, w - S(76), ALIGN_LEFT,
                  WHITE(on ? a : 0.78f * a));
        draw_hit(HIT_ROW, idx, x, ry, w, row_h);
    }
}

static void draw_text_entry(float a)
{
    bool show_osk = (app.hints != HINT_KEYS);
    gfx_rect(-view.ox, -view.oy, view.w + 2 * view.ox, view.h + 2 * view.oy, BLACK(M.OSK_VEIL * a));
    const float h[5] = {PX(OSK_HEAD_H), PX(OSK_INPUT_H), PX(OSK_KEYS_H), PX(OSK_SPACE_H), PX(OSK_FOOT_H)};
    float y[5] = {0};
    float at = show_osk ? (view.h / 2 + S(M.OSK_TOP - 540 - (page.search ? 60 : 0))) : (view.h * 0.22f);
    for (int i = 0; i < 5; i++) {
        if (!show_osk && (i == 2 || i == 3)) {
            y[i] = at;
            continue;
        }
        y[i] = at;
        draw_band(i, at, h[i], a);
        at += h[i];
    }
    float x = X(960 - M.OSK_W / 2), left = x + PX(OSK_LEFT);
    const Tex *pencil = asset_tex("icons/osk_plugin.osk_icon.png");
    if (pencil)
        gfx_tex(pencil, roundf(x + S(9)), roundf(y[0] + S(6)), S(28), S(32), WHITE(a));
    text_draw(page.title, PX(PX_DIALOG), x + S(44), y[0] + h[0] / 2, PX(OSK_W) - S(80), ALIGN_LEFT, WHITE(a));
    draw_input(x + S(20), y[1] + h[1] / 2, PX(OSK_W) - S(50), a);

    if (show_osk) {
        float side = PX(OSK_SIDE_W), w = (PX(OSK_W) - PX(OSK_LEFT) - PX(OSK_RIGHT) - side) / KEY_COLS, k = h[2] / KEY_ROWS;
        for (int r = 0; r < KEY_ROWS; r++) {
            for (int c = 0; c < KEY_COLS; c++) {
                char label[8];
                key_label(r, c, label);
                draw_key(r, c, label, PX(PX_ITEM), left + c * w, y[2] + r * k, w, k, false, a);
            }
            draw_key(r, KEY_COLS, key_name(r), PX(PX_DIALOG), left + KEY_COLS * w, y[2] + r * k, side, k,
                     r == KEY_SHIFT && page.shift, a);
        }
        draw_key(KEY_ROWS, 0, "Space", PX(PX_VALUE), left, y[3], KEY_COLS * w + side, h[3], false, a);
    }

    if (page.search) {
        draw_search_results(x + PX(OSK_LEFT), at + S(4), PX(OSK_W) - PX(OSK_LEFT) - PX(OSK_RIGHT), a);
        float hx = x + PX(OSK_W) + S(44);
        float step = S(48);
        if (show_osk) {
            float hy = y[2] + (h[2] - 3 * step) / 2;
            draw_hint_at(hx, hy + 0 * step, B_SQUARE, "Delete", a);
            draw_hint_at(hx, hy + 1 * step, B_CROSS, "Select", a);
            draw_hint_at(hx, hy + 2 * step, B_CIRCLE, back_text(), a);
            draw_hint_at(hx, hy + 3 * step, B_TRIANGLE, "Space", a);
        } else {
            float hy = y[1] + h[1] / 2 - step * 0.5f;
            draw_hint_at(hx, hy, B_CROSS, "Launch", a);
            draw_hint_at(hx, hy + step, B_CIRCLE, back_text(), a);
        }
    } else {
        if (show_osk) {
            draw_hint(133, B_SQUARE, "Delete", a);
            draw_hint(1700, B_TRIANGLE, "Space", a);
        }
        draw_hint(M.HINT_X1, B_CROSS, show_osk ? "Select" : enter_text(), a);
        draw_hint(M.HINT_X2, B_CIRCLE, back_text(), a);
    }
}

static void draw_clock_arrow(float cx, float cy, bool up, float a)
{
    const Tex *tex = asset_tex(up ? "arrow.up" : "arrow.down");
    float d = PX(ARROW) * 1.15f;
    if (tex)
        gfx_tex(tex, roundf(cx - d / 2), roundf(cy - d / 2), roundf(d), roundf(d), WHITE(a));
    else
        image_draw_builtin("arrow-left", cx, cy, d, WHITE(a), up ? (float)M_PI / 2 : -(float)M_PI / 2);
}

static void draw_clock(float a)
{
    draw_title(page.title, NULL, a);
    text_draw(tr("sysconf_plugin/msg_datetime_set", "Set the time and date."),
              PX(PX_DIALOG), view.w / 2, view.h / 2 - S(150), PX(DIALOG_W), ALIGN_CENTER, WHITE(a));
    bool h24 = status_24h();
    const char *o = status_date_order();
    int n = h24 ? 5 : 6;
    char buf[6][16];
    float fw[6];
    float px = PX(PX_ITEM) * 1.45f;
    for (int i = 0; i < n; i++) {
        char role = i < 3 ? (o[i] == 'y' ? 'Y' : o[i] == 'm' ? 'M' : 'D')
                          : (i == 3 ? 'h' : i == 4 ? 'm' : 'a');
        if (role == 'Y')
            g_snprintf(buf[i], sizeof buf[i], "%04d", page.clk_year);
        else if (role == 'M')
            g_snprintf(buf[i], sizeof buf[i], "%02d", page.clk_month);
        else if (role == 'D')
            g_snprintf(buf[i], sizeof buf[i], "%02d", page.clk_day);
        else if (role == 'h')
            g_snprintf(buf[i], sizeof buf[i], "%02d", h24 ? page.clk_hour : ((page.clk_hour % 12) ? page.clk_hour % 12 : 12));
        else if (role == 'm')
            g_snprintf(buf[i], sizeof buf[i], "%02d", page.clk_min);
        else
            g_snprintf(buf[i], sizeof buf[i], "%s", page.clk_hour < 12 ? tr("sysconf_plugin/msg_am", "AM") : tr("sysconf_plugin/msg_pm", "PM"));
        fw[i] = text_get(buf[i], px, 0, 1, ALIGN_LEFT)->w + S(26);
    }
    const char *sep[5] = {"/", "/", "", ":", ""};
    float gap[5] = {S(18), S(18), S(60), S(18), S(24)};
    float total = 0;
    for (int i = 0; i < n; i++) {
        total += fw[i];
        if (i + 1 < n)
            total += gap[i];
    }
    float x = view.w / 2 - total / 2, cy = view.h / 2;
    for (int i = 0; i < n; i++) {
        float cx = x + fw[i] / 2;
        bool on = i == page.clk_field;
        text_draw_ex(buf[i], px, 1, cx, cy, 0, ALIGN_CENTER,
                     WHITE(a * (on ? 1.0f : 0.62f)), on ? draw_glow(page.moved) : 0);
        draw_hit(HIT_BUTTON, i, x, cy - S(42), fw[i], S(84));
        if (on) {
            float ay = S(58);
            draw_clock_arrow(cx, cy - ay, true, a);
            draw_clock_arrow(cx, cy + ay, false, a);
            draw_hit(HIT_BUTTON, 100, x, cy - ay - S(26), fw[i], S(52));
            draw_hit(HIT_BUTTON, 101, x, cy + ay - S(26), fw[i], S(52));
        }
        x += fw[i];
        if (i + 1 < n) {
            if (sep[i][0])
                text_draw(sep[i], px, x + gap[i] / 2, cy, 0, ALIGN_CENTER, WHITE(a * 0.65f));
            x += gap[i];
        }
    }
    draw_hint(M.HINT_X1, B_CROSS, enter_text(), a);
    draw_hint(M.HINT_X2, B_CIRCLE, back_text(), a);
}

void page_draw(float a)
{
    a *= smooth01(page.show.x);
    if (a <= 0.004f)
        return;
    ui.n_hits = 0; /* the menu behind is out of reach */
    if (page.kind == PAGE_TEXT) {
        draw_text_entry(a);
        return;
    }
    draw_bars(a);
    if (page.open)
        a *= smooth01((float)(app.now - page.opened - M.DIALOG_TEXT_AT_S) / 0.15f);
    if (page.kind == PAGE_SELECT)
        draw_select(a);
    else if (page.kind == PAGE_CHOICE)
        draw_choice(a);
    else if (page.kind == PAGE_CLOCK)
        draw_clock(a);
    else
        draw_progress(a);
}
