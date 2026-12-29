#include "apps.h"
#include "wl.h"
#include "pages.h"
#include "app.h"
#ifdef __APPLE__
#include "apps_mac.h"
#include "running_mac.h"
#endif
#include "util.h"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef HAVE_SYSTEMD
#include <syslog.h>
#include <systemd/sd-journal.h>
#endif

#ifdef __APPLE__
#define NATIVE_GAMES "Mac"
#else
#define NATIVE_GAMES "Linux"
#endif

static GPtrArray *apps;

/* ---- Exec ------------------------------------------------------------- */

char **desktop_exec_argv(const DesktopApp *a, const char *file)
{
    GPtrArray *out = g_ptr_array_new();
    GString *cur = g_string_new(NULL);
    bool in_arg = false, quoted = false;
    for (const char *p = a->exec;; p++) {
        char c = *p;
        if (quoted && c) {
            if (c == '"')
                quoted = false;
            else if (c == '\\' && p[1] && strchr("\"`$\\", p[1]))
                g_string_append_c(cur, *++p);
            else
                g_string_append_c(cur, c);
            continue;
        }
        if (!c || c == ' ' || c == '\t' || c == '\n') {
            if (in_arg)
                g_ptr_array_add(out, g_strdup(cur->str));
            g_string_truncate(cur, 0);
            in_arg = false;
            if (!c)
                break;
            continue;
        }
        if (c == '"') {
            quoted = in_arg = true;
        } else if (c == '\\' && p[1]) {
            g_string_append_c(cur, *++p);
            in_arg = true;
        } else if (c == '%' && p[1]) {
            switch (*++p) {
            case '%': g_string_append_c(cur, '%'); in_arg = true; break;
            case 'f':
            case 'F':
                if (file) {
                    g_string_append(cur, file);
                    in_arg = true;
                }
                break;
            case 'u':
            case 'U':
                if (file) {
                    char *uri = g_filename_to_uri(file, NULL, NULL);
                    g_string_append(cur, uri ? uri : file);
                    g_free(uri);
                    in_arg = true;
                }
                break;
            case 'i':
                if (a->icon && *a->icon) {
                    g_ptr_array_add(out, g_strdup("--icon"));
                    g_string_append(cur, a->icon);
                    in_arg = true;
                }
                break;
            case 'c': g_string_append(cur, a->name); in_arg = true; break;
            case 'k': g_string_append(cur, a->file); in_arg = true; break;
            default: break; /* deprecated codes are dropped */
            }
        } else {
            g_string_append_c(cur, c);
            in_arg = true;
        }
    }
    g_string_free(cur, TRUE);
    if (quoted || !out->len) { /* broken entry: do not guess */
        g_ptr_array_set_free_func(out, g_free);
        g_ptr_array_free(out, TRUE);
        return NULL;
    }
    g_ptr_array_add(out, NULL);
    return (char **)g_ptr_array_free(out, FALSE);
}

/* ---- starting --------------------------------------------------------- */

/* Its log identifier: "zrn-app-" and at most 40 of [a-z0-9-]. */
static char *log_name(const char *name)
{
    GString *s = g_string_new("zrn-app-");
    gsize head = s->len;
    for (const char *p = name; *p && s->len < head + 40; p++) {
        if (g_ascii_isalnum(*p))
            g_string_append_c(s, g_ascii_tolower(*p));
        else if (s->len > head && s->str[s->len - 1] != '-')
            g_string_append_c(s, '-');
    }
    while (s->len > head && s->str[s->len - 1] == '-')
        g_string_truncate(s, s->len - 1);
    if (s->len == head) /* a name without any of these letters */
        g_string_append(s, "program");
    return g_string_free(s, FALSE);
}

/* A stream into the journal, or -1. */
static int log_stream(const char *ident)
{
#ifdef HAVE_SYSTEMD
    int fd = ident ? sd_journal_stream_fd(ident, LOG_INFO, 0) : -1;
    return fd < 0 ? -1 : fd;
#else
    (void)ident;
    return -1;
#endif
}

/* Runs between fork and exec: nothing here may allocate or lock. */
static void child_setup(gpointer log)
{
    int fd = GPOINTER_TO_INT(log);
    if (fd >= 0) {
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
    }
    setsid();
    sigset_t none;
    sigemptyset(&none);
    sigprocmask(SIG_SETMASK, &none, NULL);
    signal(SIGPIPE, SIG_DFL);
}

