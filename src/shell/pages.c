#include "apps.h"
#include "audio.h"
#include "pages_state.h"
#include "setup.h"
#include "status.h"
#include "ui_state.h"
#include "util.h"
#include <string.h>

#define NAME_BYTES 255 /* the longest file name */

Page page;

static void row_free(void *p)
{
    SelectRow *r = p;
    g_free(r->name);
    g_free(r->info);
    g_free(r->note);
    g_free(r->arg);
    g_free(r);
}

static void begin(PageKind kind, const char *title, const char *arg)
{
    if (!page.rows) {
        page.rows = g_ptr_array_new_with_free_func(row_free);
        page.text = g_string_new(NULL);
        spring_set(&page.show, 0, M.MS_DIALOG);
        spring_set(&page.pos, 0, M.MS_ITEM);
    }
    char *t = g_strdup(title), *a = g_strdup(arg); /* they may belong to the page before */
    g_free(page.title);
    g_free(page.arg);
    page.title = t;
    page.arg = a;
    g_clear_pointer(&page.status, g_free);
    g_ptr_array_set_size(page.rows, 0);
    page.kind = kind;
    page.open = false;
    page.cancel = page.back = NULL;
    page.secret = false;
    page.search = false;
    page.search_sel = 0;
    if (page.search_hits)
        g_ptr_array_set_size(page.search_hits, 0);
    page.deaf_until = 0;
}

static void show(void)
{
    page.open = true;
    page.opened = page.moved = app.now;
    page.show.to = 1;
    page.show.rate = ease_rate(M.MS_DIALOG);
}

bool page_open(void) { return page.open; }

void page_close(void)
{
    page.open = false;
    page.show.to = 0;
    page.show.rate = ease_rate(200);
}

float page_covers(void) { return setup_running() ? 1 : page.kind == PAGE_TEXT ? 0 : smooth01(page.show.x); }

void page_step(float dt)
{
    spring_step(&page.show, dt);
    spring_step(&page.pos, dt);
}

void page_hidden(void)
{
    /* Work goes on; a question is not kept for later. */
    if (page.open && page.kind != PAGE_PROGRESS)
        page_close();
}

/* ---- list with check marks -------------------------------------------- */

void select_begin(const char *title, bool need_one, SelectDone done, const char *arg)
{
    begin(PAGE_SELECT, title, arg);
    page.need_one = need_one;
    page.select_done = done;
    page.sel = 0;
    page.button = -1;
    page.notes = false;
}

void select_add(const char *name, const char *info, const char *note, const char *arg, bool on)
{
    SelectRow *r = g_new0(SelectRow, 1);
    *r = (SelectRow){g_strdup(name), g_strdup(info), g_strdup(note), g_strdup(arg), on, -100};
    g_ptr_array_add(page.rows, r);
    page.notes |= note != NULL;
}

void select_show(const char *cursor, bool unasked)
{
    if (!page.rows->len)
        return;
    for (unsigned i = 0; cursor && i < page.rows->len; i++)
        if (!g_strcmp0(((SelectRow *)page.rows->pdata[i])->arg, cursor))
            page.sel = i;
    spring_set(&page.pos, page.sel, M.MS_ITEM);
    show();
    if (unasked)
        page.deaf_until = app.now + 0.7;
}

bool select_is(SelectDone done, const char *arg)
{
    return page.open && page.kind == PAGE_SELECT && page.select_done == done && !g_strcmp0(page.arg, arg);
}

int select_marked(void)
{
    int n = 0;
    for (unsigned i = 0; i < page.rows->len; i++)
        n += ((SelectRow *)page.rows->pdata[i])->on;
    return n;
}

static void mark(SelectRow *r, bool on)
{
    if (r->on != on)
        r->changed = app.now;
    r->on = on;
}

