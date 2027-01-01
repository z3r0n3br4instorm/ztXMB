#include "util.h"
#include "app.h"
#include "metrics.h"
#include <glib-unix.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

/* ---- assets ----------------------------------------------------------- */

static char *asset_dir;

void asset_set_dir(const char *dir)
{
    g_free(asset_dir);
    asset_dir = g_strdup(dir);
}

#ifdef __APPLE__
/* The folder with the program in it: XMB.app/Contents/MacOS, or that of the build. */
static char *program_dir(void)
{
    char exe[4096];
    uint32_t n = sizeof exe;
    if (_NSGetExecutablePath(exe, &n) != 0)
        return NULL;
    char *real = g_canonicalize_filename(exe, NULL), *dir = g_path_get_dirname(real);
    g_free(real);
    return dir;
}

static const char *bundle_assets(void)
{
    static gsize once;
    static char *dir;
    if (g_once_init_enter(&once)) {
        char *macos = program_dir();
        if (macos)
            dir = g_build_filename(macos, "..", "Resources", "assets", NULL);
        g_free(macos);
        g_once_init_leave(&once, 1);
    }
    return dir;
}

void mac_environment(void)
{
    char *dir = program_dir(), *tools = NULL, *fonts = NULL;
    if (!g_getenv("LANG") && !g_getenv("LC_ALL") && !g_getenv("LC_CTYPE"))
        g_setenv("LC_CTYPE", "UTF-8", TRUE); /* the Finder tells us nothing */
    if (dir) {
        fonts = g_build_filename(dir, "..", "Resources", "fonts.conf", NULL);
        if (g_file_test(fonts, G_FILE_TEST_EXISTS))
            g_setenv("FONTCONFIG_FILE", fonts, FALSE);
        tools = g_build_filename(dir, "..", "Resources", "tools", NULL);
        if (!g_file_test(tools, G_FILE_TEST_IS_DIR)) {
            g_free(tools);
            tools = g_strdup(dir); /* the build puts them there */
        }
    }
    /* Without the developer tools /usr/bin/python3 only asks whether to install them. */
    if (!g_file_test("/Library/Developer/CommandLineTools/usr/bin/python3", G_FILE_TEST_EXISTS) &&
        !g_file_test("/Applications/Xcode.app/Contents/Developer/usr/bin/python3", G_FILE_TEST_EXISTS))
        g_clear_pointer(&tools, g_free);
    const char *old = g_getenv("PATH");
    char *path = g_strjoin(":", old && *old ? old : "/usr/bin:/bin:/usr/sbin:/sbin", "/opt/homebrew/bin",
                           "/usr/local/bin", tools, NULL);
    g_setenv("PATH", path, TRUE);
    g_free(path), g_free(tools), g_free(fonts), g_free(dir);
}
#endif

static int boot_theme_id; /* 0 = 4.92, 1 = 0.90-hybrid, 2 = 0.90-classic */

static int parse_xmb_theme(const char *s)
{
    if (!g_strcmp0(s, "0.90-hybrid"))
        return 1;
    if (!g_strcmp0(s, "0.90-classic"))
        return 2;
    return 0;
}

const char *xmb_theme_active(void)
{
    return boot_theme_id == 1 ? "0.90-hybrid" : boot_theme_id == 2 ? "0.90-classic" : "4.92";
}

bool xmb_theme_is_090(void) { return boot_theme_id != 0; }

char *asset_path(const char *rel)
{
    if (asset_dir) {
        char *p = *asset_dir ? g_build_filename(asset_dir, rel, NULL) : NULL;
        if (p && g_file_test(p, G_FILE_TEST_EXISTS))
            return p;
        g_free(p);
        return NULL;
    }
    const char *theme_name = boot_theme_id == 1 ? "0.90-hybrid"
                           : boot_theme_id == 2 ? "0.90-classic"
                                                : NULL;
    char *theme_dir = theme_name
                          ? g_build_filename(g_get_user_data_dir(), "zrn-xmb", "themes", theme_name, "assets", NULL)
                          : NULL;
#ifdef __APPLE__
    char *sys_theme_dir = theme_name
                              ? g_build_filename(bundle_assets() ? bundle_assets() : XMB_SOURCE_ASSETS,
                                                 "themes", theme_name, "assets", NULL)
                              : NULL;
    const char *dirs[] = {g_getenv("ZRN_XMB_ASSETS"), theme_dir, sys_theme_dir, bundle_assets(), XMB_SOURCE_ASSETS};
#else
    char *sys_theme_dir = theme_name
                              ? g_build_filename("/usr/share/zrn-xmb/assets", "themes", theme_name, "assets", NULL)
                              : NULL;
    const char *dirs[] = {g_getenv("ZRN_XMB_ASSETS"), theme_dir, sys_theme_dir, "/usr/share/zrn-xmb/assets"};
#endif
    char *hit = NULL;
    for (unsigned i = 0; i < G_N_ELEMENTS(dirs) && !hit; i++) {
        if (!dirs[i] || !*dirs[i])
            continue;
        char *p = g_build_filename(dirs[i], rel, NULL);
        if (g_file_test(p, G_FILE_TEST_EXISTS))
            hit = p;
        else
            g_free(p);
    }
    g_free(theme_dir);
    g_free(sys_theme_dir);
    return hit;
}

