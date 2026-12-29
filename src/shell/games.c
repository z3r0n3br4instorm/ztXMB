#include "games.h"
#include "store.h"
#include "gameboot.h"
#include "apps.h"
#include "drives.h"
#include "files.h"
#include "media.h"
#include "padmap.h"
#include "pages.h"
#include "running.h"
#include "ui_state.h"
#include "wl.h"
#include "util.h"
#include <string.h>

#define TOOL "zrn-games"
#define TITLES "explore_plugin_full/msg_error_no_title"

static Json *games, *systems, *bios; /* last good answers */
static bool busy, again;

static const char *S(const Json *j, const char *k) { return json_str(j, k, ""); }

static const Json *find(const Json *list, const char *key, const char *val)
{
    for (unsigned i = 0; list && i < list->kids->len; i++)
        if (!strcmp(S(list->kids->pdata[i], key), val))
            return list->kids->pdata[i];
    return NULL;
}

/* ---- loading ---------------------------------------------------------- */

static int count(const char *sys)
{
    int n = 0;
    for (unsigned i = 0; games && i < games->kids->len; i++)
        n += !strcmp(S(games->kids->pdata[i], "system"), sys);
    return n;
}

static void changed(void)
{
    static bool chosen;
    ui_rebuild("cat:game");
    ui_rebuild("game:");
    ui_rebuild("set:game");
    if (chosen || !systems || !games)
        return;
    chosen = true; /* at start the cursor is on the first folder with games */
    for (unsigned i = 0; i < systems->kids->len && ui.moved_at == 0 && !app.running; i++)
        if (count(S(systems->kids->pdata[i], "system"))) {
            ui_select_category("cat:game", S(systems->kids->pdata[i], "system"));
            return;
        }
}

/* ---- games on a drive that is not there ---- */

static DriveState away(const Json *g, const char **why)
{
    return json_true(g, "away") ? drives_state(S(g, "drive_id"), S(g, "drive"), why) : DRIVE_AWAY;
}

bool games_searching(void)
{
    const char *why;
    for (unsigned i = 0; games && i < games->kids->len; i++)
        if (away(games->kids->pdata[i], &why) == DRIVE_SEARCHING)
            return true;
    return false;
}

static void start(const char *id, int n);
static char *wait_id;       /* starts as soon as its drive is there */
static double wait_opened;  /* the dialog that says so */

static bool waiting(void) { return wait_id && dialog_is_busy() && ui.dlg.opened == wait_opened; }

static void wait_for_drive(const Json *g)
{
    char *body = g_strdup_printf("Please connect %s.\nThe game starts when the drive is found.", S(g, "drive"));
    dialog_busy(body);
    g_free(body);
    g_free(ui.dlg.title);
    ui.dlg.title = g_strdup(S(g, "name"));
    ui.dlg.icon = "usb";
    g_free(wait_id);
    wait_id = g_strdup(S(g, "id"));
    wait_opened = ui.dlg.opened;
}

static void wait_check(void)
{
    if (!wait_id)
        return;
    const char *why = NULL;
    const Json *g = find(games, "id", wait_id);
    bool open = waiting(), gone = g && json_true(g, "away");
    if (open && gone && away(g, &why) != DRIVE_FAILED)
        return;
    char *id = g_steal_pointer(&wait_id);
    if (open) {
        dialog_close();
        if (gone)
            dialog_message(S(g, "name"), why);
        else if (g)
            start(id, 0);
    }
    g_free(id);
}

void games_changed(void)
{
    ui_rebuild("game:");
    wait_check();
}

static void got_systems(bool ok, const char *out, void *u)
{
    (void)u;
    if (ok) {
        json_free(systems);
        systems = json_records(out);
        ui_rebuild("cat:settings"); /* Game Settings appears */
        changed();
    }
}

static void got_games(bool ok, const char *out, void *u)
{
    (void)u;
    busy = false;
    if (ok) {
        json_free(games);
        games = json_records(out);
        changed();
        wait_check();
    }
    if (again)
        games_refresh();
}