static void select_ok(void)
{
    GPtrArray *rows = page.rows; /* done may open the next page */
    char *arg = g_strdup(page.arg);
    page.rows = g_ptr_array_new_with_free_func(row_free);
    page_close();
    page.select_done(rows, arg);
    g_ptr_array_free(rows, TRUE);
    g_free(arg);
}

static void select_move(int by)
{
    int n = page.rows->len, *at = page.button < 0 ? &page.sel : &page.button;
    int to = CLAMP(*at + by, 0, (page.button < 0 ? n : SELECT_BUTTONS) - 1);
    if (to == *at)
        return;
    *at = to;
    page.pos.to = page.sel;
    page.moved = app.now;
    audio_play(SND_CURSOR);
}

static void select_side(int button)
{
    if ((page.button < 0) == (button < 0))
        return;
    page.button = button;
    page.moved = app.now;
    audio_play(SND_CURSOR);
}

static void select_button(Button b, int step)
{
    switch (b) {
    case B_UP: select_move(-step); break;
    case B_DOWN: select_move(step); break;
    case B_PAGE_UP: select_move(-10); break;
    case B_PAGE_DOWN: select_move(10); break;
    case B_LEFT: select_side(-1); break;
    case B_RIGHT: select_side(SELECT_OK); break;
    case B_CROSS:
        if (page.button < 0) {
            SelectRow *r = page.rows->pdata[page.sel];
            mark(r, !r->on);
        } else if (page.button != SELECT_OK) {
            for (unsigned i = 0; i < page.rows->len; i++)
                mark(page.rows->pdata[i], page.button == SELECT_ALL);
        } else if (page.need_one && !select_marked()) {
            break;
        } else {
            audio_play(SND_DECIDE);
            select_ok();
            break;
        }
        audio_play(SND_DECIDE);
        break;
    case B_CIRCLE:
        audio_play(SND_CANCEL);
        page_close();
        break;
    default: break;
    }
}

/* ---- one of several --------------------------------------------------- */

void choice_begin(const char *title, const char *text, ChoiceDone done, void (*back)(void))
{
    char *t = g_strdup(text);
    begin(PAGE_CHOICE, title, NULL);
    g_free(page.question);
    page.question = t;
    page.choice_done = done;
    page.back = back;
    page.sel = 0;
}

void choice_add(const char *name, const char *info, const char *note, const char *arg)
{
    select_add(name, info, note, arg, false);
}

void choice_show(const char *cursor)
{
    for (unsigned i = 0; cursor && i < page.rows->len; i++)
        if (!g_strcmp0(((SelectRow *)page.rows->pdata[i])->arg, cursor))
            page.sel = i;
    spring_set(&page.pos, page.sel, M.MS_ITEM);
    show();
    page.deaf_until = app.now + 0.3; /* a key pressed twice is not an answer to this */
}

static void choice_button(Button b, int step)
{
    int n = page.rows->len, to = page.sel;
    switch (b) {
    case B_UP: to -= step; break;
    case B_DOWN: to += step; break;
    case B_PAGE_UP: to -= 8; break;
    case B_PAGE_DOWN: to += 8; break;
    case B_CROSS: {
        char *arg = n ? g_strdup(((SelectRow *)page.rows->pdata[page.sel])->arg) : NULL;
        audio_play(SND_DECIDE);
        page.choice_done(arg);
        g_free(arg);
        return;
    }
    case B_CIRCLE:
        if (page.back) {
            audio_play(SND_CANCEL);
            page.back();
        }
        return;
    default: return;
    }
    to = n ? CLAMP(to, 0, n - 1) : 0;
    if (to == page.sel)
        return;
    page.sel = to;
    page.pos.to = to;
    page.moved = app.now;
    audio_play(SND_CURSOR);
}

/* ---- progress --------------------------------------------------------- */