/* ident: under what name its output goes to the journal; NULL = as ours. */
static bool launch(const char *const *argv, const char *cwd, const char *name, const char *ident)
{
    if (app.dry_run) {
        char *line = g_strjoinv(" ", (char **)argv);
        g_printerr("dry-run: launch %s%s%s\n", line, ident ? " as " : "", ident ? ident : "");
        g_free(line);
        ui_launching(name);
        return true;
    }
    GError *err = NULL;
    int log = log_stream(ident);
    /* Without DO_NOT_REAP_CHILD GLib forks twice: init adopts the program. */
    bool ok = g_spawn_async(cwd && *cwd && g_file_test(cwd, G_FILE_TEST_IS_DIR) ? cwd
                                                                               : g_get_home_dir(),
                            (char **)argv, NULL, G_SPAWN_SEARCH_PATH, child_setup,
                            GINT_TO_POINTER(log), NULL, &err);
    if (log >= 0)
        close(log);
    if (!ok) {
        char *body = g_strdup_printf("%s cannot be started.\n%s", name, err->message);
        dialog_message(NULL, body);
        g_free(body);
        g_error_free(err);
        return false;
    }
#ifdef __APPLE__
    running_mac_launched(argv);
#endif
    ui_launching(name);
    return true;
}

/* For zrn-games, which names the log of each game itself. */
bool launch_argv(const char *const *argv, const char *cwd, const char *name)
{
    return launch(argv, cwd, name, NULL);
}

void open_with(const char *key, const char *def, const char *file, const char *name)
{
    char *cmd = config_str(key, def);
    char **words = NULL;
    GError *err = NULL;
    if (!g_shell_parse_argv(cmd, NULL, &words, &err)) {
        dialog_message("The command in the settings file is not valid.", err->message);
        g_error_free(err);
    } else if (!have_program(words[0])) {
        char *body = g_strdup_printf("%s is not installed.", words[0]);
        dialog_message("This content cannot be opened.", body);
        g_free(body);
    } else {
        GPtrArray *a = g_ptr_array_new();
        for (char **w = words; *w; w++)
            g_ptr_array_add(a, *w);
        g_ptr_array_add(a, (char *)file); /* always absolute: never an option */
        g_ptr_array_add(a, NULL);
        char *base = g_path_get_basename(words[0]), *ident = log_name(base);
        launch((const char *const *)a->pdata, NULL, name, ident);
        g_free(ident);
        g_free(base);
        g_ptr_array_free(a, TRUE);
    }
    g_strfreev(words);
    g_free(cmd);
}

static char **with_terminal(char **argv)
{
    static const char *const terms[][3] = {
        {"foot", NULL}, {"alacritty", "-e", NULL}, {"kitty", NULL}, {"wezterm", "start", NULL},
        {"konsole", "-e", NULL}, {"ghostty", "-e", NULL}, {"xterm", "-e", NULL}};
    char *set = config_str("terminal", "");
    GPtrArray *a = g_ptr_array_new();
    if (*set) {
        char **w = NULL;
        if (g_shell_parse_argv(set, NULL, &w, NULL))
            for (char **i = w; *i; i++)
                g_ptr_array_add(a, g_strdup(*i));
        g_strfreev(w);
    }
    for (unsigned i = 0; i < G_N_ELEMENTS(terms) && !a->len; i++)
        if (have_program(terms[i][0]))
            for (int k = 0; k < 3 && terms[i][k]; k++)
                g_ptr_array_add(a, g_strdup(terms[i][k]));
    g_free(set);
    if (!a->len) {
        g_ptr_array_free(a, TRUE);
        return NULL;
    }
    for (char **i = argv; *i; i++)
        g_ptr_array_add(a, g_strdup(*i));
    g_ptr_array_add(a, NULL);
    return (char **)g_ptr_array_free(a, FALSE);
}

static void start_app_now(const DesktopApp *a)
{
    char **argv = desktop_exec_argv(a, NULL);
    if (argv && a->terminal) {
        char **t = with_terminal(argv);
        g_strfreev(argv);
        argv = t;
        if (!argv) {
            dialog_message(a->name, "No terminal program is installed.");
            return;
        }
    }
    if (!argv) {
        dialog_message(a->name, "The application's start command is not valid.");
        return;
    }
    char *ident = log_name(a->name);
    launch((const char *const *)argv, a->path, a->name, ident);
    g_free(ident);
    g_strfreev(argv);
}