static void got_bios(bool ok, const char *out, void *u)
{
    (void)u;
    if (ok) { /* an older zrn-games does not know the word */
        json_free(bios);
        bios = json_records(out);
        ui_rebuild("set:game");
    }
}

void games_refresh(void)
{
    if (busy) /* what it finds may be old already */
        again = true;
    if (!have_program(TOOL) || busy)
        return;
    busy = true;
    again = false;
    proc_run(ARGV(TOOL, "list"), 20000, got_games, NULL);
    proc_run(ARGV(TOOL, "systems"), 20000, got_systems, NULL);
    proc_run(ARGV(TOOL, "bios"), 20000, got_bios, NULL);
}

bool games_have_systems(void) { return systems && systems->kids->len; }

/* ---- actions ---------------------------------------------------------- */

static void after_change(bool ok, const char *out, void *u)
{
    (void)u;
    if (!proc_said_ok(ok, out))
        dialog_message(NULL, proc_error(out, "The operation could not be performed."));
    else if (dialog_is_busy())
        dialog_close();
    games_refresh();
}

/* The PS3 system software that the installer leaves in the BIOS folder. */
static char *ps3_update_file(void)
{
    const Json *s = find(systems, "system", "ps3");
    if (!s || json_true(s, "ready") || !json_true(s, "installed"))
        return NULL;
    char *f = g_build_filename(g_get_home_dir(), "Games", "BIOS", "PS3UPDAT.PUP", NULL);
    if (g_file_test(f, G_FILE_TEST_IS_REGULAR))
        return f;
    g_free(f);
    return NULL;
}

static void install_firmware(const char *path, int n)
{
    (void)n;
    dialog_busy(tr("explore_plugin_full/msg_wait", "Please wait..."));
    proc_change(ARGV(TOOL, "setup", "ps3", path), 30 * 60000, after_change, NULL);
}

static void not_ready(const Json *g)
{
    const char *name = S(g, "name"), *why = S(g, "why");
    char *pup = strcmp(S(g, "system"), "ps3") ? NULL : ps3_update_file();
    if (pup) {
        char *body = g_strdup_printf("%s\n\nDo you want to install the PS3 system software now?", why);
        dialog_confirm(name, body, NULL, install_firmware, pup, 0);
        g_free(body);
        g_free(pup);
        return;
    }
    char *body = g_strdup_printf("%s\n%s", tr("explore_plugin_full/msg_error_game_start_failure",
                                              "An error occurred during the start operation."), why);
    dialog_message(name, body);
    g_free(body);
}

static void start(const char *id, int n)
{
    (void)n;
    const Json *g = find(games, "id", id);
    if (!g)
        return;
    const char *why = NULL;
    if (json_true(g, "away")) {
        if (away(g, &why) == DRIVE_FAILED)
            dialog_message(S(g, "name"), why);
        else
            wait_for_drive(g);
        return;
    }
    if (!json_true(g, "ready")) {
        not_ready(g);
        return;
    }
    gameboot_start(ARGV(TOOL, "run", id), S(g, "name"));
}

static void act_start(Item *it) { start(it->arg, 0); }
void games_start(const char *id) { start(id, 0); }

static void kill_game(const char *id, int n)
{
    (void)n;
    proc_change(ARGV(TOOL, "kill", id), 15000, after_change, NULL);
}

static void do_remove(const char *id, int n)
{
    (void)n;
    proc_change(ARGV(TOOL, "remove", id), 15000, after_change, NULL);
}

static void ask_remove(const char *id, int n)
{
    (void)n;
    const Json *g = find(games, "id", id);
    dialog_confirm(g ? S(g, "name") : NULL,
                   "The title will be removed from the list. The game itself is not deleted.\n"
                   "Are you sure you want to continue?", NULL, do_remove, id, 0);
}