void progress_show(const char *text, void (*cancel)(void))
{
    bool again = page.open && page.kind == PAGE_PROGRESS; /* only the text changes */
    float part = again ? page.part : -1;
    char *status = again ? g_strdup(page.status) : NULL;
    begin(PAGE_PROGRESS, text, NULL);
    page.cancel = cancel;
    page.part = part;
    page.status = status;
    if (again)
        page.open = true;
    else
        show();
}

void progress_update(float part, const char *status)
{
    page.part = fminf(part, 1);
    g_free(page.status);
    page.status = g_strdup(status);
}

/* ---- text entry ------------------------------------------------------- */

#define SETS 3
static const char *const keys[SETS][KEY_ROWS] = {
    {"1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm,.-"},
    {"!@#$%^&()_", "+=[]{};~`'", "€£§°²³µ«»·", "¡¿®©™–…×÷¢"},
    {"äöüßàáâãåæ", "çèéêëìíîïñ", "òóôõøœùúûý", "ăąćčęłńşśž"}};

/* The last two rows of letters in an address. */
static const char *const address_keys[2] = {"asdfghjkl-", "zxcvbnm./:"};

void key_label(int row, int col, char out[8])
{
    const char *signs = page.address && page.set == 0 && row >= KEY_ROWS - 2 ? address_keys[row - (KEY_ROWS - 2)]
                                                                             : keys[page.set][row];
    gunichar c = g_utf8_get_char(g_utf8_offset_to_pointer(signs, col));
    if (page.shift && page.set != 1 && c != 0xdf) /* there is no single capital sharp s in common use */
        c = g_unichar_toupper(c);
    out[g_unichar_to_utf8(c, out)] = 0;
}

const char *key_name(int key)
{
    static const char *const next[SETS] = {"Symbols", "Accents", "Letters"};
    return key == KEY_DELETE ? "Delete" : key == KEY_SHIFT ? "Shift" : key == KEY_SET ? next[page.set]
                                                                     : tr("system_plugin/msg_ok", "OK");
}

void text_show(const char *title, const char *initial, TextDone done, const char *arg)
{
    begin(PAGE_TEXT, title, arg);
    char *ok = g_utf8_make_valid(initial, -1);
    g_string_assign(page.text, ok);
    g_free(ok);
    page.at = page.text->len;
    page.row = 1;
    page.col = page.set = page.shift = 0;
    page.address = false;
    page.text_done = done;
    show();
}

static void search_refresh(void)
{
    if (!page.search_hits)
        page.search_hits = g_ptr_array_new();
    g_ptr_array_set_size(page.search_hits, 0);
    const GPtrArray *all = apps_all();
    if (!all)
        return;
    char *q = g_utf8_strdown(page.text->str ? page.text->str : "", -1);
    g_strstrip(q);
    for (unsigned i = 0; i < all->len && page.search_hits->len < 8; i++) {
        DesktopApp *a = all->pdata[i];
        if (!a || !a->name)
            continue;
        if (!*q) {
            g_ptr_array_add(page.search_hits, a);
            continue;
        }
        char *n = g_utf8_strdown(a->name, -1);
        char *c = a->comment ? g_utf8_strdown(a->comment, -1) : NULL;
        bool match = strstr(n, q) != NULL || (c && strstr(c, q) != NULL);
        g_free(n);
        g_free(c);
        if (match)
            g_ptr_array_add(page.search_hits, a);
    }
    g_free(q);
    if (page.search_sel >= (int)page.search_hits->len)
        page.search_sel = 0;
}

static void search_launch_sel(void)
{
    if (!page.search_hits || page.search_hits->len == 0)
        return;
    int idx = CLAMP(page.search_sel, 0, (int)page.search_hits->len - 1);
    DesktopApp *a = page.search_hits->pdata[idx];
    page_close();
    if (a)
        apps_launch(a);
}

void search_apps_changed(void)
{
    if (page.search_hits) /* also when closed: it is drawn while it fades out */
        search_refresh();
}

void search_toggle(void)
{
    if (page_wants_text() && page.search)
        page_close();
    else
        search_show();
}

