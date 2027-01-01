#include "notify.h"
#include "musicplayer.h"
#include "boot.h"
#include "gameboot.h"
#include "pages.h"
#include "setup.h"
#include "ui.h"
#include "audio.h"
#include "ui_state.h"
#include <string.h>

UI ui;

/* ---- items and columns ------------------------------------------------ */

static void item_free(void *p)
{
    Item *it = p;
    g_free(it->key);
    g_free(it->title);
    g_free(it->sub);
    g_free(it->value);
    g_free(it->icon.name);
    g_free(it->arg);
    g_free(it);
}

static void level_free(void *p)
{
    Level *l = p;
    g_ptr_array_free(l->items, TRUE);
    g_free(l->key);
    g_free(l->title);
    g_free(l->arg);
    g_free(l);
}

static Level *level_new(const char *key, const char *title, Populate p, const char *arg)
{
    Level *l = g_new0(Level, 1);
    l->key = g_strdup(key);
    l->title = g_strdup(title);
    l->arg = g_strdup(arg);
    l->populate = p;
    l->items = g_ptr_array_new_with_free_func(item_free);
    return l;
}

void ui_init(void)
{
    ui.cats = g_ptr_array_new_with_free_func(level_free);
    ui.stack = g_ptr_array_new_with_free_func(level_free);
    ui.panel.entries = g_ptr_array_new();
    ui.dlg.lines = g_ptr_array_new_with_free_func(g_free);
    spring_set(&ui.cat_pos, 0, M.MS_CATEGORY);
    spring_set(&ui.depth_pos, 0, M.MS_DEPTH);
    spring_set(&ui.visible, 1, M.MS_VISIBLE);
    spring_set(&ui.panel.show, 0, M.MS_PANEL);
    spring_set(&ui.panel.pos, 0, M.MS_ITEM);
    spring_set(&ui.panel.bar, 0, M.MS_ITEM);
    spring_set(&ui.dlg.show, 0, M.MS_DIALOG);
}

Level *ui_add_category(const char *key, const char *title, const char *icon, Populate p)
{
    Level *l = level_new(key, title, p, NULL);
    l->icon = icon;
    g_ptr_array_add(ui.cats, l);
    p(l);
    return l;
}

Item *ui_item(Level *l, const char *key, const char *title, const char *sub)
{
    Item *it = g_new0(Item, 1);
    it->key = g_strdup(key);
    it->title = g_strdup(title ? title : "");
    it->sub = g_strdup(sub);
    g_ptr_array_add(l->items, it);
    return it;
}

void item_icon(Item *it, ImgKind kind, const char *name, const char *fallback)
{
    g_free(it->icon.name);
    it->icon = (IconRef){.kind = kind, .name = g_strdup(name), .fallback = fallback};
}

void ui_note(Level *l, const char *text)
{
    ui_item(l, "note", text, NULL)->dim = true;
}

Level *ui_level(void)
{
    return ui.depth ? ui.stack->pdata[ui.depth - 1] : ui.cats->pdata[ui.cat];
}

Item *ui_selected(void)
{
    Level *l = ui_level();
    return l->items->len ? l->items->pdata[l->sel] : NULL;
}

const char *ui_selected_key(void)
{
    Item *it = ui_selected();
    return it ? it->key : NULL;
}

void ui_push(const char *key, const char *title, Populate p, const char *arg)
{
    /* A column that is still sliding out makes room at once. */
    g_ptr_array_set_size(ui.stack, ui.depth);
    Level *l = level_new(key, title, p, arg);
    g_ptr_array_add(ui.stack, l);
    ui.depth++;
    ui.depth_pos.to = ui.depth;
    ui.moved_at = app.now;
    p(l);
}

void ui_pop(void)
{
    if (!ui.depth)
        return;
    ui.depth--;
    ui.depth_pos.to = ui.depth;
    ui.moved_at = app.now;
}