const char *games_system_name(const char *id)
{
    const Json *s = find(systems, "system", id);
    return s ? S(s, "name") : id;
}

static void info(const char *id, int n)
{
    (void)n;
    const Json *g = find(games, "id", id);
    if (!g)
        return;
    dialog_info(S(g, "name"), NULL);
    dialog_line("Format", games_system_name(S(g, "system")));
    dialog_line("Keyboard Profile", S(g, "profile"));
    dialog_line("Status", json_true(g, "ready") ? "Ready" : S(g, "why"));
    dialog_line("USB Device", S(g, "drive"));
    dialog_line("Location", S(g, "path"));
}

static void choose_profile(const char *id, int n)
{
    (void)n;
    const Json *g = find(games, "id", id);
    padmap_choose_for_game(id, g ? S(g, "profile") : "");
}

/* ---- which program of a Windows game is started ---- */

static char *program_game;
static void read_settings(void);

static void program_set(bool ok, const char *out, void *u)
{
    after_change(ok, out, u);
    read_settings();
}

static void set_program(const char *path, int n)
{
    (void)n;
    proc_change(ARGV(TOOL, "program", program_game, path), 60000, program_set, NULL);
}

static void got_programs(bool ok, const char *out, void *u)
{
    (void)u;
    if (!dialog_is_busy())
        return; /* closed meanwhile */
    dialog_close();
    Json *list = ok ? json_records(out) : NULL;
    if (!list || !list->kids->len) {
        dialog_message(NULL, proc_error(out, "The folder could not be read."));
        json_free(list);
        return;
    }
    const Json *g = find(games, "id", program_game);
    panel_begin(g ? S(g, "name") : NULL);
    for (unsigned i = 0; i < list->kids->len; i++) {
        const Json *p = list->kids->pdata[i];
        panel_add(S(p, "name"), json_true(p, "chosen"), set_program, S(p, "path"), 0);
    }
    panel_show();
    json_free(list);
}

static void choose_program(const char *id, int n)
{
    (void)n;
    g_free(program_game);
    program_game = g_strdup(id);
    dialog_busy(tr("explore_plugin_full/msg_wait", "Please wait..."));
    proc_run(ARGV(TOOL, "programs", id), 60000, got_programs, NULL);
}

static void act_program(Item *it) { choose_program(it->arg, 0); }

/* ---- the settings of one game ---- */

static Json *settings;          /* of settings_game; NULL while they are read */
static char *settings_game, *settings_trouble;

static void got_settings(bool ok, const char *out, void *user)
{
    char *id = user;
    if (!g_strcmp0(id, settings_game)) {
        json_free(settings);
        settings = ok ? json_records(out) : NULL;
        g_free(settings_trouble);
        settings_trouble = ok ? NULL : g_strdup(proc_error(out, "The settings could not be read."));
        ui_rebuild("gameset");
    }
    g_free(id);
}

static void read_settings(void)
{
    if (settings_game)
        proc_run(ARGV(TOOL, "settings", settings_game), 60000, got_settings, g_strdup(settings_game));
}

static void setting_done(bool ok, const char *out, void *u)
{
    (void)u;
    if (!proc_said_ok(ok, out))
        dialog_message(NULL, proc_error(out, "The operation could not be performed."));
    read_settings();
}

static void set_choice(const char *key, int n)
{
    const Json *s = settings ? find(settings, "key", key) : NULL, *c = s ? json_get(s, "choices") : NULL;
    if (c && c->type == J_ARR && n >= 0 && n < (int)c->kids->len)
        proc_change(ARGV(TOOL, "set", settings_game, key, S(c->kids->pdata[n], "id")), 30000, setting_done, NULL);
}

static void set_text(const char *text, const char *key)
{
    proc_change(ARGV(TOOL, "set", settings_game, key, g_str_equal(text, " ") ? "" : text), 30000, setting_done, NULL);
}

