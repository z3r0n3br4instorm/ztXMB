#include "media.h"
#include "musicplayer.h"
#include "app.h"
#include "apps.h"
#include "drives.h"
#include "files.h"
#include "games.h"
#include "status.h"
#include "ui_state.h"
#include "util.h"
#include <string.h>
#include <sys/stat.h>

#ifdef __APPLE__ /* what the user chose in the Finder */
#define PHOTO_PROGRAM "open"
#define MUSIC_PROGRAM "open"
#define VIDEO_PROGRAM "open"
#else
#define PHOTO_PROGRAM (have_program("imv") ? "imv" : "mpv --image-display-duration=inf")
#define MUSIC_PROGRAM "mpv --force-window=immediate"
#define VIDEO_PROGRAM "mpv"
#endif

typedef struct { char *name, *path, *duration, *art_path; bool dir; gint64 mtime; guint64 size; } Entry;

typedef struct {
    MediaKind kind;
    char *path;
    GPtrArray *entries;  /* NULL while it is read for the first time */
    bool failed, busy;
    bool again;          /* changed while it was being read */
    bool more;           /* than are listed */
    unsigned serial;     /* tells a reader that its folder was forgotten */
    char *select;        /* name for the cursor once it has been read */
} Dir;

#define MOST 5000

static GHashTable *dirs;             /* "kind:path" -> Dir */
static bool by_date[MEDIA_COUNT];
static PanelFn pick_fn;     /* for columns whose arg has a 'p' after the kind */

static const char *const exts[MEDIA_COUNT] = {
    " jpg jpeg png ",
    " mp3 flac ogg oga opus m4a aac wav wma aiff aif ape mka mpc wv ",
    " mp4 mkv webm avi mov m4v mpg mpeg ts m2ts mts wmv flv ogv 3gp vob ",
    " exe msi iso cso chd bin cue pbp gcm rvz wbfs wad ciso gcz m3u elf pkg pup rom rap ",
    NULL, NULL,
};
static const char *const kind_name[] = {"photo", "music", "video", "game", "files", "folders"};
static const char *const file_icon[] = {"file-photo", "file-music", "file-video", "file", "file", "file"};
static const char *const folder_icon[] = {"folder-photo", "folder-music", "folder-video", "folder", "folder", "folder"};

char *format_size(guint64 b) { return g_format_size(b); }

char *format_time(gint64 t)
{
    GDateTime *d = g_date_time_new_from_unix_local(t);
    if (!d)
        return g_strdup("");
    char *day = status_format_date(d), *clock = status_format_clock(d);
    char *s = g_strdup_printf("%s %s", day, clock);
    g_free(day);
    g_free(clock);
    g_date_time_unref(d);
    return s;
}

/* ---- reading a folder (worker thread) --------------------------------- */

static bool wanted(MediaKind k, const char *name)
{
    if (!exts[k])
        return k == MEDIA_FILES;
    const char *dot = strrchr(name, '.');
    if (!dot || strlen(dot) > 6 || !dot[1])
        return false;
    char *low = g_ascii_strdown(dot + 1, -1), *pat = g_strdup_printf(" %s ", low);
    bool hit = strstr(exts[k], pat) != NULL;
    g_free(low);
    g_free(pat);
    return hit;
}

MediaKind media_kind(const char *name)
{
    for (int k = 0; k < MEDIA_FILES; k++)
        if (wanted(k, name))
            return k;
    return MEDIA_FILES;
}

char *media_name(const char *path)
{
    char *base = g_path_get_basename(path), *s = g_utf8_make_valid(base, -1);
    g_free(base);
    for (char *p = s; *p; p++) /* no line breaks into a dialog */
        if ((unsigned char)*p < 0x20 || *p == 0x7f)
            *p = ' ';
    return s;
}