void search_show(void)
{
    if (!ui_menu_free())
        return;
    text_show("Search Apps", "", NULL, NULL);
    page.search = true;
    page.search_sel = 0;
    search_refresh();
}

void search_move(int dir)
{
    if (!page.open || page.kind != PAGE_TEXT || !page.search ||
        !page.search_hits || page.search_hits->len == 0)
        return;
    int n = (int)page.search_hits->len;
    int step = dir < 0 ? n - 1 : 1;
    page.search_sel = (page.search_sel + step) % n;
    audio_play(SND_CURSOR);
    if (app.wake)
        app.wake();
}

void search_launch(void)
{
    if (!page.open || page.kind != PAGE_TEXT || !page.search)
        return;
    audio_play(SND_DECIDE);
    search_launch_sel();
}

void address_show(const char *title, const char *initial, TextDone done, const char *arg)
{
    text_show(title, initial, done, arg);
    page.address = true;
}

void text_secret(void) { page.secret = true; }
void text_back(void (*back)(void)) { page.back = back; }

bool page_wants_text(void) { return page.open && page.kind == PAGE_TEXT; }

static void insert(const char *s)
{
    for (; *s; s = g_utf8_next_char(s)) {
        gunichar c = g_utf8_get_char_validated(s, -1);
        if (c == (gunichar)-1 || c == (gunichar)-2)
            return;
        int n = g_utf8_skip[(unsigned char)*s];
        if (!g_unichar_isprint(c) || (c == '/' && !page.address && !page.secret) || page.text->len + n > NAME_BYTES)
            continue;
        g_string_insert_len(page.text, page.at, s, n);
        page.at += n;
    }
}

static void text_ok(void)
{
    char *text = g_strdup(page.text->str), *arg = g_strdup(page.arg);
    page_close();
    page.text_done(text, arg);
    g_free(text);
    g_free(arg);
}

void page_type(EditKey k, const char *s)
{
    if (!page_wants_text() || app.now < page.deaf_until)
        return;
    char *text = page.text->str, *at = text + page.at;
    char *before = page.at ? g_utf8_prev_char(at) : at, *after = *at ? g_utf8_next_char(at) : at;
    switch (k) {
    case EDIT_TEXT: insert(s); break;
    case EDIT_LEFT: page.at = before - text; break;
    case EDIT_RIGHT: page.at = after - text; break;
    case EDIT_HOME: page.at = 0; break;
    case EDIT_END: page.at = page.text->len; break;
    case EDIT_DELETE: g_string_erase(page.text, page.at, after - at); break;
    case EDIT_BACKSPACE:
        page.at = before - text;
        g_string_erase(page.text, page.at, at - before);
        break;
    case EDIT_OK:
        audio_play(SND_DECIDE);
        if (page.search) {
            search_launch_sel();
        } else if (page.text->len)
            text_ok();
        else if (page.secret)
            dialog_message(NULL, "No password has been entered.");
        else
            dialog_message(NULL, tr("explore_plugin_full/msg_error_no_name",
                                    "No name has been entered.\nEnter a name of at least 1 character."));
        break;
    case EDIT_CANCEL:
        audio_play(SND_CANCEL);
        page_close();
        if (page.back)
            page.back();
        break;
    }
    if (page.search && page.open &&
        (k == EDIT_TEXT || k == EDIT_BACKSPACE || k == EDIT_DELETE))
        search_refresh();
}

static void press_key(void)
{
    if (page.row == KEY_ROWS) {
        page_type(EDIT_TEXT, " ");
    } else if (page.col < KEY_COLS) {
        char c[8];
        key_label(page.row, page.col, c);
        page_type(EDIT_TEXT, c);
        page.shift = page.shift == 2 ? 2 : 0;
    } else if (page.row == KEY_DELETE) {
        page_type(EDIT_BACKSPACE, NULL);
    } else if (page.row == KEY_SHIFT) {
        page.shift = (page.shift + 1) % 3;
    } else if (page.row == KEY_SET) {
        page.set = (page.set + 1) % SETS;
    } else {
        page_type(EDIT_OK, NULL);
        return;
    }
    audio_play(SND_DECIDE);
}