static void act_setting(Item *it)
{
    const Json *s = settings ? find(settings, "key", it->arg) : NULL;
    if (!s)
        return;
    const char *kind = S(s, "kind");
    if (!strcmp(kind, "program")) {
        choose_program(settings_game, 0);
    } else if (!strcmp(kind, "text")) {
        address_show(it->title, S(s, "value"), set_text, it->arg);
    } else if (!strcmp(kind, "note")) {
        dialog_message(it->title, S(s, "value"));
    } else {
        const Json *c = json_get(s, "choices");
        panel_begin(it->title);
        for (unsigned i = 0; c && c->type == J_ARR && i < c->kids->len; i++)
            panel_add(S(c->kids->pdata[i], "name"), !strcmp(S(c->kids->pdata[i], "id"), S(s, "id")), set_choice, it->arg, i);
        panel_show();
    }
}

static void act_profile(Item *it) { choose_profile(it->arg, 0); }

static void populate_settings(Level *l)
{
    if (!settings) {
        ui_note(l, settings_trouble ? settings_trouble : tr("explore_plugin_full/msg_wait", "Please wait..."));
        return;
    }
    for (unsigned i = 0; i < settings->kids->len; i++) {
        const Json *s = settings->kids->pdata[i];
        bool note = !strcmp(S(s, "kind"), "note");
        if (note && padmap_available()) {
            const Json *g = find(games, "id", settings_game);
            Item *it = ui_item(l, "profile", "Keyboard Controller Profile", NULL);
            it->value = g_strdup(g ? S(g, "profile") : "");
            it->arg = g_strdup(settings_game);
            it->activate = act_profile;
            item_icon(it, IMG_BUILTIN, "setting", NULL);
        }
        Item *it = ui_item(l, S(s, "key"), S(s, "name"), note ? S(s, "value") : NULL);
        if (!note)
            it->value = g_strdup(*S(s, "value") ? S(s, "value") : "None");
        it->arg = g_strdup(S(s, "key"));
        it->activate = act_setting;
        item_icon(it, IMG_BUILTIN, "setting", NULL);
    }
}

static void open_settings(const char *id, int n)
{
    (void)n;
    const Json *g = find(games, "id", id);
    if (!g)
        return;
    char *title = g_strdup(S(g, "name"));
    g_free(settings_game);
    settings_game = g_strdup(id);
    json_free(settings);
    settings = NULL;
    g_clear_pointer(&settings_trouble, g_free);
    read_settings();
    ui_push("gameset", title, populate_settings, NULL);
    g_free(title);
}

static void opt_start_on(const char *id, int n)
{
    GPtrArray *secs = tile_secondaries();
    if (secs && (unsigned)n < secs->len)
        tile_next(secs->pdata[n]);
    start(id, 0);
}

static void game_options(Item *it)
{
    panel_add(tr("explore_category_game/msg_game_start", "Start"), false, start, it->arg, 0);
    GPtrArray *secs = tile_secondaries();
    if (secs)
        for (unsigned i = 0; i < secs->len; i++) {
            char *label = g_strdup_printf("Start on %s", (const char *)secs->pdata[i]);
            panel_add(label, false, opt_start_on, it->arg, (int)i);
            g_free(label);
        }
    if (running_is_game(it->title))
        panel_add("Close", false, kill_game, it->arg, 0);

    if (!g_str_has_prefix(it->arg, "gc-") && !g_str_has_prefix(it->arg, "wii-"))
        panel_add("Settings", false, open_settings, it->arg, 0);
    if (padmap_available())
        panel_add("Keyboard Controller Profile", false, choose_profile, it->arg, 0);
    const Json *g = find(games, "id", it->arg);
    if (g && !strcmp(S(g, "system"), "windows"))
        panel_add("Select Executable from Game Folder", false, choose_program, it->arg, 0);
    panel_add("Remove from List", false, ask_remove, it->arg, 0);
    panel_add(tr("explore_plugin_full/msg_info", "Information"), false, info, it->arg, 0);
}

/* ---- systems ---------------------------------------------------------- */