bool path_inside(const char *path, const char *root)
{
    size_t n = strlen(root);
    while (n && root[n - 1] == '/')
        n--;
    return !strncmp(path, root, n) && (!path[n] || path[n] == '/');
}

static void entry_free(void *p)
{
    Entry *e = p;
    g_free(e->name);
    g_free(e->path);
    g_free(e->duration);
    g_free(e->art_path);
    g_free(e);
}

static char *format_duration_ps3(double sec)
{
    if (sec <= 0.0)
        return NULL;
    int total = (int)(sec + 0.5);
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    if (h > 0)
        return g_strdup_printf("%d'%02d'%02d\"", h, m, s);
    return g_strdup_printf("%d'%02d\"", m, s);
}

static char *probe_duration(const char *path, gint64 mtime)
{
    static GMutex lock;
    static GHashTable *cache;
    char *ckey = g_strdup_printf("%s:%" G_GINT64_FORMAT, path, mtime);
    g_mutex_lock(&lock);
    if (!cache)
        cache = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    const char *hit = g_hash_table_lookup(cache, ckey);
    if (hit) {
        char *res = *hit ? g_strdup(hit) : NULL;
        g_mutex_unlock(&lock);
        g_free(ckey);
        return res;
    }
    g_mutex_unlock(&lock);

    char *argv[] = {"ffprobe", "-v", "error", "-show_entries", "format=duration",
                    "-of", "default=noprint_wrappers=1:nokey=1", (char *)path, NULL};
    char *out = NULL;
    char *formatted = NULL;
    int status = 0;
    if (g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDERR_TO_DEV_NULL,
                     NULL, NULL, &out, NULL, &status, NULL) &&
        status == 0 && out && *out) {
        double sec = g_ascii_strtod(g_strstrip(out), NULL);
        formatted = format_duration_ps3(sec);
    }
    g_free(out);

    g_mutex_lock(&lock);
    g_hash_table_insert(cache, ckey, g_strdup(formatted ? formatted : ""));
    g_mutex_unlock(&lock);
    return formatted;
}

typedef struct { MediaKind kind; char *path; unsigned serial; bool more; GPtrArray *out; } Read;

static void read_work(void *p)
{
    Read *r = p;
    GDir *d = g_dir_open(r->path, 0, NULL);
    if (!d)
        return;
    r->out = g_ptr_array_new_with_free_func(entry_free);
    const char *n;
    while ((n = g_dir_read_name(d))) {
        if (n[0] == '.')
            continue;
        if (r->out->len >= MOST) {
            r->more = true;
            break;
        }
        char *path = g_build_filename(r->path, n, NULL);
        struct stat st;
        /* The file manager also shows links that lead nowhere, and special files. */
        bool all = r->kind == MEDIA_FILES;
        bool ok = stat(path, &st) == 0 || (all && lstat(path, &st) == 0);
        bool dir = ok && S_ISDIR(st.st_mode);
        if (!ok || (!dir && ((!all && !S_ISREG(st.st_mode)) || !wanted(r->kind, n)))) {
            g_free(path);
            continue;
        }
        Entry *e = g_new0(Entry, 1);
        char *dur = (r->kind == MEDIA_MUSIC && !dir) ? probe_duration(path, st.st_mtime) : NULL;
        char *art = (r->kind == MEDIA_MUSIC && !dir) ? musicplayer_art_for(path) : NULL;
        *e = (Entry){media_name(n), path, dur, art, dir, st.st_mtime, st.st_size};
        g_ptr_array_add(r->out, e);
    }
    g_dir_close(d);
}

static char *dir_key(MediaKind k, const char *path)
{
    return g_strdup_printf("dir:%s:%s", kind_name[k], path);
}

static void read_done(void *p);

static void read_start(Dir *d)
{
    Read *r = g_new0(Read, 1);
    r->kind = d->kind;
    r->path = g_strdup(d->path);
    r->serial = d->serial;
    d->busy = true;
    d->again = false;
    job_run(read_work, read_done, r);
}