typedef struct { DesktopApp copy; } PendingLaunch;

static void pending_launch_free(PendingLaunch *p)
{
    g_free(p->copy.id);
    g_free(p->copy.name);
    g_free(p->copy.comment);
    g_free(p->copy.icon);
    g_free(p->copy.exec);
    g_free(p->copy.path);
    g_free(p->copy.file);
    g_free(p->copy.categories);
    g_free(p);
}

static void on_focus_reply(bool found, void *user)
{
    PendingLaunch *p = user;
    if (found) {
        ui_launch_done();
        app_set_mode(MODE_HIDDEN);
    } else {
        start_app_now(&p->copy);
    }
    pending_launch_free(p);
}

/* The app_id its windows have when the entry does not say: the program's name.
 * Not with arguments, which may be all that tells two entries apart ("steam
 * steam://rungameid/1", "flatpak run ..."), nor in a terminal. */
static char *guess_class(const DesktopApp *a)
{
    if (a->wm_class || a->terminal)
        return g_strdup(a->wm_class);
    char **argv = desktop_exec_argv(a, NULL);
    char *base = argv && argv[0] && !argv[1] ? g_path_get_basename(argv[0]) : NULL;
    g_strfreev(argv);
    return base;
}

static void start_app(const DesktopApp *a)
{
    if (app.running > 0 && app.focus_matching && !app.dry_run) {
        char *wm_class = guess_class(a), *id = g_strdup(a->id);
        if (id && g_str_has_suffix(id, ".desktop"))
            id[strlen(id) - strlen(".desktop")] = 0;
        PendingLaunch *p = g_new0(PendingLaunch, 1);
        p->copy.id = g_strdup(a->id);
        p->copy.name = g_strdup(a->name);
        p->copy.comment = g_strdup(a->comment);
        p->copy.icon = g_strdup(a->icon);
        p->copy.exec = g_strdup(a->exec);
        p->copy.path = g_strdup(a->path);
        p->copy.file = g_strdup(a->file);
        p->copy.categories = g_strdup(a->categories);
        p->copy.terminal = a->terminal;
        p->copy.browser = a->browser;
        p->copy.picture = a->picture;
        p->copy.column = a->column;
        bool asked = app.focus_matching(wm_class, id, on_focus_reply, p);
        g_free(wm_class);
        g_free(id);
        if (asked)
            return;
        pending_launch_free(p);
    }
    start_app_now(a);
}

void apps_launch(const DesktopApp *a)
{
    if (a)
        start_app(a);
}

/* ---- scanning (worker thread) ----------------------------------------- */

static void app_free(void *p)
{
    DesktopApp *a = p;
    g_free(a->id), g_free(a->name), g_free(a->comment), g_free(a->icon);
    g_free(a->exec), g_free(a->path), g_free(a->file), g_free(a->categories), g_free(a->wm_class);
    g_free(a);
}

static bool list_has(char **list, const char *v)
{
    for (; list && *list; list++)
        if (!g_ascii_strcasecmp(*list, v))
            return true;
    return false;
}

static bool desktop_in(char **list)
{
    char **cur = g_strsplit(g_getenv("XDG_CURRENT_DESKTOP") ?: "zrn-xmb", ":", -1);
    bool hit = false;
    for (char **c = cur; *c; c++)
        hit |= list_has(list, *c);
    g_strfreev(cur);
    return hit;
}

static bool try_exec_ok(GKeyFile *kf)
{
    char *t = g_key_file_get_string(kf, "Desktop Entry", "TryExec", NULL);
    bool ok = true;
    if (t && *t) {
        char *p = g_find_program_in_path(t);
        ok = p != NULL;
        g_free(p);
    }
    g_free(t);
    return ok;
}

static Column column_of(char **cats)
{
    if (list_has(cats, "Game"))
        return COL_GAME;
    if (list_has(cats, "Graphics") || list_has(cats, "Photography"))
        return COL_PHOTO;
    if (list_has(cats, "Video") || list_has(cats, "TV"))
        return COL_VIDEO;
    if (list_has(cats, "Audio") || list_has(cats, "Music"))
        return COL_MUSIC;
    if (list_has(cats, "AudioVideo"))
        return COL_VIDEO;
    if (list_has(cats, "Settings") || list_has(cats, "System"))
        return COL_SETTINGS;
    /* Everything else (office, development, tools): next to the browser. */
    return COL_NETWORK;
}