/* ---- metrics ---------------------------------------------------------- */

Metrics M;

void metrics_load(void)
{
#define X(name, def) M.name = def;
    METRICS(X)
#undef X
    char *path = asset_path("layout/shell-metrics.json");
    Json *j = path ? json_load(path) : NULL;
#define X(name, def) M.name = json_num(j, #name, M.name);
    METRICS(X)
#undef X
    json_free(j);
    g_free(path);
}

/* ---- configuration ---------------------------------------------------- */

static GKeyFile *conf;
static char *conf_path;

void config_load(void)
{
    conf = g_key_file_new();
    conf_path = g_build_filename(g_get_user_config_dir(), "zrn-xmb", "shell.conf", NULL);
    g_key_file_load_from_file(conf, conf_path, G_KEY_FILE_KEEP_COMMENTS, NULL);
    const char *env_theme = g_getenv("ZRN_XMB_THEME");
    if (env_theme && *env_theme) {
        boot_theme_id = parse_xmb_theme(env_theme);
    } else {
        char *t = config_str("xmb_theme", "4.92");
        boot_theme_id = parse_xmb_theme(t);
        g_free(t);
    }
}

char *config_str(const char *key, const char *def)
{
    char *v = g_key_file_get_string(conf, "shell", key, NULL);
    return v ? v : g_strdup(def);
}

int config_int(const char *key, int def)
{
    GError *err = NULL;
    int v = g_key_file_get_integer(conf, "shell", key, &err);
    if (err) {
        g_error_free(err);
        return def;
    }
    return v;
}

static void config_save(void)
{
    if (app.offscreen) /* tests must not change the user's settings */
        return;
    char *dir = g_path_get_dirname(conf_path);
    GError *err = NULL;
    g_mkdir_with_parents(dir, 0700);
    if (!g_key_file_save_to_file(conf, conf_path, &err)) {
        g_printerr("cannot save settings: %s\n", err->message);
        g_error_free(err);
    }
    g_free(dir);
}

void config_set_str(const char *key, const char *val)
{
    g_key_file_set_string(conf, "shell", key, val);
    config_save();
}

void config_set_int(const char *key, int val)
{
    g_key_file_set_integer(conf, "shell", key, val);
    config_save();
}

/* ---- JSON ------------------------------------------------------------- */

typedef struct { const char *p; int depth; } JP;

static void ws(JP *s)
{
    while (*s->p == ' ' || *s->p == '\t' || *s->p == '\n' || *s->p == '\r')
        s->p++;
}

static int hex4(const char *p)
{
    int v = 0;
    for (int i = 0; i < 4; i++) {
        int d = g_ascii_xdigit_value(p[i]);
        if (d < 0)
            return -1;
        v = v * 16 + d;
    }
    return v;
}

static char *jstring(JP *s)
{
    if (*s->p != '"')
        return NULL;
    GString *o = g_string_new(NULL);
    for (s->p++; *s->p != '"'; s->p++) {
        if (!*s->p)
            goto bad;
        if (*s->p != '\\') {
            g_string_append_c(o, *s->p);
            continue;
        }
        s->p++;
        const char *from = "\"\\/bfnrt", *to = "\"\\/\b\f\n\r\t", *k;
        if (*s->p == 'u') {
            int c = hex4(s->p + 1);
            if (c < 0)
                goto bad;
            s->p += 4;
            if (c >= 0xD800 && c < 0xDC00 && s->p[1] == '\\' && s->p[2] == 'u') {
                int lo = hex4(s->p + 3);
                if (lo >= 0xDC00 && lo < 0xE000) {
                    c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                    s->p += 6;
                }
            }
            g_string_append_unichar(o, c && g_unichar_validate(c) ? (gunichar)c : 0xFFFD);
        } else if (*s->p && (k = strchr(from, *s->p))) {
            g_string_append_c(o, to[k - from]);
        } else {
            goto bad;
        }
    }
    s->p++;
    return g_string_free(o, FALSE);
bad:
    g_string_free(o, TRUE);
    return NULL;
}