static void text_button(Button b)
{
    int row = page.row, col = page.col;
    switch (b) {
    case B_UP: page.row = (row + KEY_ROWS) % (KEY_ROWS + 1); break;
    case B_DOWN: page.row = (row + 1) % (KEY_ROWS + 1); break;
    case B_LEFT: page.col = row == KEY_ROWS ? col : (col + KEY_COLS) % (KEY_COLS + 1); break;
    case B_RIGHT: page.col = row == KEY_ROWS ? col : (col + 1) % (KEY_COLS + 1); break;
    case B_PAGE_UP: page_type(EDIT_LEFT, NULL); break;
    case B_PAGE_DOWN: page_type(EDIT_RIGHT, NULL); break;
    case B_CROSS: press_key(); break;
    case B_SQUARE: page_type(EDIT_BACKSPACE, NULL); break;
    case B_TRIANGLE: page_type(EDIT_TEXT, " "); break;
    case B_START: page_type(EDIT_OK, NULL); break;
    case B_CIRCLE: page_type(EDIT_CANCEL, NULL); break;
    default: break;
    }
    if (row != page.row || col != page.col) {
        page.moved = app.now;
        audio_play(SND_CURSOR);
    }
}

/* ---- date and time picker --------------------------------------------- */

static int clock_days_in_month(int y, int m)
{
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return d[CLAMP(m - 1, 0, 11)];
}

static int clock_field_count(void) { return status_24h() ? 5 : 6; }

/* Field role at visual slot idx: 'Y','M','D','h','m','a' */
static char clock_field_role(int idx)
{
    const char *o = status_date_order();
    if (idx < 3)
        return o[idx] == 'y' ? 'Y' : o[idx] == 'm' ? 'M' : 'D';
    return idx == 3 ? 'h' : idx == 4 ? 'm' : 'a';
}

static void clock_adjust(int delta)
{
    char role = clock_field_role(page.clk_field);
    if (role == 'Y') {
        page.clk_year = CLAMP(page.clk_year + delta, 1970, 2099);
    } else if (role == 'M') {
        page.clk_month = ((page.clk_month - 1 + delta) % 12 + 12) % 12 + 1;
    } else if (role == 'D') {
        int dim = clock_days_in_month(page.clk_year, page.clk_month);
        page.clk_day = ((page.clk_day - 1 + delta) % dim + dim) % dim + 1;
    } else if (role == 'h') {
        page.clk_hour = ((page.clk_hour + delta) % 24 + 24) % 24;
    } else if (role == 'm') {
        page.clk_min = ((page.clk_min + delta) % 60 + 60) % 60;
    } else if (role == 'a') {
        page.clk_hour = (page.clk_hour + 12) % 24;
    }
    int dim = clock_days_in_month(page.clk_year, page.clk_month);
    if (page.clk_day > dim)
        page.clk_day = dim;
    page.moved = app.now;
    audio_play(SND_CURSOR);
}

void clock_show(const char *title, int year, int month, int day, int hour, int minute,
                ClockDone done)
{
    begin(PAGE_CLOCK, title, NULL);
    page.clk_year = CLAMP(year, 1970, 2099);
    page.clk_month = CLAMP(month, 1, 12);
    page.clk_day = CLAMP(day, 1, clock_days_in_month(page.clk_year, page.clk_month));
    page.clk_hour = CLAMP(hour, 0, 23);
    page.clk_min = CLAMP(minute, 0, 59);
    page.clk_field = 0;
    page.clock_done = done;
    show();
}