static void open_system(const char *sys, int n)
{
    (void)n;
    launch_argv(ARGV(TOOL, "open", sys), NULL, games_system_name(sys));
}

static char *setup_system;

static void setup_file(const char *path, int n)
{
    (void)n;
    ui_pop();
    dialog_busy(tr("explore_plugin_full/msg_wait", "Please wait..."));
    if (path)
        proc_change(ARGV(TOOL, "setup", setup_system, path), 30 * 60000, after_change, NULL);
}

static const char *games_dir(void)
{
    static char *d;
    if (!d)
        d = g_build_filename(g_get_home_dir(), "Games", NULL);
    return g_file_test(d, G_FILE_TEST_IS_DIR) ? d : g_get_home_dir();
}

static void setup(const char *sys, int with_file)
{
    g_free(setup_system);
    setup_system = g_strdup(sys);
    if (with_file) {
        media_pick(MEDIA_GAME, "Select a File", games_dir(), setup_file);
        return;
    }
    dialog_busy(tr("explore_plugin_full/msg_wait", "Please wait..."));
    proc_change(ARGV(TOOL, "setup", sys), 30 * 60000, after_change, NULL);
}

static void do_add(const char *path, int n)
{
    (void)n;
    proc_change(ARGV(TOOL, "add", path), 15000, after_change, NULL);
}

static void add_file(const char *path, int n)
{
    ui_pop();
    do_add(path, n);
}

void games_ask_add(const char *path, int unused)
{
    (void)unused;
    char *name = media_name(path);
    if (have_program(TOOL))
        dialog_confirm(name, "Do you want to add this title to the list of games?", NULL, do_add, path, 0);
    else
        media_info(path, 0);
    g_free(name);
}

static void act_add(Item *it)
{
    (void)it;
    media_pick(MEDIA_GAME, "Add Game", games_dir(), add_file);
}

static void system_panel(const char *sys)
{
    const Json *s = find(systems, "system", sys);
    if (s && json_true(s, "installed"))
        panel_add("Open Settings Screen", false, open_system, sys, 0);
    char *pup = strcmp(sys, "ps3") ? NULL : ps3_update_file();
    if (pup)
        panel_add("Install PS3 System Software", false, install_firmware, pup, 0);
    else if (s && !json_true(s, "ready"))
        panel_add("Check Again", false, setup, sys, 0);
    panel_add("Set Up from a File", false, setup, sys, 1);
    g_free(pup);
}

static void system_options(Item *it) { system_panel(it->arg); }

static void act_system(Item *it)
{
    panel_begin(it->title);
    system_panel(it->arg);
    panel_show();
}

/* ---- region of the BIOS ---- */

static void set_bios(const char *arg, int n)
{
    const Json *b = find(bios, "system", arg), *c = b ? json_get(b, "choices") : NULL;
    if (c && c->type == J_ARR && n < (int)c->kids->len)
        proc_change(ARGV(TOOL, "bios", arg, S(c->kids->pdata[n], "id")), 20000, after_change, NULL);
}

static void act_bios(Item *it)
{
    const Json *b = find(bios, "system", it->arg), *c = b ? json_get(b, "choices") : NULL;
    if (!c || c->type != J_ARR)
        return;
    panel_begin(it->title);
    for (unsigned i = 0; i < c->kids->len; i++) {
        const Json *k = c->kids->pdata[i];
        bool now = !strcmp(S(k, "id"), S(b, "setting"));
        if (now || json_true(k, "available"))
            panel_add(S(k, "name"), now, set_bios, it->arg, i);
    }
    panel_show();
}