static Json *jvalue(JP *s)
{
    if (s->depth > 64)
        return NULL;
    ws(s);
    Json *j = g_new0(Json, 1);
    if (*s->p == '{' || *s->p == '[') {
        bool obj = *s->p++ == '{';
        char end = obj ? '}' : ']';
        j->type = obj ? J_OBJ : J_ARR;
        j->kids = g_ptr_array_new_with_free_func((GDestroyNotify)json_free);
        s->depth++;
        ws(s);
        while (*s->p != end) {
            char *key = NULL;
            if (obj) {
                if (!(key = jstring(s)))
                    goto bad;
                ws(s);
                if (*s->p++ != ':') {
                    g_free(key);
                    goto bad;
                }
            }
            Json *kid = jvalue(s);
            if (!kid) {
                g_free(key);
                goto bad;
            }
            kid->key = key;
            g_ptr_array_add(j->kids, kid);
            ws(s);
            if (*s->p == ',') {
                s->p++;
                ws(s);
            } else if (*s->p != end) {
                goto bad;
            }
        }
        s->p++;
        s->depth--;
        return j;
    }
    if (*s->p == '"') {
        j->type = J_STR;
        if (!(j->str = jstring(s)))
            goto bad;
        return j;
    }
    if (g_str_has_prefix(s->p, "null")) {
        s->p += 4;
        return j;
    }
    if (g_str_has_prefix(s->p, "true") || g_str_has_prefix(s->p, "false")) {
        j->type = J_BOOL;
        j->num = *s->p == 't';
        s->p += *s->p == 't' ? 4 : 5;
        return j;
    }
    char *end;
    j->type = J_NUM;
    j->num = g_ascii_strtod(s->p, &end);
    if (end == s->p)
        goto bad;
    s->p = end;
    return j;
bad:
    json_free(j);
    return NULL;
}

Json *json_parse(const char *text)
{
    JP s = {text, 0};
    Json *j = jvalue(&s);
    if (j) {
        ws(&s);
        if (*s.p) {
            json_free(j);
            return NULL;
        }
    }
    return j;
}

Json *json_load(const char *path)
{
    char *text = NULL;
    if (!g_file_get_contents(path, &text, NULL, NULL))
        return NULL;
    Json *j = json_parse(text);
    if (!j)
        g_printerr("%s: not valid JSON\n", path);
    g_free(text);
    return j;
}

void json_free(Json *j)
{
    if (!j)
        return;
    if (j->kids)
        g_ptr_array_free(j->kids, TRUE);
    g_free(j->str);
    g_free(j->key);
    g_free(j);
}

void json_quote(GString *out, const char *s)
{
    g_string_append_c(out, '"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\')
            g_string_append_c(out, '\\');
        if ((unsigned char)*s < 0x20)
            g_string_append_printf(out, "\\u%04x", *s);
        else
            g_string_append_c(out, *s);
    }
    g_string_append_c(out, '"');
}

const Json *json_get(const Json *obj, const char *key)
{
    if (!obj || obj->type != J_OBJ)
        return NULL;
    for (unsigned i = 0; i < obj->kids->len; i++) {
        const Json *k = obj->kids->pdata[i];
        if (!strcmp(k->key, key))
            return k;
    }
    return NULL;
}

const char *json_str(const Json *obj, const char *key, const char *def)
{
    const Json *j = json_get(obj, key);
    return j && j->type == J_STR ? j->str : def;
}

double json_num(const Json *obj, const char *key, double def)
{
    const Json *j = json_get(obj, key);
    return j && j->type == J_NUM ? j->num : def;
}

bool json_true(const Json *obj, const char *key)
{
    const Json *j = json_get(obj, key);
    return j && (j->type == J_BOOL || j->type == J_NUM) && j->num != 0;
}