static void read_done(void *p)
{
    Read *r = p;
    char *key = dir_key(r->kind, r->path);
    Dir *d = g_hash_table_lookup(dirs, key);
    if (!d || d->serial != r->serial) { /* forgotten meanwhile */
        if (r->out)
            g_ptr_array_free(r->out, TRUE);
    } else {
        if (d->entries)
            g_ptr_array_free(d->entries, TRUE);
        d->entries = r->out;
        d->failed = !r->out;
        d->more = r->more;
        d->busy = false;
        if (d->again)
            read_start(d);
        ui_rebuild(key);
        if (r->kind < MEDIA_GAME)
            ui_rebuild("cat:");
        if (d->select && !d->busy) {
            char *item = g_build_filename(r->path, d->select, NULL);
            ui_select_item(key, item);
            g_free(item);
            g_clear_pointer(&d->select, g_free);
        }
    }
    g_free(key);
    g_free(r->path);
    g_free(r);
}

static Dir *dir_get(MediaKind k, const char *path, bool reload)
{
    if (!dirs)
        dirs = g_hash_table_new(g_str_hash, g_str_equal);
    char *key = dir_key(k, path);
    Dir *d = g_hash_table_lookup(dirs, key);
    bool fresh = !d;
    if (fresh) {
        d = g_new0(Dir, 1);
        d->kind = k;
        d->path = g_strdup(path);
        static unsigned serial;
        d->serial = ++serial;
        g_hash_table_insert(dirs, key, d);
    } else {
        g_free(key);
    }
    if (d->busy)
        d->again |= reload;
    else if (fresh || reload)
        read_start(d);
    return d;
}

/* ---- items ------------------------------------------------------------ */

void media_open(const char *path, int kind)
{
    char *name = media_name(path);
    if (kind == MEDIA_PHOTO)
        open_with("photo_command", PHOTO_PROGRAM,
                  path, name);
    else if (kind == MEDIA_MUSIC)
        open_with("music_command", MUSIC_PROGRAM, path, name);
    else
        open_with("video_command", VIDEO_PROGRAM, path, name);
    g_free(name);
}

static void act_file(Item *it)
{
    if (it->num == MEDIA_GAME) {
        games_ask_add(it->arg, 0);
    } else if (it->num == MEDIA_MUSIC) {
        const Level *l = ui_level();
        GPtrArray *list = g_ptr_array_new_with_free_func(g_free);
        int start_idx = 0;
        if (l && l->items) {
            for (unsigned i = 0; i < l->items->len; i++) {
                const Item *o = l->items->pdata[i];
                if (o->num == MEDIA_MUSIC && !o->submenu && o->arg && *o->arg) {
                    if (!g_strcmp0(o->arg, it->arg))
                        start_idx = (int)list->len;
                    g_ptr_array_add(list, g_strdup(o->arg));
                }
            }
        }
        musicplayer_play(it->arg, (char **)list->pdata, (int)list->len, start_idx);
        g_ptr_array_free(list, TRUE);
    } else {
        media_open(it->arg, it->num);
    }
}

static void act_pick(Item *it)
{
    PanelFn fn = pick_fn;
    char *path = g_strdup(it->arg);
    fn(path, 0);
    g_free(path);
}

void media_info(const char *path, int unused)
{
    (void)unused;
    struct stat st;
    char *base = media_name(path), *dir = g_path_get_dirname(path);
    dialog_info(base, NULL);
    if (stat(path, &st) == 0 || lstat(path, &st) == 0) {
        char *when = format_time(st.st_mtime), *size = format_size(st.st_size);
        dialog_line("Updated", when);
        if (S_ISREG(st.st_mode))
            dialog_line(tr("explore_plugin_full/msg_size", "Size"), size);
        g_free(when);
        g_free(size);
    }
    dialog_line("Location", dir);
    g_free(dir);
    g_free(base);
}