void ui_pop_to(int depth)
{
    while (ui.depth > depth)
        ui_pop();
}

static void rebuild(Level *l)
{
    Item *cur = l->items->len ? l->items->pdata[l->sel] : NULL;
    char *key = cur ? g_strdup(cur->key) : NULL;
    int old = l->sel;
    g_ptr_array_set_size(l->items, 0);
    l->populate(l);
    int n = l->items->len;
    l->sel = CLAMP(old, 0, MAX(0, n - 1));
    for (int i = 0; i < n && key; i++)
        if (!g_strcmp0(((Item *)l->items->pdata[i])->key, key))
            l->sel = i;
    if (l->sel != old) { /* items were added above: no scrolling for that */
        l->pos += l->sel - old;
    }
    g_free(key);
}

void ui_rebuild(const char *prefix)
{
    for (unsigned i = 0; i < ui.cats->len; i++) {
        Level *l = ui.cats->pdata[i];
        if (g_str_has_prefix(l->key, prefix))
            rebuild(l);
    }
    for (int i = 0; i < ui.depth; i++) {
        Level *l = ui.stack->pdata[i];
        if (g_str_has_prefix(l->key, prefix))
            rebuild(l);
    }
}

void ui_select_category(const char *key, const char *item_key)
{
    /* Inside a folder the columns below keep their place: the selected item of
     * each is the parent shown beside the open one. */
    if (ui.depth)
        return;
    for (unsigned i = 0; i < ui.cats->len; i++) {
        Level *l = ui.cats->pdata[i];
        if (strcmp(l->key, key))
            continue;
        ui.cat = i;
        ui.cat_pos.to = i;
        for (unsigned k = 0; item_key && k < l->items->len; k++)
            if (!g_strcmp0(((Item *)l->items->pdata[k])->key, item_key))
                l->sel = k;
    }
}

void ui_select_item(const char *level_key, const char *item_key)
{
    for (int i = 0; i < ui.depth; i++) {
        Level *l = ui.stack->pdata[i];
        for (unsigned k = 0; !strcmp(l->key, level_key) && k < l->items->len; k++)
            if (!g_strcmp0(((Item *)l->items->pdata[k])->key, item_key))
                l->sel = k;
    }
}

bool ui_level_open(const char *prefix)
{
    return g_str_has_prefix(ui_level()->key, prefix);
}

const char *ui_category_key(void)
{
    return ((Level *)ui.cats->pdata[ui.cat])->key;
}

/* ---- side panel ------------------------------------------------------- */

int panel_rows(void) { return ui.panel.entries->len; }

void panel_begin(const char *title)
{
    Panel *p = &ui.panel;
    for (unsigned i = 0; i < p->entries->len; i++) {
        PanelEntry *e = p->entries->pdata[i];
        g_free(e->label);
        g_free(e->arg);
        g_free(e);
    }
    g_ptr_array_set_size(p->entries, 0);
    g_free(p->title);
    p->title = g_strdup(title);
    p->sel = 0;
    p->slider = false;
}

void panel_add(const char *label, bool checked, PanelFn fn, const char *arg, int num)
{
    PanelEntry *e = g_new0(PanelEntry, 1);
    *e = (PanelEntry){.label = g_strdup(label), .arg = g_strdup(arg), .checked = checked,
                      .fn = fn, .num = num};
    if (checked)
        ui.panel.sel = ui.panel.entries->len;
    g_ptr_array_add(ui.panel.entries, e);
}

void panel_swatch(float r, float g, float b)
{
    PanelEntry *e = ui.panel.entries->pdata[ui.panel.entries->len - 1];
    e->swatch = true;
    e->r = r, e->g = g, e->b = b;
}

void panel_show(void)
{
    if (!ui.panel.entries->len && !ui.panel.slider)
        return;
    ui.panel.open = true;
    ui.panel.options = false;
    ui.panel.show.to = 1;
    spring_set(&ui.panel.pos, ui.panel.sel, M.MS_ITEM);
}