Json *json_records(const char *text)
{
    Json *all = json_parse(text);
    if (all && all->type == J_ARR)
        return all;
    Json *arr = g_new0(Json, 1);
    arr->type = J_ARR;
    arr->kids = g_ptr_array_new_with_free_func((GDestroyNotify)json_free);
    if (all) {
        g_ptr_array_add(arr->kids, all);
        return arr;
    }
    char **lines = g_strsplit(text, "\n", -1);
    for (char **l = lines; *l; l++) {
        Json *j = **l ? json_parse(*l) : NULL;
        if (j)
            g_ptr_array_add(arr->kids, j);
    }
    g_strfreev(lines);
    return arr;
}

const char *tr(const char *id, const char *def)
{
    static Json *strings;
    static bool tried;
    if (!tried) {
        tried = true;
        char *path = asset_path("strings/en.json");
        if (path)
            strings = json_load(path);
        g_free(path);
    }
    const char *slash = strchr(id, '/');
    if (!strings || !slash)
        return def;
    char *group = g_strndup(id, slash - id);
    const char *s = json_str(json_get(strings, group), slash + 1, NULL);
    g_free(group);
    return s && *s ? s : def;
}

char *asset_role(const char *role)
{
    if (strchr(role, '/')) /* already a file name */
        return asset_path(role);
    static Json *manifest;
    static GMutex lock; /* icons are resolved on worker threads */
    static bool tried;
    g_mutex_lock(&lock);
    if (!tried) {
        tried = true;
        char *path = asset_path("manifest.json");
        if (path)
            manifest = json_load(path);
        g_free(path);
    }
    g_mutex_unlock(&lock);
    const char *file = json_str(json_get(manifest, "roles"), role, NULL);
    return file ? asset_path(file) : NULL;
}

/* ---- jobs ------------------------------------------------------------- */

typedef struct { JobFn work, done; void *data; } Job;
static GThreadPool *pool;
static int n_jobs;

static gboolean job_done(void *p)
{
    Job *j = p;
    n_jobs--;
    j->done(j->data);
    g_free(j);
    return G_SOURCE_REMOVE;
}

static void job_thread(void *p, void *unused)
{
    (void)unused;
    Job *j = p;
    j->work(j->data);
    g_idle_add_full(G_PRIORITY_DEFAULT, job_done, j, NULL);
}

void job_run(JobFn work, JobFn done, void *data)
{
    if (!pool)
        pool = g_thread_pool_new(job_thread, NULL, 3, FALSE, NULL);
    Job *j = g_new(Job, 1);
    *j = (Job){work, done, data};
    n_jobs++;
    g_thread_pool_push(pool, j, NULL);
}

int jobs_pending(void) { return n_jobs; }

/* ---- subprocesses ----------------------------------------------------- */

typedef struct {
    GPid pid;
    int fd, status;
    bool exited, killed;
    unsigned io, timer;
    GString *out;
    ProcDone done;
    void *user;
} Proc;

static int n_procs;

int procs_pending(void) { return n_procs; }

static void proc_finish(Proc *p)
{
    if (!p->exited || p->fd >= 0)
        return;
    if (p->timer)
        g_source_remove(p->timer);
    n_procs--;
    bool ok = !p->killed && WIFEXITED(p->status) && WEXITSTATUS(p->status) == 0;
    if (p->done) {
        /* Output is shown to the user: keep it valid UTF-8. */
        char *text = g_utf8_make_valid(p->out->str, p->out->len);
        p->done(ok, text, p->user);
        g_free(text);
    }
    g_string_free(p->out, TRUE);
    g_free(p);
}

static void proc_close(Proc *p)
{
    if (p->fd >= 0)
        close(p->fd);
    p->fd = -1;
    p->io = 0;
}

static gboolean proc_read(int fd, GIOCondition cond, void *user)
{
    (void)cond;
    Proc *p = user;
    char buf[4096];
    ssize_t n = read(fd, buf, sizeof buf);
    if (n > 0) {
        if (p->out->len < 1 << 20)
            g_string_append_len(p->out, buf, n);
        return G_SOURCE_CONTINUE;
    }
    if (n < 0 && (errno == EAGAIN || errno == EINTR))
        return G_SOURCE_CONTINUE;
    proc_close(p);
    proc_finish(p);
    return G_SOURCE_REMOVE;
}

static void proc_exited(GPid pid, int status, void *user)
{
    Proc *p = user;
    g_spawn_close_pid(pid);
    p->exited = true;
    p->status = status;
    if (p->killed && p->fd >= 0) { /* a grandchild may hold the pipe open */
        g_source_remove(p->io);
        proc_close(p);
    }
    proc_finish(p);
}