static void set_sort(const char *arg, int v)
{
    (void)arg;
    by_date[v / 2] = v % 2;
    ui_rebuild("dir:");
    ui_rebuild("cat:");
}

static void do_reload(const char *arg, int n)
{
    (void)arg, (void)n;
    media_refresh();
}

void media_sort_panel(const char *arg, int kind)
{
    (void)arg;
    panel_begin("Sort By");
    panel_add("Title", !by_date[kind], set_sort, NULL, kind * 2);
    panel_add("Date", by_date[kind], set_sort, NULL, kind * 2 + 1);
    panel_show();
}

static void act_dir(Item *it);

static void file_options(Item *it)
{
    if (!it->submenu && it->num == MEDIA_GAME)
        panel_add("Add Game", false, games_ask_add, it->arg, 0);
    else if (!it->submenu)
        panel_add(it->num == MEDIA_PHOTO ? "Display" : "Play", false, media_open, it->arg, it->num);
    panel_add(tr("explore_plugin_full/msg_sort", "Sort By"), false, media_sort_panel, NULL, it->num);
    panel_add("Refresh", false, do_reload, NULL, 0);
    panel_add(tr("explore_plugin_full/msg_info", "Information"), false, media_info, it->arg, it->num);
}

static int cmp(const void *a, const void *b, void *date)
{
    const Entry *x = *(Entry *const *)a, *y = *(Entry *const *)b;
    if (x->dir != y->dir)
        return x->dir ? -1 : 1;
    if (date && x->mtime != y->mtime)
        return x->mtime > y->mtime ? -1 : 1;
    return g_utf8_collate(x->name, y->name);
}

static void add_entries(Level *l, MediaKind k, const char *path, bool pick)
{
    Dir *d = dir_get(k, path, false);
    if (k == MEDIA_FOLDERS)
        files_add_paste(l, path);
    if (!d->entries) {
        ui_note(l, d->failed ? tr("system_plugin/msg_error_cannot_access_folder", "The folder could not be accessed.")
                             : tr("explore_plugin_full/msg_wait", "Please wait..."));
        files_note(l, k, path);
        return;
    }
    g_ptr_array_sort_with_data(d->entries, cmp, GINT_TO_POINTER((int)by_date[k]));
    for (unsigned i = 0; i < d->entries->len; i++) {
        const Entry *e = d->entries->pdata[i];
        if (k >= MEDIA_FILES && files_is_source(k, e->path))
            continue;
        char *when = (k == MEDIA_MUSIC && !e->dir) ? NULL : format_time(e->mtime);
        const char *sub = (k == MEDIA_MUSIC && !e->dir) ? (e->duration ? e->duration : "") : when;
        Item *it = ui_item(l, e->path, e->name, sub);
        g_free(when);
        it->arg = g_strdup(e->path);
        it->num = k;
        it->options = pick ? NULL : file_options;
        it->submenu = e->dir;
        it->activate = e->dir ? act_dir : pick ? act_pick : act_file;
        if (e->dir)
            item_icon(it, IMG_BUILTIN, folder_icon[k], NULL);
        else if (k == MEDIA_PHOTO)
            item_icon(it, IMG_PHOTO, e->path, file_icon[k]);
        else if (k == MEDIA_VIDEO)
            item_icon(it, IMG_VIDEO, e->path, file_icon[k]);
        else if (k == MEDIA_MUSIC && e->art_path)
            item_icon(it, IMG_PHOTO, e->art_path, file_icon[k]);
        else
            item_icon(it, IMG_BUILTIN, file_icon[k], NULL);
        if (k >= MEDIA_FILES) {
            files_item(it, e->size);
            continue;
        }
        /* Titles are shown without the extension, as the XMB does. */
        char *dot = e->dir || k == MEDIA_GAME ? NULL : strrchr(it->title, '.');
        if (dot && dot != it->title) {
            if (k == MEDIA_MUSIC && dot[1] && strlen(dot + 1) <= 6)
                it->value = g_ascii_strup(dot + 1, -1);
            *dot = 0;
        }
    }
    if (d->more && k >= MEDIA_FILES)
        ui_note(l, "There are more files. They cannot be shown.");
    if (!l->items->len) { /* a drive above is something, too */
        ui_note(l, tr("explore_plugin_full/msg_error_no_title", "There are no titles."));
        files_note(l, k, path);
    }
}