static DesktopApp *load_entry(const char *file, const char *id)
{
    static const char G[] = "Desktop Entry";
    GKeyFile *kf = g_key_file_new();
    DesktopApp *a = NULL;
    if (!g_key_file_load_from_file(kf, file, 0, NULL))
        goto out;
    char *type = g_key_file_get_string(kf, G, "Type", NULL);
    bool ok = type && !strcmp(type, "Application");
    g_free(type);
    ok = ok && !g_key_file_get_boolean(kf, G, "Hidden", NULL) &&
         !g_key_file_get_boolean(kf, G, "NoDisplay", NULL) && try_exec_ok(kf);
    char **only = g_key_file_get_string_list(kf, G, "OnlyShowIn", NULL, NULL);
    char **not = g_key_file_get_string_list(kf, G, "NotShowIn", NULL, NULL);
    if ((only && !desktop_in(only)) || (not && desktop_in(not)))
        ok = false;
    g_strfreev(only);
    g_strfreev(not);
    char *exec = g_key_file_get_string(kf, G, "Exec", NULL);
    char *name = g_key_file_get_locale_string(kf, G, "Name", NULL, NULL);
    if (!ok || !exec || !*exec || !name || !*name) {
        g_free(exec);
        g_free(name);
        goto out;
    }
    a = g_new0(DesktopApp, 1);
    a->id = g_strdup(id);
    a->file = g_strdup(file);
    a->exec = exec;
    a->name = name;
    a->comment = g_key_file_get_locale_string(kf, G, "Comment", NULL, NULL);
    a->icon = g_key_file_get_locale_string(kf, G, "Icon", NULL, NULL);
    a->path = g_key_file_get_string(kf, G, "Path", NULL);
    a->wm_class = g_key_file_get_string(kf, G, "StartupWMClass", NULL);
    a->terminal = g_key_file_get_boolean(kf, G, "Terminal", NULL);
    char **cats = g_key_file_get_string_list(kf, G, "Categories", NULL, NULL);
    a->browser = list_has(cats, "WebBrowser");
    a->column = a->browser ? COL_NETWORK : column_of(cats);
    a->categories = cats ? g_strjoinv(", ", cats) : NULL;
    g_strfreev(cats);
out:
    g_key_file_free(kf);
    return a;
}

static void scan_dir(const char *root, const char *rel, GHashTable *seen, GPtrArray *out, int depth)
{
    char *dir = rel ? g_build_filename(root, rel, NULL) : g_strdup(root);
    GDir *d = g_dir_open(dir, 0, NULL);
    const char *n;
    while (d && (n = g_dir_read_name(d))) {
        char *r = rel ? g_build_filename(rel, n, NULL) : g_strdup(n);
        char *full = g_build_filename(root, r, NULL);
        if (g_str_has_suffix(n, ".desktop")) {
            char *id = g_strdelimit(g_strdup(r), "/", '-');
            /* The first directory wins, also when it hides the entry. */
            if (g_hash_table_add(seen, id)) {
                DesktopApp *a = load_entry(full, id);
                if (a)
                    g_ptr_array_add(out, a);
            }
        } else if (depth < 4 && g_file_test(full, G_FILE_TEST_IS_DIR)) {
            scan_dir(root, r, seen, out, depth + 1);
        }
        g_free(full);
        g_free(r);
    }
    if (d)
        g_dir_close(d);
    g_free(dir);
}

static int by_name(const void *a, const void *b)
{
    return g_utf8_collate((*(DesktopApp *const *)a)->name, (*(DesktopApp *const *)b)->name);
}

typedef struct { GPtrArray *out; } Scan;

static void scan_work(void *p)
{
    Scan *s = p;
    GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    s->out = g_ptr_array_new_with_free_func(app_free);
#ifdef __APPLE__
    apps_mac_scan(s->out);
#endif
    char *dir = g_build_filename(g_get_user_data_dir(), "applications", NULL);
    scan_dir(dir, NULL, seen, s->out, 0);
    g_free(dir);
    for (const char *const *b = g_get_system_data_dirs(); *b; b++) {
        dir = g_build_filename(*b, "applications", NULL);
        scan_dir(dir, NULL, seen, s->out, 0);
        g_free(dir);
    }
    g_hash_table_destroy(seen);
    g_ptr_array_sort(s->out, by_name);
}

static void scan_done(void *p)
{
    Scan *s = p;
    GPtrArray *old = apps;
    apps = s->out;
    search_apps_changed(); /* its results point into the old list */
    if (old)
        g_ptr_array_free(old, TRUE);
    g_free(s);
    ui_rebuild("cat:");
    ui_rebuild("apps:");
    ui_rebuild("game:");
}