static gboolean proc_timeout(void *user)
{
    Proc *p = user;
    p->timer = 0;
    p->killed = true;
    if (!p->exited) {
        kill(p->pid, SIGKILL);
        return G_SOURCE_REMOVE;
    }
    g_source_remove(p->io);
    proc_close(p);
    proc_finish(p);
    return G_SOURCE_REMOVE;
}

typedef struct { ProcDone done; void *user; bool ok; } Late;

static gboolean late_done(void *user)
{
    Late *l = user;
    n_procs--;
    if (l->done)
        l->done(l->ok, "", l->user);
    g_free(l);
    return G_SOURCE_REMOVE;
}

static void finish_later(ProcDone done, void *user, bool ok)
{
    Late *l = g_new(Late, 1);
    *l = (Late){done, user, ok};
    n_procs++;
    g_idle_add_full(G_PRIORITY_DEFAULT, late_done, l, NULL);
}

void proc_run(const char *const *argv, int timeout_ms, ProcDone done, void *user)
{
    Proc *p = g_new0(Proc, 1);
    GError *err = NULL;
    /* Tool output is parsed, so it must not be translated. */
    char **env = g_environ_setenv(g_get_environ(), "LC_ALL", "C.UTF-8", TRUE);
    bool ok = g_spawn_async_with_pipes(NULL, (char **)argv, env,
        G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_STDERR_TO_DEV_NULL,
        NULL, NULL, &p->pid, NULL, &p->fd, NULL, &err);
    g_strfreev(env);
    if (!ok) {
        g_printerr("%s: %s\n", argv[0], err->message);
        g_error_free(err);
        g_free(p);
        finish_later(done, user, false);
        return;
    }
    n_procs++;
    p->out = g_string_new(NULL);
    p->done = done;
    p->user = user;
    g_unix_set_fd_nonblocking(p->fd, TRUE, NULL);
    p->io = g_unix_fd_add(p->fd, G_IO_IN | G_IO_HUP | G_IO_ERR, proc_read, p);
    p->timer = g_timeout_add(timeout_ms, proc_timeout, p);
    g_child_watch_add(p->pid, proc_exited, p);
}

bool proc_pretend(const char *const *argv)
{
    static const char *const stand_ins[] = {"zrn-drives", "zrn-games", "zrn-files", "zrn-store", "ztxmb-install", NULL};
    if (!app.dry_run || (app.run_tools && g_strv_contains(stand_ins, argv[0])))
        return false;
    char *line = g_strjoinv(" ", (char **)argv);
    g_printerr("dry-run: %s\n", line);
    g_free(line);
    return true;
}

void proc_change(const char *const *argv, int timeout_ms, ProcDone done, void *user)
{
    if (proc_pretend(argv))
        finish_later(done, user, true);
    else
        proc_run(argv, timeout_ms, done, user);
}

bool have_program(const char *name)
{
    static GHashTable *seen;
    if (!seen)
        seen = g_hash_table_new(g_str_hash, g_str_equal);
    void *v = g_hash_table_lookup(seen, name);
    if (!v) {
        char *path = g_find_program_in_path(name);
        v = GINT_TO_POINTER(path ? 1 : 2);
        g_hash_table_insert(seen, g_strdup(name), v);
        g_free(path);
    }
    return GPOINTER_TO_INT(v) == 1;
}

char *read_file_line(const char *path)
{
    char *s = NULL;
    if (!g_file_get_contents(path, &s, NULL, NULL))
        return NULL;
    s[strcspn(s, "\n")] = 0;
    g_strstrip(s);
    if (!*s) {
        g_free(s);
        return NULL;
    }
    return s;
}

bool proc_said_ok(bool ok, const char *out)
{
    char *text = g_strchomp(g_strdup(out)), *last = strrchr(text, '\n');
    Json *j = ok ? json_parse(last ? last + 1 : text) : NULL;
    if (json_get(j, "ok") && !json_true(j, "ok"))
        ok = false;
    json_free(j);
    g_free(text);
    return ok;
}

const char *proc_error(const char *out, const char *fallback)
{
    static char *text;
    g_free(text);
    Json *j = json_parse(out);
    text = j && j->type == J_OBJ ? g_strdup(json_str(j, "error", json_str(j, "why", ""))) : NULL;
    json_free(j);
    if (!text)
        text = g_strstrip(g_strndup(out, 400));
    return *text ? text : fallback;
}