void panel_slider(const char *title, const char *icon, int value, int min, int step, PanelFn fn)
{
    panel_begin(title);
    Panel *p = &ui.panel;
    p->slider = true;
    p->icon = icon;
    p->value = value;
    p->min = min;
    p->step = step;
    p->fn = fn;
    spring_set(&p->bar, value / 100.0f, M.MS_ITEM);
    panel_show();
}

static void panel_close(void)
{
    ui.panel.open = false;
    ui.panel.show.to = 0;
}

bool ui_leave(bool (*gone)(const Level *l, const char *arg), const char *arg)
{
    for (int i = 0; i < ui.depth; i++) {
        if (!gone(ui.stack->pdata[i], arg))
            continue;
        ui_pop_to(i);
        panel_close(); /* it was about something in there */
        return true;
    }
    return false;
}

bool ui_idle(void)
{
    return app.mode == MODE_HOME && !boot_locked() && !app.running && !ui.launching && !gameboot_running() &&
           !ui.depth && !ui.dlg.open && !ui.panel.open && !page_open() && !setup_running();
}

bool ui_menu_free(void)
{
    return app.mode != MODE_HIDDEN && !boot_locked() && !ui.launching && !gameboot_running() && !ui.dlg.open &&
           !ui.panel.open && !page_open() && !setup_running();
}

static void slider_set(int v)
{
    Panel *p = &ui.panel;
    v = CLAMP(v, p->min, 100);
    if (v == p->value)
        return;
    p->value = v;
    p->bar.to = v / 100.0f;
    audio_play(SND_CURSOR);
    p->fn(NULL, v);
}

static void panel_button(Button b)
{
    Panel *p = &ui.panel;
    int n = panel_rows();
    if (p->slider) {
        if (b == B_UP || b == B_RIGHT)
            slider_set(p->value + p->step);
        else if (b == B_DOWN || b == B_LEFT)
            slider_set(p->value - p->step);
        else if (b == B_CROSS || b == B_CIRCLE || b == B_TRIANGLE) {
            audio_play(b == B_CROSS ? SND_DECIDE : SND_CANCEL);
            panel_close();
        }
        return;
    }
    switch (b) {
    case B_UP:
    case B_DOWN: {
        int to = CLAMP(p->sel + (b == B_UP ? -1 : 1), 0, n - 1);
        if (to != p->sel)
            audio_play(SND_CURSOR);
        p->sel = to;
        p->pos.to = to;
        break;
    }
    case B_CROSS: {
        PanelEntry *e = p->entries->pdata[p->sel];
        PanelFn fn = e->fn;
        char *arg = g_strdup(e->arg);
        int num = e->num;
        audio_play(SND_DECIDE);
        panel_close();
        if (fn) /* may open another panel */
            fn(arg, num);
        g_free(arg);
        break;
    }
    case B_CIRCLE:
    case B_TRIANGLE:
    case B_LEFT:
        audio_play(SND_CANCEL);
        panel_close();
        break;
    default:
        break;
    }
}

/* ---- dialogs ---------------------------------------------------------- */

static void dialog_begin(DialogKind kind, const char *title, const char *body)
{
    Dialog *d = &ui.dlg;
    g_free(d->title);
    g_free(d->body);
    g_free(d->yes);
    g_free(d->arg);
    d->title = g_strdup(title);
    d->body = g_strdup(body);
    d->yes = d->arg = NULL;
    d->icon = NULL;
    d->fn = NULL;
    d->kind = kind;
    d->scroll = 0;
    d->sel = 1;
    d->opened = app.now;
    g_ptr_array_set_size(d->lines, 0);
    d->open = true;
    d->show.to = 1;
    d->show.rate = ease_rate(M.MS_DIALOG);
}