void games_systems_populate(Level *l)
{
    for (unsigned i = 0; systems && i < systems->kids->len; i++) {
        const Json *s = systems->kids->pdata[i];
        bool ready = json_true(s, "ready");
        Item *it = ui_item(l, S(s, "system"), S(s, "name"), ready ? S(s, "folder") : S(s, "why"));
        it->value = g_strdup(ready ? "Ready" : json_true(s, "installed") ? "Not Set" : "Not Installed");
        it->arg = g_strdup(S(s, "system"));
        it->activate = act_system;
        it->options = system_options;
        item_icon(it, IMG_BUILTIN, "setting", NULL);
    }
    for (unsigned i = 0; bios && i < bios->kids->len; i++) {
        const Json *b = bios->kids->pdata[i], *c = json_get(b, "choices"), *now;
        now = c && c->type == J_ARR ? find(c, "id", S(b, "setting")) : NULL;
        if (!now)
            continue;
        char *key = g_strconcat("bios:", S(b, "system"), NULL), *title = g_strconcat(S(b, "name"), " BIOS", NULL);
        Item *it = ui_item(l, key, title, "Sets the region of the BIOS that games start with.");
        g_free(key);
        g_free(title);
        it->value = g_strdup(S(now, "name"));
        it->arg = g_strdup(S(b, "system"));
        it->activate = act_bios;
        item_icon(it, IMG_BUILTIN, "setting", NULL);
    }
}

/* ---- columns ---------------------------------------------------------- */

static void populate_system(Level *l)
{
    for (unsigned i = 0; games && i < games->kids->len; i++) {
        const Json *g = games->kids->pdata[i];
        if (strcmp(S(g, "system"), l->arg))
            continue;
        bool ready = json_true(g, "ready");
        const char *why = S(g, "why");
        DriveState drive = away(g, &why);
        char *search = drive == DRIVE_SEARCHING ? g_strdup_printf("Searching for %s...", S(g, "drive")) : NULL;
        Item *it = ui_item(l, S(g, "id"), S(g, "name"), ready ? games_system_name(l->arg) : search ? search : why);
        g_free(search);
        it->loading = drive == DRIVE_SEARCHING;
        it->away = json_true(g, "away") && !it->loading;
        it->arg = g_strdup(S(g, "id"));
        it->activate = act_start;
        it->options = game_options;
        if (!strcmp(l->arg, "windows"))
            it->square = act_program;
        const char *icon = S(g, "icon");
        bool picture = g_path_is_absolute(icon);
        item_icon(it, picture ? IMG_PHOTO : *icon ? IMG_THEME : IMG_BUILTIN, *icon ? icon : "windows-game",
                  *icon ? "windows-game" : NULL);
        it->icon.wide = picture;
    }
    if (!l->items->len)
        ui_note(l, tr(TITLES, "There are no titles."));
}

static void act_folder(Item *it)
{
    char *key = g_strconcat("game:", it->arg, NULL);
    ui_push(key, it->title, populate_system, it->arg);
    g_free(key);
}

static void add_folder(Level *l, const char *sys, const char *name)
{
    int n = count(sys);
    char *sub = g_strdup_printf(n == 1 ? "%d title" : "%d titles", n);
    Item *it = ui_item(l, sys, name, n ? sub : tr(TITLES, "There are no titles."));
    g_free(sub);
    it->arg = g_strdup(sys);
    it->activate = act_folder;
    it->submenu = true;
    it->options = system_options;
    item_icon(it, IMG_BUILTIN, "game-folder", NULL);
}

void games_populate(Level *l)
{
    running_add_items(l);
    if (have_program(TOOL)) {
        Item *it = ui_item(l, "add", "Add Game", NULL);
        it->activate = act_add;
        item_icon(it, IMG_BUILTIN, "add", NULL);
    }
    store_add_entry(l);
    files_add_entry(l);
    drives_add_items(l, MEDIA_GAME);
    for (unsigned i = 0; systems && i < systems->kids->len; i++) {
        const Json *s = systems->kids->pdata[i];
        if (json_true(s, "installed") || count(S(s, "system")))
            add_folder(l, S(s, "system"), S(s, "name"));
    }
    apps_add_folder(l, COL_GAME);
    if (!l->items->len)
        ui_note(l, tr(TITLES, "There are no titles."));
}
