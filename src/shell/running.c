#include "running.h"
#include "util.h"
#include "wl.h"
#include <stdlib.h>
#include <string.h>

static void do_quit_serial(const char *arg, int n)
{
    (void)n;
    if (arg && *arg)
        close_app_serial((uint32_t)strtoul(arg, NULL, 10));
}

static void opt_close_serial(const char *arg, int n)
{
    (void)n;
    if (arg && *arg)
        dialog_confirm(NULL, tr("impose_plugin/msg_game_quit_ask", "Do you want to quit the game?"),
                       NULL, do_quit_serial, arg, 0);
}

static void opt_close_group(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    dialog_confirm(NULL, tr("impose_plugin/msg_game_quit_ask", "Do you want to quit the game?"),
                  NULL, close_all_serials, arg, 0);
}

static void opt_move_serial(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    const char *primary = tile_primary();
    if (primary && *primary)
        tile_move_serial((uint32_t)strtoul(arg, NULL, 10), primary);
}

static void opt_move_serial_on(const char *arg, int n)
{
    if (!arg || !*arg) return;
    GPtrArray *secs = tile_secondaries();
    if (secs && (unsigned)n < secs->len)
        tile_move_serial((uint32_t)strtoul(arg, NULL, 10), secs->pdata[n]);
}

static void opt_resize_serial(const char *arg, int n)
{
    if (!arg || !*arg) return;
    tile_resize_serial((uint32_t)strtoul(arg, NULL, 10), n);
}

static void opt_shift_serial(const char *arg, int n)
{
    if (!arg || !*arg) return;
    tile_shift_serial((uint32_t)strtoul(arg, NULL, 10), n);
}

/* Submenus for one window (arg = its serial, comma-list for a group). */
static void open_size_submenu(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    panel_add("Full width", false, opt_resize_serial, arg, 0);
    panel_add("Half width", false, opt_resize_serial, arg, 1);
    panel_add("Two-thirds width", false, opt_resize_serial, arg, 2);
    panel_add("One-third width", false, opt_resize_serial, arg, 3);
    panel_show();
}

static void open_location_submenu(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    panel_add("Up", false, opt_shift_serial, arg, 0);
    panel_add("Down", false, opt_shift_serial, arg, 1);
    panel_add("Left", false, opt_shift_serial, arg, 2);
    panel_add("Right", false, opt_shift_serial, arg, 3);
    panel_show();
}

static void open_display_submenu(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    const char *primary = tile_primary();
    if (primary && *primary)
        panel_add("Move to primary", false, opt_move_serial, arg, 0);
    GPtrArray *secs = tile_secondaries();
    if (secs)
        for (unsigned i = 0; i < secs->len; i++) {
            char *label = g_strdup_printf("Move to %s", (const char *)secs->pdata[i]);
            panel_add(label, false, opt_move_serial_on, arg, (int)i);
            g_free(label);
        }
    panel_show();
}

static void open_window_options(const char *arg, int n)
{
    (void)n;
    if (!arg || !*arg) return;
    /* Size/Location/Display act on the first serial of the group. */
    char *first = g_strdup(arg);
    char *comma = strchr(first, ',');
    if (comma) *comma = '\0';
    panel_add("Size...", false, open_size_submenu, first, 0);
    panel_add("Location...", false, open_location_submenu, first, 0);
    panel_add("Move to display...", false, open_display_submenu, first, 0);
    panel_add("Close", false, opt_close_group, arg, 0);
    g_free(first);
    panel_show();
}

/* One row per app, not per window: an app with several windows shows
 * once, e.g. "chromium (2 windows) — DP-3". */
static void ask_quit(Item *it)
{
    (void)it;
    GPtrArray *apps = app_list();
    if (!apps || !apps->len) {
        if (app.close_active)
            app.close_active();
        return;
    }
    for (unsigned i = 0; i < apps->len; i++) {
        AppEntry *e = apps->pdata[i];
        const char *key = e->id && *e->id ? e->id : (e->title && *e->title ? e->title : "");
        bool seen = false;
        for (unsigned j = 0; j < i; j++) {
            AppEntry *prev = apps->pdata[j];
            if (!strcmp(prev->id && *prev->id ? prev->id : "", key))
                seen = true;
        }
        if (seen) continue;
        GString *serials = g_string_new(NULL);
        int count = 0;
        const char *out = "";
        for (unsigned j = i; j < apps->len; j++) {
            AppEntry *o = apps->pdata[j];
            if (strcmp(o->id && *o->id ? o->id : "", key)) continue;
            if (count) g_string_append(serials, ",");
            g_string_append_printf(serials, "%u", o->serial);
            if (o->output && *o->output) out = o->output;
            count++;
        }
        char *label;
        if (count > 1)
            label = g_strdup_printf("%s (%d windows)%s%s", e->title && *e->title ? e->title : key,
                                    count, *out ? " — " : "", out);
        else
            label = g_strdup_printf("%s%s%s", e->title && *e->title ? e->title : key, *out ? " — " : "", out);
        panel_add(label, false, open_window_options, serials->str, 0);
        g_free(label);
        g_string_free(serials, TRUE);
    }
    panel_show();
}

static void open_picker(const char *arg, int n)
{
    (void)arg, (void)n;
    ask_quit(NULL);
}

static void act_return(Item *it)
{
    (void)it;
    /* Keep the menu up when the active app is on a secondary display. */
    const char *primary = tile_primary();
    if (app.active_output && *app.active_output && primary && *primary &&
        strcmp(app.active_output, primary))
        app_set_mode(MODE_HOME);
    else if (app.return_to_app)
        app.return_to_app();
    else
        app_set_mode(MODE_HIDDEN);
}

static char *serial_of_active(void)
{
    GPtrArray *apps = app_list();
    if (!apps) return NULL;
    for (unsigned i = 0; i < apps->len; i++) {
        AppEntry *e = apps->pdata[i];
        if (app.app_id && *app.app_id && e->id && *e->id && strcmp(app.app_id, e->id)) continue;
        if (app.app_title && *app.app_title && e->title && *e->title &&
            strcmp(app.app_title, e->title)) continue;
        if (app.active_output && *app.active_output && e->output && *e->output &&
            strcmp(app.active_output, e->output)) continue;
        return g_strdup_printf("%u", e->serial);
    }
    return NULL;
}

static void running_options(Item *it)
{
    (void)it;
    char *serial = serial_of_active();
    panel_add("Close", false, opt_close_serial, serial ? serial : "", 0);
    if (serial) {
        panel_add("Size...", false, open_size_submenu, serial, 0);
        panel_add("Location...", false, open_location_submenu, serial, 0);
        panel_add("Move to display...", false, open_display_submenu, serial, 0);
    }
    panel_add("Windows...", false, open_picker, NULL, 0);
    g_free(serial);
}

void running_add_items(Level *l)
{
    if (!app.running)
        return;
    const char *name = app.app_title && *app.app_title ? app.app_title
                       : app.app_id && *app.app_id ? app.app_id : "Application";
    Item *it = ui_item(l, "running", name, "Return to the running software");
    it->activate = act_return;
    it->options = running_options;
    if (app.app_id && *app.app_id)
        item_icon(it, IMG_THEME, app.app_id, "app");
    else
        item_icon(it, IMG_BUILTIN, "app", NULL);
    it = ui_item(l, "quit", tr("explore_category_game/msg_game_quit2", "Quit Game"), NULL);
    it->activate = ask_quit;
    item_icon(it, IMG_BUILTIN, "close", NULL);
}

bool running_is_game(const char *title)
{
    return app.running && app.app_title && strcasestr(app.app_title, title);
}