void dialog_message(const char *title, const char *body) { dialog_begin(DLG_MESSAGE, title, body); }
void dialog_busy(const char *body) { dialog_begin(DLG_BUSY, NULL, body); }
bool ui_dialog_open(void) { return ui.dlg.open; }
bool dialog_is_busy(void) { return ui.dlg.open && ui.dlg.kind == DLG_BUSY; }

static bool capturing;

void dialog_capture(const char *body)
{
    dialog_begin(DLG_BUSY, NULL, body);
    capturing = true;
}

/* The captured key also arrives as a normal key press, perhaps only now. */
static double deaf_until;

bool dialog_capturing(void) { return capturing; }

void dialog_capture_done(void)
{
    capturing = false;
    deaf_until = app.now + 0.4;
}

void dialog_confirm(const char *title, const char *body, const char *yes, PanelFn fn,
                    const char *arg, int num)
{
    dialog_begin(DLG_CONFIRM, title, body);
    ui.dlg.yes = g_strdup(yes);
    ui.dlg.fn = fn;
    ui.dlg.arg = g_strdup(arg);
    ui.dlg.num = num;
}

void dialog_info(const char *title, const char *icon)
{
    dialog_begin(DLG_INFO, title, NULL);
    ui.dlg.icon = icon;
}

void dialog_line(const char *key, const char *value)
{
    if (!value || !*value) /* nothing is made up: unknown means not shown */
        return;
    g_ptr_array_add(ui.dlg.lines, g_strdup(key));
    g_ptr_array_add(ui.dlg.lines, g_strdup(value));
}

void dialog_close(void)
{
    ui.dlg.open = false;
    ui.dlg.show.to = 0;
    ui.dlg.show.rate = ease_rate(200);
}

static void dialog_button(Button b)
{
    Dialog *d = &ui.dlg;
    if (capturing && !app.offscreen)
        return;
    if (d->kind == DLG_BUSY) {
        /* The work goes on; the user is not held up by it. */
        if (b == B_CIRCLE) {
            audio_play(SND_CANCEL);
            dialog_close();
        }
        return;
    }
    if (d->kind == DLG_CONFIRM && (b == B_LEFT || b == B_RIGHT || b == B_UP || b == B_DOWN)) {
        int to = b == B_LEFT || b == B_UP ? 0 : 1;
        if (to != d->sel)
            audio_play(SND_CURSOR);
        d->sel = to;
        d->opened = app.now;
        return;
    }
    if (d->kind == DLG_INFO && (b == B_UP || b == B_DOWN)) {
        int n = d->lines->len / 2;
        d->scroll = CLAMP(d->scroll + (b == B_UP ? -1 : 1), 0, MAX(0, n - 10));
        return;
    }
    if (b == B_CROSS) {
        bool yes = d->kind == DLG_CONFIRM && d->sel == 0;
        PanelFn fn = d->fn;
        char *arg = g_strdup(d->arg);
        audio_play(yes || d->kind != DLG_CONFIRM ? SND_DECIDE : SND_CANCEL);
        dialog_close();
        if (yes && fn)
            fn(arg, d->num);
        g_free(arg);
    } else if (b == B_CIRCLE) {
        audio_play(SND_CANCEL);
        dialog_close();
    }
}

/* ---- launching -------------------------------------------------------- */

void ui_launching(const char *name)
{
    char *old = ui.launching;
    if (!ui.launching)
        ui.launched_at = app.now;
    ui.launching = g_strdup(name);
    g_free(old);
    /* Without the manager protocol nobody tells us when the window is up. */
    ui.launch_until = app.now + (app.have_manager ? M.LAUNCH_WAIT_S : 3);
}

void ui_launch_done(void)
{
    g_clear_pointer(&ui.launching, g_free);
    gameboot_stop();
}

/* ---- input ------------------------------------------------------------ */

/* A held key speeds up [measured: vsh.self 0x3b6e7c]: every ten rows the step
 * grows by one, and each move gets less time. */
static int held_rows;

static float scroll_ms(int rows)
{
    return 1420 / ((rows % 10) * 0.1f + rows / 10 + 1 + 3.75f);
}