static void clock_button(Button b)
{
    int n = clock_field_count();
    switch (b) {
    case B_LEFT:
        page.clk_field = (page.clk_field + n - 1) % n;
        page.moved = app.now;
        audio_play(SND_CURSOR);
        break;
    case B_RIGHT:
        page.clk_field = (page.clk_field + 1) % n;
        page.moved = app.now;
        audio_play(SND_CURSOR);
        break;
    case B_UP:
        clock_adjust(1);
        break;
    case B_DOWN:
        clock_adjust(-1);
        break;
    case B_CROSS:
    case B_START: {
        ClockDone fn = page.clock_done;
        int y = page.clk_year, mo = page.clk_month, d = page.clk_day;
        int h = page.clk_hour, mi = page.clk_min;
        audio_play(SND_DECIDE);
        page_close();
        if (fn)
            fn(y, mo, d, h, mi);
        break;
    }
    case B_CIRCLE:
        audio_play(SND_CANCEL);
        page_close();
        break;
    default:
        break;
    }
}

/* ---- input ------------------------------------------------------------ */

void page_button(Button b, bool repeat)
{
    static int held; /* rows moved while the key is held: the step grows as in the menu */
    if (app.now < page.deaf_until)
        return;
    int step = repeat ? held / 10 + 1 : 1;
    held = repeat && (b == B_UP || b == B_DOWN) ? held + step : 0;
    if (page.kind == PAGE_TEXT && page.search && app.hints == HINT_KEYS &&
        (b == B_UP || b == B_DOWN) && page.search_hits && page.search_hits->len > 0) {
        int n = (int)page.search_hits->len;
        page.search_sel = (page.search_sel + (b == B_UP ? n - 1 : 1)) % n;
        audio_play(SND_CURSOR);
        return;
    }
    if (page.kind == PAGE_SELECT) {
        select_button(b, step);
    } else if (page.kind == PAGE_CHOICE) {
        choice_button(b, step);
    } else if (page.kind == PAGE_TEXT) {
        text_button(b);
    } else if (page.kind == PAGE_CLOCK) {
        clock_button(b);
    } else if (b == B_CIRCLE && page.cancel) {
        audio_play(SND_CANCEL);
        page.cancel();
    }
}

void page_click(int kind, int index)
{
    if (kind == HIT_ROW && page.kind == PAGE_CHOICE && index < (int)page.rows->len && index != page.sel) {
        choice_button(index < page.sel ? B_UP : B_DOWN, ABS(index - page.sel));
        return;
    } else if (kind == HIT_ROW && page.kind == PAGE_CHOICE) {
        ;
    } else if (kind == HIT_ROW && page.kind == PAGE_SELECT && index < (int)page.rows->len) {
        page.button = -1;
        page.sel = index;
        page.pos.to = index;
        page.moved = app.now;
    } else if (kind == HIT_BUTTON && page.kind == PAGE_SELECT) {
        page.button = index;
        page.moved = app.now;
    } else if (kind == HIT_ROW && page.kind == PAGE_TEXT && page.search &&
               page.search_hits && index >= 0 && index < (int)page.search_hits->len) {
        page.search_sel = index;
        audio_play(SND_DECIDE);
        search_launch_sel();
        return;
    } else if (kind == HIT_BUTTON && page.kind == PAGE_CLOCK) {
        if (index == 100)
            clock_adjust(1);
        else if (index == 101)
            clock_adjust(-1);
        else if (index >= 0 && index < clock_field_count()) {
            page.clk_field = index;
            page.moved = app.now;
            audio_play(SND_CURSOR);
        }
        return;
    } else if (kind == HIT_KEY && page.kind == PAGE_TEXT) {
        page.row = index / (KEY_COLS + 1);
        if (page.row < KEY_ROWS)
            page.col = index % (KEY_COLS + 1);
        page.moved = app.now;
    } else {
        return;
    }
    page_button(B_CROSS, false);
}