static void populate_dir(Level *l)
{
    int k = l->arg[0] - '0';
    add_entries(l, k, media_level_path(l), l->arg[1] == 'p');
}

const char *media_level_path(const Level *l)
{
    return g_str_has_prefix(l->key, "dir:") ? strchr(l->arg, '/') : NULL;
}

static void push_dir(MediaKind k, const char *path, const char *title, bool pick)
{
    char *key = dir_key(k, path), *arg = g_strdup_printf("%d%s%s", k, pick ? "p" : "", path);
    dir_get(k, path, true);
    ui_push(key, title, populate_dir, arg);
    g_free(key);
    g_free(arg);
}

void media_push(MediaKind k, const char *path, const char *title) { push_dir(k, path, title, false); }

static void act_dir(Item *it)
{
    const Level *l = ui_level();
    push_dir(it->num, it->arg, it->title, media_level_path(l) && l->arg[1] == 'p');
}

static const char *root_of(MediaKind k)
{
    static const GUserDirectory u[] = {G_USER_DIRECTORY_PICTURES, G_USER_DIRECTORY_MUSIC,
                                       G_USER_DIRECTORY_VIDEOS};
    const char *p = k < MEDIA_GAME ? g_get_user_special_dir(u[k]) : NULL;
    return p && strcmp(p, g_get_home_dir()) ? p : NULL;
}

void media_root(MediaKind k, Level *l)
{
    const char *p = root_of(k);
    if (p && g_file_test(p, G_FILE_TEST_IS_DIR))
        add_entries(l, k, p, false);
    else if (!l->items->len)
        ui_note(l, tr("explore_plugin_full/msg_error_no_title", "There are no titles."));
}

void media_refresh(void)
{
    if (!dirs)
        return;
    GHashTableIter it;
    void *v;
    g_hash_table_iter_init(&it, dirs);
    while (g_hash_table_iter_next(&it, NULL, &v))
        dir_get(((Dir *)v)->kind, ((Dir *)v)->path, true);
}

void media_reload(const char *path, const char *select)
{
    for (int k = 0; dirs && k < MEDIA_COUNT; k++) {
        char *key = dir_key(k, path);
        Dir *d = g_hash_table_lookup(dirs, key);
        g_free(key);
        if (!d)
            continue;
        g_free(d->select);
        d->select = g_strdup(select);
        dir_get(k, path, true);
    }
}

static gboolean below(void *key, void *value, void *root)
{
    Dir *d = value;
    if (!path_inside(d->path, root))
        return FALSE;
    if (d->entries)
        g_ptr_array_free(d->entries, TRUE);
    g_free(d->path);
    g_free(d->select);
    g_free(d);
    g_free(key);
    return TRUE;
}

void media_forget(const char *path)
{
    if (dirs)
        g_hash_table_foreach_remove(dirs, below, (void *)path);
}

void media_each(const char *path, MediaEach fn, void *user)
{
    const Dir *d = dir_get(MEDIA_FILES, path, false);
    for (unsigned i = 0; d->entries && i < d->entries->len; i++) {
        const Entry *e = d->entries->pdata[i];
        fn(e->name, e->path, e->dir, e->size, user);
    }
}

void media_pick(MediaKind k, const char *title, const char *dir, PanelFn fn)
{
    pick_fn = fn;
    push_dir(k, dir, title, true);
}