unsigned ui_repeat_ms(void) { return CLAMP(0.3f * scroll_ms(held_rows), 18, 64); }

static void move_item(int by)
{
    Level *l = ui_level();
    int n = l->items->len;
    int to = n ? CLAMP(l->sel + by, 0, n - 1) : 0;
    if (to == l->sel)
        return;
    l->sel = to;
    ui.moved_at = app.now;
    audio_play(SND_CURSOR);
}

static void move_category(int by, bool repeat)
{
    int to = CLAMP(ui.cat + by, 0, (int)ui.cats->len - 1);
    (void)repeat;
    if (to == ui.cat)
        return;
    ui.cat = to;
    ui.cat_pos.to = to;
    ui.moved_at = app.now;
    audio_play(SND_CATEGORY);
}

bool ui_typing(void)
{
    return app.mode != MODE_HIDDEN && page_wants_text() && !ui.dlg.open && !ui.launching;
}

void ui_button(Button b, bool repeat)
{
    if (app.mode == MODE_HIDDEN || app.now < deaf_until)
        return;
    if (b == B_SPACE) {
        const Item *on = ui.dlg.open || ui.panel.open || page_open() ? NULL : ui_selected();
        b = on && on->options ? B_TRIANGLE : on && on->square ? B_SQUARE : B_CROSS;
    }
    if (musicplayer_open()) {
        musicplayer_button(b, repeat);
        return;
    }
    if (ui.launching) {
        if (b == B_CIRCLE && !repeat && !gameboot_locked()) /* stop waiting; the app is not killed */
            ui_launch_done();
        return;
    }
    /* Only movement repeats while a key is held. */
    if (repeat && (b == B_CROSS || b == B_CIRCLE || b == B_TRIANGLE))
        return;
    if (ui.dlg.open) {
        dialog_button(b);
        return;
    }
    if (ui.panel.open) {
        panel_button(b);
        return;
    }
    if (page_open()) {
        page_button(b, repeat);
        return;
    }
    if (setup_running()) /* between two of its pages */
        return;
    Item *it = ui_selected();
    int step = repeat ? held_rows / 10 + 1 : 1;
    held_rows = repeat && (b == B_UP || b == B_DOWN) ? held_rows + step : 0;
    switch (b) {
    case B_UP: move_item(-step); break;
    case B_DOWN: move_item(step); break;
    case B_PAGE_UP: move_item(-6); break;
    case B_PAGE_DOWN: move_item(6); break;
    case B_LEFT:
        if (!ui.depth) {
            move_category(-1, repeat);
        } else if (!repeat) {
            audio_play(SND_CANCEL);
            ui_pop();
        }
        break;
    case B_RIGHT:
        if (!ui.depth) {
            move_category(1, repeat);
        } else if (!repeat && it && it->submenu && it->activate) {
            audio_play(SND_DECIDE);
            it->activate(it);
        }
        break;
    case B_CROSS:
        if (it && it->activate) {
            audio_play(SND_DECIDE);
            it->activate(it);
        }
        break;
    case B_CIRCLE:
        if (ui.depth) {
            audio_play(SND_CANCEL);
            ui_pop();
        } else if (app.mode == MODE_OVERLAY) {
            audio_play(SND_CANCEL);
            app_set_mode(MODE_HIDDEN);
        }
        break;
    case B_TRIANGLE:
        if (it && it->options) {
            panel_begin(it->title);
            it->options(it);
            if (panel_rows()) {
                audio_play(SND_OPTION);
                ui.panel.sel = 0;
                panel_show();
                ui.panel.options = true;
            }
        }
        break;
    case B_SQUARE:
        if (it && it->square && !repeat) {
            audio_play(SND_OPTION);
            it->square(it);
        }
        break;
    case B_START:
    case B_SPACE:
    case B_NONE:
        break;
    }
}