void apps_scan(void) { job_run(scan_work, scan_done, g_new0(Scan, 1)); }

const GPtrArray *apps_all(void) { return apps; }

/* ---- items ------------------------------------------------------------ */

static const DesktopApp *find(const char *id)
{
    for (unsigned i = 0; apps && i < apps->len; i++)
        if (!strcmp(((DesktopApp *)apps->pdata[i])->id, id))
            return apps->pdata[i];
    return NULL;
}

static void act_start(Item *it)
{
    const DesktopApp *a = find(it->arg);
    if (a)
        start_app(a);
}

static void opt_start(const char *id, int n)
{
    (void)n;
    const DesktopApp *a = find(id);
    if (a)
        start_app(a);
}

static void opt_info(const char *id, int n)
{
    (void)n;
    const DesktopApp *a = find(id);
    if (!a)
        return;
    dialog_info(a->name, NULL);
    dialog_line("Description", a->comment);
    dialog_line("Command", a->exec);
    dialog_line("Categories", a->categories);
    dialog_line("File", a->file);
}

static void opt_start_on(const char *id, int n)
{
    /* num is the index into tile_secondaries(); the compositor sends
     * the next mapped app to that display, then forgets it. */
    GPtrArray *secs = tile_secondaries();
    if (secs && (unsigned)n < secs->len)
        tile_next(secs->pdata[n]);
    opt_start(id, 0);
}

static void app_options(Item *it)
{
    panel_add(tr("explore_category_game/msg_game_start", "Start"), false, opt_start, it->arg, 0);
    GPtrArray *secs = tile_secondaries();
    if (secs)
        for (unsigned i = 0; i < secs->len; i++) {
            char *label = g_strdup_printf("Start on %s", (const char *)secs->pdata[i]);
            panel_add(label, false, opt_start_on, it->arg, (int)i);
            g_free(label);
        }
    panel_add(tr("explore_plugin_full/msg_info", "Information"), false, opt_info, it->arg, 0);
}

static void add_app(Level *l, const DesktopApp *a)
{
    Item *it = ui_item(l, a->id, a->name, a->comment);
    it->arg = g_strdup(a->id);
    it->activate = act_start;
    it->options = app_options;
    if (a->picture) {
        item_icon(it, IMG_PHOTO, a->icon, "app");
        it->icon.wide = true;
    } else if (a->icon && *a->icon)
        item_icon(it, IMG_THEME, a->icon, a->browser ? "browser" : "app");
    else
        item_icon(it, IMG_BUILTIN, a->browser ? "browser" : "app", NULL);
}

int apps_count(Column c, bool browsers)
{
    int n = 0;
    for (unsigned i = 0; apps && i < apps->len; i++) {
        const DesktopApp *a = apps->pdata[i];
        n += a->column == c && a->browser == browsers;
    }
    return n;
}

void apps_add_browsers(Level *l)
{
    for (unsigned i = 0; apps && i < apps->len; i++)
        if (((DesktopApp *)apps->pdata[i])->browser)
            add_app(l, apps->pdata[i]);
}

void apps_populate(Level *l)
{
    int c = atoi(l->arg);
    for (unsigned i = 0; apps && i < apps->len; i++) {
        const DesktopApp *a = apps->pdata[i];
        if ((int)a->column == c && !a->browser)
            add_app(l, a);
    }
    if (!l->items->len)
        ui_note(l, tr("explore_plugin_full/msg_error_no_title", "There are no titles."));
}

static void act_folder(Item *it)
{
    char *key = g_strconcat("apps:", it->arg, NULL);
    ui_push(key, it->title, apps_populate, it->arg);
    g_free(key);
}

void apps_add_folder(Level *l, Column c)
{
    int n = apps_count(c, false);
    if (!n)
        return;
    char *sub = g_strdup_printf(n == 1 ? "%d title" : "%d titles", n);
    Item *it = ui_item(l, "apps", c == COL_GAME ? NATIVE_GAMES : "Applications", sub);
    g_free(sub);
    it->arg = g_strdup_printf("%d", c);
    it->activate = act_folder;
    it->submenu = true;
    item_icon(it, IMG_BUILTIN, c == COL_GAME ? "game-folder" : c == COL_SETTINGS ? "setting" : "folder", NULL);
}