void ui_click(float x, float y, int button)
{
    if (button == 2) {
        ui_button(B_CIRCLE, false);
        return;
    }
    /* Topmost first: the last thing drawn is on top. */
    const Hit *h = NULL;
    for (int i = ui.n_hits - 1; i >= 0 && !h; i--) {
        const Hit *k = &ui.hits[i];
        if (x >= k->x && x < k->x + k->w && y >= k->y && y < k->y + k->h)
            h = k;
    }
    if (ui.dlg.open) {
        if (h && h->kind == HIT_DIALOG) {
            ui.dlg.sel = h->index;
            ui_button(B_CROSS, false);
        } else if (button == 1 || ui.dlg.kind != DLG_CONFIRM) {
            ui_button(B_CIRCLE, false);
        }
        return;
    }
    if (ui.panel.open) {
        if (h && h->kind == HIT_PANEL) {
            ui.panel.sel = h->index;
            ui.panel.pos.to = h->index;
            ui_button(B_CROSS, false);
        } else if (h && h->kind == HIT_SLIDER) {
            slider_set((int)lroundf((x - h->x) / h->w * 100));
        } else {
            ui_button(B_CIRCLE, false);
        }
        return;
    }
    if (page_open()) {
        if (button == 1)
            ui_button(B_CIRCLE, false);
        else if (h)
            page_click(h->kind, h->index);
        return;
    }
    if (!h || setup_running())
        return;
    if (h->kind == HIT_CRUMB) {
        ui_button(B_CIRCLE, false);
    } else if (h->kind == HIT_CATEGORY) {
        if (h->index != ui.cat)
            move_category(h->index - ui.cat, false);
    } else if (h->kind == HIT_ITEM) {
        Level *l = ui_level();
        if (h->index != l->sel)
            move_item(h->index - l->sel);
        else if (button == 0)
            ui_button(B_CROSS, false);
        if (button == 1)
            ui_button(B_TRIANGLE, false);
    }
}

void ui_wheel(int steps)
{
    for (int i = 0; i < ABS(steps) && i < 8; i++)
        ui_button(steps < 0 ? B_UP : B_DOWN, false);
}

/* ---- every frame ------------------------------------------------------ */

static void step_level(Level *l, float dt)
{
    Spring s = {l->pos, l->sel, ease_rate(held_rows ? scroll_ms(held_rows) : M.MS_ITEM)};
    spring_step(&s, dt);
    l->pos = s.x;
}

void ui_step(float dt)
{
    spring_step(&ui.cat_pos, dt);
    spring_step(&ui.depth_pos, dt);
    spring_step(&ui.visible, dt);
    spring_step(&ui.panel.show, dt);
    ui.panel.fade = clamp01(ui.panel.fade + (ui.panel.open ? dt : -dt) * 1000 / M.MS_PANEL);
    spring_step(&ui.panel.pos, dt);
    spring_step(&ui.panel.bar, dt);
    spring_step(&ui.dlg.show, dt);
    page_step(dt);
    for (unsigned i = 0; i < ui.cats->len; i++)
        step_level(ui.cats->pdata[i], dt);
    for (unsigned i = 0; i < ui.stack->len; i++)
        step_level(ui.stack->pdata[i], dt);
    if (spring_done(&ui.depth_pos) && (int)ui.stack->len > ui.depth)
        g_ptr_array_set_size(ui.stack, ui.depth);
    if (ui.launching && app.now > ui.launch_until) {
        if (app.have_manager) { /* say why the menu is back */
            char *text = g_strdup_printf("%s has not opened a window yet. It may still be starting; "
                                         "the first time can take several minutes.", ui.launching);
            notify("info", text);
            g_free(text);
        }
        ui_launch_done();
    }
}

void ui_mode_changed(Mode mode)
{
    ui.visible.to = mode == MODE_HIDDEN ? 0 : 1;
    if (mode == MODE_HIDDEN) {
        panel_close();
        dialog_close();
        page_hidden();
        ui_launch_done();
    }
}
