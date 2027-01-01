#include "musicplayer.h"
#include "anim.h"
#include "audio.h"
#include "gfx.h"
#include "images.h"
#include "metrics.h"
#include "notify.h"
#include "settings.h"
#include "text.h"
#include "util.h"
#include "ui.h"
#include "ui_draw.h"
#include "vis_canyon.h"
#include <cairo.h>
#include <errno.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define S(v) ((v) * s)
#define HUD_TIMEOUT_S 5.0

enum {
    CTRL_PREV = 0,
    CTRL_PLAY,
    CTRL_NEXT,
    CTRL_SHUFFLE,
    CTRL_REPEAT,
    CTRL_BACK10,
    CTRL_FWD10,
    CTRL_VIS,
    CTRL_STOP,
    CTRL_COUNT
};

static struct {
    GPid pid;
    char *sock_path;
    int fd;
    GString *rx_buf;

    bool active;      /* mpv running / track loaded */
    bool open;        /* fullscreen player overlay visible */
    bool exiting;     /* short fade-out when leaving fullscreen player */
    bool paused;
    bool shuffle;
    int repeat_mode;  /* 0 = Off, 1 = Repeat All, 2 = Repeat One */
    bool cover_mode;  /* hold Square/X: fade visualizer off to centered album cover */
    float cover_alpha;
    bool panel_open;  /* Triangle control panel visible */
    int panel_sel;

    char *path;
    char *art_path;
    char *title;
    char *notified_path; /* last track path we sent a toast for */
    char *artist;
    char *album;
    char *codec;
    double pos_s;
    double dur_s;
    int volume;       /* 0..100 */

    double hud_at;    /* last time HUD was woken */
    double paused_at; /* when playback entered paused state (for 30s auto-stop) */
    double open_at;   /* when fullscreen player was opened (fade from black) */
    double exit_at;   /* when exiting fullscreen player (short fade to black) */
    float hud_alpha;
    double vis_toast_at;
    char *vis_toast;
    double vol_at;    /* last volume change (for visual volume popup) */
    bool icons_loaded;
    IconRef ic_play, ic_pause, ic_shuffle, ic_repeat, ic_repeat1, ic_vol;
    IconRef ic_cp[CTRL_COUNT], ic_cp_focus[CTRL_COUNT], ic_cp_shadow[CTRL_COUNT];
    IconRef ic_cp_pause, ic_cp_pause_focus, ic_cp_pause_shadow;
    int vis_mode;     /* 0 = Earth, 1 = Canyon (includes Volcano presets) */
    int vis_slot;     /* 0 = Earth, 1 = Canyon, 2 = Volcano */
    int earth_idx;
    int canyon_idx;
    int volcano_idx;
    int req_id;
    guint poll_src;
} MP;

static void hud_wake(void)
{
    double now = g_get_monotonic_time() / 1e6;
    MP.hud_at = now;
    if (app.now < now)
        app.now = now;
    if (app.wake)
        app.wake();
}

static void fmt_mmss(double sec, char *buf, size_t n)
{
    if (sec < 0)
        sec = 0;
    int total = (int)sec;
    g_snprintf(buf, n, "%d:%02d", total / 60, total % 60);
}

static char *pretty_codec(const char *raw, const char *path)
{
    if (raw && *raw) {
        if (g_str_has_prefix(raw, "mp3")) return g_strdup("MP3");
        if (!g_ascii_strcasecmp(raw, "flac")) return g_strdup("FLAC");
        if (!g_ascii_strcasecmp(raw, "aac")) return g_strdup("AAC");
        if (!g_ascii_strcasecmp(raw, "opus")) return g_strdup("OPUS");
        if (!g_ascii_strcasecmp(raw, "vorbis")) return g_strdup("OGG");
        if (g_str_has_prefix(raw, "pcm_")) return g_strdup("WAV");
        if (g_str_has_prefix(raw, "wma")) return g_strdup("WMA");
        if (!g_ascii_strcasecmp(raw, "alac")) return g_strdup("ALAC");
        if (!g_ascii_strcasecmp(raw, "ape")) return g_strdup("APE");
        return g_ascii_strup(raw, -1);
    }
    const char *dot = path ? strrchr(path, '.') : NULL;
    if (dot && dot[1] && strlen(dot + 1) <= 6)
        return g_ascii_strup(dot + 1, -1);
    return g_strdup("AUDIO");
}

static char *fallback_title(const char *path)
{
    if (!path || !*path)
        return g_strdup("Unknown Track");
    char *base = g_path_get_basename(path);
    char *dot = strrchr(base, '.');
    if (dot && dot != base)
        *dot = 0;
    return base;
}

static void push_card(void)
{
    if (!MP.active || MP.open) {
        notify_card_clear("local-music");
        return;
    }
    char sub[256];
    if (MP.artist && *MP.artist && MP.album && *MP.album)
        g_snprintf(sub, sizeof sub, "%s / %s", MP.artist, MP.album);
    else if (MP.artist && *MP.artist)
        g_strlcpy(sub, MP.artist, sizeof sub);
    else if (MP.album && *MP.album)
        g_snprintf(sub, sizeof sub, "- / %s", MP.album);
    else
        sub[0] = 0;

    char tl[16] = {0}, tr[16] = {0};
    bool has_prog = MP.dur_s > 0.0;
    if (has_prog) {
        fmt_mmss(MP.pos_s, tl, sizeof tl);
        fmt_mmss(MP.dur_s, tr, sizeof tr);
    }
    NotifyCard card = {
        .id = "local-music",
        .title = (MP.title && *MP.title) ? MP.title : "Playing",
        .sub = sub,
        .art_path = MP.art_path,
        .fallback = "file-music",
        .has_progress = has_prog,
        .progress = has_prog ? (float)CLAMP(MP.pos_s / MP.dur_s, 0.0, 1.0) : 0.0f,
        .time_left = has_prog ? tl : NULL,
        .time_right = has_prog ? tr : NULL,
    };
    notify_card_set(&card);
}

/* ---- asynchronous album art extraction (embedded + folder fallback) --- */

typedef struct {
    char *track_path;
    char *art_path;
} ArtJob;

static void maybe_notify_track(void)
{
    if (!MP.active || !MP.title || !*MP.title || !MP.path)
        return;
    if (!g_strcmp0(MP.notified_path, MP.path))
        return;
    g_free(MP.notified_path);
    MP.notified_path = g_strdup(MP.path);
    char *msg = (MP.artist && *MP.artist)
                ? g_strdup_printf("%s\n%s", MP.title, MP.artist)
                : g_strdup(MP.title);
    notify_ex("music", msg, SND_OK);
    g_free(msg);
}

static gboolean art_ready_cb(gpointer data)
{
    ArtJob *j = data;
    if (MP.active && MP.path && !strcmp(MP.path, j->track_path)) {
        g_free(MP.art_path);
        MP.art_path = j->art_path;
        j->art_path = NULL;
        push_card();
        ui_rebuild("cat:music");
        if (app.wake)
            app.wake();
    }
    g_free(j->track_path);
    g_free(j->art_path);
    g_free(j);
    return G_SOURCE_REMOVE;
}

static char *find_folder_cover(const char *track_path)
{
    static const char *const names[] = {
        "cover.jpg", "cover.jpeg", "cover.png",
        "folder.jpg", "folder.jpeg", "folder.png",
        "front.jpg", "front.jpeg", "front.png",
        "album.jpg", "album.jpeg", "album.png",
    };
    char *dir = g_path_get_dirname(track_path);
    GDir *d = g_dir_open(dir, 0, NULL);
    char *found = NULL;
    if (d) {
        const char *n;
        while ((n = g_dir_read_name(d)) && !found) {
            for (unsigned i = 0; i < G_N_ELEMENTS(names); i++) {
                if (!g_ascii_strcasecmp(n, names[i])) {
                    found = g_build_filename(dir, n, NULL);
                    break;
                }
            }
        }
        g_dir_close(d);
    }
    g_free(dir);
    return found;
}

char *musicplayer_art_for(const char *track_path)
{
    if (!track_path || !*track_path)
        return NULL;
    char *cache_dir = g_build_filename(g_get_user_cache_dir(), "zrn-xmb", "local-art", NULL);
    g_mkdir_with_parents(cache_dir, 0755);
    char *hash = g_compute_checksum_for_string(G_CHECKSUM_SHA1, track_path, -1);
    char *dest = g_strdup_printf("%s/%s.jpg", cache_dir, hash);
    char *tmp = g_strdup_printf("%s/%s.tmp.jpg", cache_dir, hash);
    g_free(hash);
    g_free(cache_dir);

    char *result = NULL;
    struct stat st;
    if (g_stat(dest, &st) == 0 && st.st_size > 0) {
        result = dest;
        dest = NULL;
    } else {
        char *argv[] = {"ffmpeg", "-y", "-v", "error", "-i", (char *)track_path,
                        "-map", "0:v:0", "-frames:v", "1", "-an",
                        "-vf", "scale='min(512,iw)':'-1'", tmp, NULL};
        int status = 0;
        if (g_spawn_sync(NULL, argv, NULL,
                         G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL,
                         NULL, NULL, NULL, NULL, &status, NULL) &&
            status == 0 && g_stat(tmp, &st) == 0 && st.st_size > 0) {
            g_rename(tmp, dest);
            result = dest;
            dest = NULL;
        } else {
            g_unlink(tmp);
            result = find_folder_cover(track_path);
        }
    }
    g_free(tmp);
    g_free(dest);
    return result;
}

static gpointer art_worker(gpointer data)
{
    ArtJob *j = data;
    j->art_path = musicplayer_art_for(j->track_path);
    g_idle_add(art_ready_cb, j);
    return NULL;
}

static void start_art_job(const char *track_path)
{
    g_clear_pointer(&MP.art_path, g_free);
    if (!track_path || !*track_path)
        return;
    ArtJob *j = g_new0(ArtJob, 1);
    j->track_path = g_strdup(track_path);
    GThread *t = g_thread_new("music-art", art_worker, j);
    g_thread_unref(t);
}

/* ---- minimal JSON string/number extractor for mpv IPC ----------------- */

static bool json_get_double(const char *json, const char *key, double *out)
{
    char pat[64];
    g_snprintf(pat, sizeof pat, "\"%s\":", key);
    const char *p = strstr(json, pat);
    if (!p)
        return false;
    p += strlen(pat);
    while (*p == ' ') p++;
    if (*p == 'n' || *p == '"')
        return false;
    char *end = NULL;
    double v = g_ascii_strtod(p, &end);
    if (end == p)
        return false;
    *out = v;
    return true;
}

static bool json_get_bool(const char *json, const char *key, bool *out)
{
    char pat[64];
    g_snprintf(pat, sizeof pat, "\"%s\":", key);
    const char *p = strstr(json, pat);
    if (!p)
        return false;
    p += strlen(pat);
    while (*p == ' ') p++;
    if (g_str_has_prefix(p, "true")) { *out = true; return true; }
    if (g_str_has_prefix(p, "false")) { *out = false; return true; }
    return false;
}

static char *json_get_str(const char *json, const char *key)
{
    char pat[64];
    g_snprintf(pat, sizeof pat, "\"%s\":\"", key);
    const char *p = strstr(json, pat);
    if (!p)
        return NULL;
    p += strlen(pat);
    GString *s = g_string_new(NULL);
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) {
            p++;
            if (*p == 'n') g_string_append_c(s, '\n');
            else if (*p == 't') g_string_append_c(s, '\t');
            else if (*p == '"' || *p == '\\' || *p == '/') g_string_append_c(s, *p);
            else g_string_append_c(s, *p);
        } else {
            g_string_append_c(s, *p);
        }
        p++;
    }
    return g_string_free(s, FALSE);
}

/* ---- mpv Unix socket IPC ---------------------------------------------- */

static void ipc_close(void)
{
    if (MP.fd >= 0) {
        close(MP.fd);
        MP.fd = -1;
    }
    if (MP.rx_buf)
        g_string_set_size(MP.rx_buf, 0);
}

static bool ipc_connect(void)
{
    if (MP.fd >= 0)
        return true;
    if (!MP.sock_path)
        return false;
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return false;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    g_strlcpy(addr.sun_path, MP.sock_path, sizeof addr.sun_path);
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        close(fd);
        return false;
    }
    MP.fd = fd;
    return true;
}

static void ipc_send(const char *json_line)
{
    if (!ipc_connect())
        return;
    size_t len = strlen(json_line);
    ssize_t wr = send(MP.fd, json_line, len, MSG_NOSIGNAL);
    if (wr < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
        ipc_close();
}

static void ipc_cmd(const char *cmd_json)
{
    char buf[512];
    int id = ++MP.req_id;
    g_snprintf(buf, sizeof buf, "{\"command\":%s,\"request_id\":%d}\n", cmd_json, id);
    ipc_send(buf);
}

static void handle_line(const char *line)
{
    int id = 0;
    double did = 0;
    if (json_get_double(line, "request_id", &did))
        id = (int)did;

    /* Simple request_id mapping: poll sends 1001..1007 */
    if (id == 1001) {
        bool p = false;
        if (json_get_bool(line, "data", &p) && p != MP.paused) {
            MP.paused = p;
            MP.paused_at = p ? (g_get_monotonic_time() / 1e6) : 0.0;
            ui_rebuild("cat:music");
            hud_wake();
        }
    } else if (id == 1002) {
        json_get_double(line, "data", &MP.pos_s);
        /* Fallback toast if track has no metadata tags after ~1.5 s. */
        if (MP.pos_s >= 1.5 && g_strcmp0(MP.notified_path, MP.path))
            maybe_notify_track();
    } else if (id == 1003) {
        json_get_double(line, "data", &MP.dur_s);
    } else if (id == 1004) {
        char *t = json_get_str(line, "data");
        if (t && *t && g_strcmp0(t, MP.title)) {
            g_free(MP.title);
            MP.title = t;
            t = NULL;
            ui_rebuild("cat:music");
            hud_wake();
        }
        g_free(t);
    } else if (id == 1005) {
        char *p = json_get_str(line, "data");
        if (p && *p && g_strcmp0(p, MP.path)) {
            g_free(MP.path);
            MP.path = p;
            g_free(MP.title);
            MP.title = fallback_title(MP.path);
            g_clear_pointer(&MP.artist, g_free);
            g_clear_pointer(&MP.album, g_free);
            start_art_job(MP.path);
            ui_rebuild("cat:music");
            p = NULL;
            hud_wake();
        }
        g_free(p);
    } else if (id == 1006) {
        char *c = json_get_str(line, "data");
        if (c && *c) {
            g_free(MP.codec);
            MP.codec = pretty_codec(c, MP.path);
        }
        g_free(c);
    } else if (id == 1007) {
        bool meta_changed = false;
        char *a = json_get_str(line, "artist");
        if (!a) a = json_get_str(line, "ARTIST");
        if (!a) a = json_get_str(line, "album_artist");
        if (a && *a) {
            if (g_strcmp0(a, MP.artist))
                meta_changed = true;
            g_free(MP.artist);
            MP.artist = a;
        } else {
            g_free(a);
        }
        char *al = json_get_str(line, "album");
        if (!al) al = json_get_str(line, "ALBUM");
        if (al && *al) {
            if (g_strcmp0(al, MP.album))
                meta_changed = true;
            g_free(MP.album);
            MP.album = al;
        } else {
            g_free(al);
        }
        if (meta_changed) {
            ui_rebuild("cat:music");
            push_card();
            hud_wake();
        }
        /* Wait until metadata arrives so the toast includes title AND artist. */
        maybe_notify_track();
    } else if (strstr(line, "\"event\":\"end-file\"") && strstr(line, "\"reason\":\"eof\"")) {
        /* Handled by playlist advance; if last track exits, child reap clears state */
    }
}

static void ipc_read(void)
{
    if (MP.fd < 0)
        return;
    if (!MP.rx_buf)
        MP.rx_buf = g_string_new(NULL);
    char tmp[2048];
    for (;;) {
        ssize_t n = recv(MP.fd, tmp, sizeof tmp, 0);
        if (n > 0) {
            g_string_append_len(MP.rx_buf, tmp, n);
        } else {
            if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK))
                ipc_close();
            break;
        }
    }
    char *nl;
    while ((nl = strchr(MP.rx_buf->str, '\n')) != NULL) {
        *nl = 0;
        if (MP.rx_buf->str[0])
            handle_line(MP.rx_buf->str);
        g_string_erase(MP.rx_buf, 0, (nl - MP.rx_buf->str) + 1);
    }
}

static void poll_properties(void)
{
    if (!MP.active || !ipc_connect())
        return;
    ipc_send("{\"command\":[\"get_property\",\"pause\"],\"request_id\":1001}\n"
             "{\"command\":[\"get_property\",\"time-pos\"],\"request_id\":1002}\n"
             "{\"command\":[\"get_property\",\"duration\"],\"request_id\":1003}\n"
             "{\"command\":[\"get_property\",\"media-title\"],\"request_id\":1004}\n"
             "{\"command\":[\"get_property\",\"path\"],\"request_id\":1005}\n"
             "{\"command\":[\"get_property\",\"audio-codec-name\"],\"request_id\":1006}\n"
             "{\"command\":[\"get_property\",\"metadata\"],\"request_id\":1007}\n");
    ipc_read();
}

static void on_mpv_exit(GPid pid, gint status, gpointer user)
{
    (void)status;
    (void)user;
    if (pid == MP.pid) {
        g_spawn_close_pid(pid);
        MP.pid = 0;
        ipc_close();
        if (MP.sock_path) {
            unlink(MP.sock_path);
            g_clear_pointer(&MP.sock_path, g_free);
        }
        MP.active = false;
        MP.open = false;
        MP.paused = false;
        MP.panel_open = false;
        MP.pos_s = 0;
        MP.dur_s = 0;
        g_clear_pointer(&MP.path, g_free);
        g_clear_pointer(&MP.art_path, g_free);
        g_clear_pointer(&MP.notified_path, g_free);
        g_clear_pointer(&MP.title, g_free);
        g_clear_pointer(&MP.artist, g_free);
        g_clear_pointer(&MP.album, g_free);
        g_clear_pointer(&MP.codec, g_free);
        notify_card_clear("local-music");
        ui_rebuild("cat:music");
        if (app.wake)
            app.wake();
    }
}

static gboolean on_poll_timer(gpointer user)
{
    (void)user;
    if (!MP.active) {
        MP.poll_src = 0;
        return G_SOURCE_REMOVE;
    }
    poll_properties();
    /* Stop mpv and clear the mini player card after 2 min paused in the background. */
    if (MP.paused && !MP.open && MP.paused_at > 0.0 &&
        (g_get_monotonic_time() / 1e6 - MP.paused_at >= 120.0)) {
        musicplayer_stop();
        return G_SOURCE_REMOVE;
    }
    push_card();
    return G_SOURCE_CONTINUE;
}

/* ---- public lifecycle & controls -------------------------------------- */

void musicplayer_init(void)
{
    MP.fd = -1;
    MP.volume = 100;
    MP.vis_mode = (theme.background == BG_CANYON) ? 1 : 0;
}

void musicplayer_shutdown(void)
{
    musicplayer_stop();
    if (MP.rx_buf) {
        g_string_free(MP.rx_buf, TRUE);
        MP.rx_buf = NULL;
    }
    g_clear_pointer(&MP.vis_toast, g_free);
}

void musicplayer_stop(void)
{
    if (MP.poll_src) {
        g_source_remove(MP.poll_src);
        MP.poll_src = 0;
    }
    if (MP.fd >= 0) {
        ipc_cmd("[\"quit\"]");
        ipc_close();
    }
    if (MP.pid > 0) {
        kill(MP.pid, SIGTERM);
        g_spawn_close_pid(MP.pid);
        MP.pid = 0;
    }
    if (MP.sock_path) {
        unlink(MP.sock_path);
        g_clear_pointer(&MP.sock_path, g_free);
    }
    MP.active = false;
    MP.open = false;
    MP.exiting = false;
    MP.paused = false;
    MP.paused_at = 0.0;
    MP.shuffle = false;
    MP.cover_mode = false;
    MP.cover_alpha = 0.0f;
    MP.panel_open = false;
    MP.pos_s = 0;
    MP.dur_s = 0;
    g_clear_pointer(&MP.path, g_free);
    g_clear_pointer(&MP.art_path, g_free);
    g_clear_pointer(&MP.notified_path, g_free);
    g_clear_pointer(&MP.title, g_free);
    g_clear_pointer(&MP.artist, g_free);
    g_clear_pointer(&MP.album, g_free);
    g_clear_pointer(&MP.codec, g_free);
    notify_card_clear("local-music");
    ui_rebuild("cat:music");
    if (app.wake)
        app.wake();
}

static void mpv_child_setup(gpointer user)
{
    (void)user;
    /* Ensure mpv exits if zrn-xmb-shell dies or the user logs out. */
    prctl(PR_SET_PDEATHSIG, SIGTERM);
}

void musicplayer_play(const char *path, char **playlist, int count, int start_idx)
{
    if (!path || !*path)
        return;
    /* Clicking the track that's already playing simply re-opens the fullscreen player. */
    if (MP.active && MP.path && !strcmp(MP.path, path)) {
        MP.open = true;
        MP.exiting = false;
        MP.panel_open = false;
        MP.open_at = g_get_monotonic_time() / 1e6;
        push_card();
        hud_wake();
        return;
    }
    musicplayer_stop();

    static int sock_seq;
    MP.sock_path = g_strdup_printf("/tmp/zrn-xmb-mpv-%d-%d.sock", (int)getpid(), ++sock_seq);
    unlink(MP.sock_path);

    GPtrArray *argv = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(argv, g_strdup("mpv"));
    g_ptr_array_add(argv, g_strdup("--no-video"));
    g_ptr_array_add(argv, g_strdup("--really-quiet"));
    g_ptr_array_add(argv, g_strdup("--no-terminal"));
    g_ptr_array_add(argv, g_strdup("--keep-open=no"));
    g_ptr_array_add(argv, g_strdup_printf("--volume=%d", MP.volume));
    if (MP.repeat_mode == 1)
        g_ptr_array_add(argv, g_strdup("--loop-playlist=inf"));
    else if (MP.repeat_mode == 2)
        g_ptr_array_add(argv, g_strdup("--loop-file=inf"));
    g_ptr_array_add(argv, g_strdup_printf("--input-ipc-server=%s", MP.sock_path));
    if (playlist && count > 0) {
        g_ptr_array_add(argv, g_strdup_printf("--playlist-start=%d", CLAMP(start_idx, 0, count - 1)));
        for (int i = 0; i < count; i++)
            g_ptr_array_add(argv, g_strdup(playlist[i]));
    } else {
        g_ptr_array_add(argv, g_strdup(path));
    }
    g_ptr_array_add(argv, NULL);

    GError *err = NULL;
    GPid pid = 0;
    if (!g_spawn_async(NULL, (char **)argv->pdata, NULL,
                       G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD,
                       mpv_child_setup, NULL, &pid, &err)) {
        g_warning("musicplayer: failed to spawn mpv: %s", err ? err->message : "?");
        g_clear_error(&err);
        g_ptr_array_free(argv, TRUE);
        g_clear_pointer(&MP.sock_path, g_free);
        return;
    }
    g_ptr_array_free(argv, TRUE);

    MP.pid = pid;
    MP.active = true;
    MP.open = true;
    MP.exiting = false;
    MP.paused = false;
    MP.shuffle = false;
    MP.panel_open = false;
    MP.panel_sel = CTRL_PLAY;
    MP.path = g_strdup(path);
    MP.title = fallback_title(path);
    MP.codec = pretty_codec(NULL, path);
    start_art_job(path);
    ui_rebuild("cat:music");
    MP.pos_s = 0;
    MP.dur_s = 0;
    MP.open_at = g_get_monotonic_time() / 1e6;
    MP.vis_mode = (theme.background == BG_CANYON) ? 1 : 0;

    g_child_watch_add(pid, on_mpv_exit, NULL);
    MP.poll_src = g_timeout_add(250, on_poll_timer, NULL);
    hud_wake();
}

bool musicplayer_open(void) { return MP.open && MP.active; }
bool musicplayer_is_playing(void) { return MP.active && !MP.paused; }
bool musicplayer_active(void) { return MP.active; }
bool musicplayer_wants_earth(void) { return MP.open && (!MP.cover_mode || MP.cover_alpha < 0.99f) && MP.vis_mode == 0; }
bool musicplayer_wants_canyon(void) { return MP.open && (!MP.cover_mode || MP.cover_alpha < 0.99f) && MP.vis_mode == 1; }

void musicplayer_toggle_cover_mode(void)
{
    if (!MP.open || !MP.active)
        return;
    MP.cover_mode = !MP.cover_mode;
    g_free(MP.vis_toast);
    MP.vis_toast = g_strdup(MP.cover_mode ? "Album Cover" : "Visualizer");
    MP.vis_toast_at = g_get_monotonic_time() / 1e6;
    audio_play(SND_DECIDE);
    hud_wake();
}

void musicplayer_tick(void)
{
    if (!MP.active)
        return;
    ipc_read();
    push_card();
}

void musicplayer_skip(int dir)
{
    if (!MP.active)
        return;
    /* Like the PS3/CD player: if >3 s into a track, Prev restarts it. */
    if (dir < 0 && MP.pos_s > 3.0) {
        ipc_cmd("[\"seek\",0,\"absolute\"]");
        MP.pos_s = 0.0;
    } else {
        ipc_cmd(dir > 0 ? "[\"playlist-next\",\"weak\"]" : "[\"playlist-prev\",\"weak\"]");
    }
    audio_play(SND_CURSOR);
    hud_wake();
}

void musicplayer_cycle_repeat(void)
{
    if (!MP.active)
        return;
    MP.repeat_mode = (MP.repeat_mode + 1) % 3;
    if (MP.repeat_mode == 0) {
        ipc_cmd("[\"set_property\",\"loop-file\",\"no\"]");
        ipc_cmd("[\"set_property\",\"loop-playlist\",\"no\"]");
    } else if (MP.repeat_mode == 1) {
        ipc_cmd("[\"set_property\",\"loop-file\",\"no\"]");
        ipc_cmd("[\"set_property\",\"loop-playlist\",\"inf\"]");
    } else {
        ipc_cmd("[\"set_property\",\"loop-file\",\"inf\"]");
        ipc_cmd("[\"set_property\",\"loop-playlist\",\"no\"]");
    }
    g_free(MP.vis_toast);
    MP.vis_toast = g_strdup(MP.repeat_mode == 0 ? "Repeat: Off"
                            : MP.repeat_mode == 1 ? "Repeat: All"
                                                  : "Repeat: One");
    MP.vis_toast_at = g_get_monotonic_time() / 1e6;
    audio_play(SND_DECIDE);
    hud_wake();
}

static void act_local_open(Item *it)
{
    (void)it;
    if (!MP.active)
        return;
    MP.open = true;
    MP.exiting = false;
    MP.panel_open = false;
    MP.open_at = g_get_monotonic_time() / 1e6;
    push_card();
    hud_wake();
}

static void opt_local_cmd(const char *cmd, int unused)
{
    (void)unused;
    if (!g_strcmp0(cmd, "toggle")) {
        if (!MP.active) return;
        ipc_cmd("[\"cycle\",\"pause\"]");
        MP.paused = !MP.paused;
        MP.paused_at = MP.paused ? (g_get_monotonic_time() / 1e6) : 0.0;
        ui_rebuild("cat:music");
        hud_wake();
    } else if (!g_strcmp0(cmd, "next")) {
        musicplayer_skip(1);
    } else if (!g_strcmp0(cmd, "prev")) {
        musicplayer_skip(-1);
    } else if (!g_strcmp0(cmd, "open")) {
        act_local_open(NULL);
    } else if (!g_strcmp0(cmd, "stop")) {
        musicplayer_stop();
    }
}

static void local_options(Item *it)
{
    (void)it;
    panel_begin(MP.title ? MP.title : "Local Music");
    panel_add(MP.paused ? "Play" : "Pause", false, opt_local_cmd, "toggle", 0);
    panel_add("Next Track", false, opt_local_cmd, "next", 0);
    panel_add("Previous Track", false, opt_local_cmd, "prev", 0);
    panel_add("Open Fullscreen Player", false, opt_local_cmd, "open", 0);
    panel_add("Stop", false, opt_local_cmd, "stop", 0);
    panel_show();
}

void musicplayer_add_items(Level *l)
{
    if (!MP.active || !MP.title || !*MP.title)
        return;
    const char *state = MP.paused ? "Paused" : "Playing";
    char *sub = NULL;
    if (MP.artist && *MP.artist && MP.album && *MP.album)
        sub = g_strdup_printf("%s - %s (%s)", MP.artist, MP.album, state);
    else if (MP.artist && *MP.artist)
        sub = g_strdup_printf("%s (%s)", MP.artist, state);
    else if (MP.album && *MP.album)
        sub = g_strdup_printf("%s (%s)", MP.album, state);
    else
        sub = g_strdup_printf("%s", state);

    Item *it = ui_item(l, "local-nowplaying", MP.title, sub);
    g_free(sub);
    it->activate = act_local_open;
    it->options = local_options;
    if (MP.art_path && g_file_test(MP.art_path, G_FILE_TEST_EXISTS))
        item_icon(it, IMG_PHOTO, MP.art_path, "file-music");
    else
        item_icon(it, IMG_BUILTIN, "file-music", NULL);
}

void musicplayer_volume(int delta)
{
    if (!MP.active)
        return;
    MP.volume = CLAMP(MP.volume + delta, 0, 100);
    char cmd[64];
    g_snprintf(cmd, sizeof cmd, "[\"set_property\",\"volume\",%d]", MP.volume);
    ipc_cmd(cmd);
    MP.vol_at = g_get_monotonic_time() / 1e6;
    hud_wake();
}

static bool is_volcano_preset(const char *name)
{
    return name && g_ascii_strncasecmp(name, "Volcano", 7) == 0;
}

static int pick_random_index(const GArray *arr, int avoid)
{
    if (!arr || arr->len == 0)
        return -1;
    if (arr->len == 1)
        return g_array_index(arr, int, 0);
    int chosen = g_array_index(arr, int, 0);
    for (int tries = 0; tries < 8; tries++) {
        int r = g_random_int_range(0, (gint32)arr->len);
        chosen = g_array_index(arr, int, r);
        if (chosen != avoid)
            break;
    }
    return chosen;
}

static void cycle_visualizer(void)
{
    MP.cover_mode = false;
    int e_count = vis_earth_preset_count();
    int c_count = vis_canyon_preset_count();
    if (e_count <= 0 && c_count <= 0)
        return;

    GArray *canyons = g_array_new(FALSE, FALSE, sizeof(int));
    GArray *volcanos = g_array_new(FALSE, FALSE, sizeof(int));
    for (int i = 0; i < c_count; i++) {
        const char *name = vis_canyon_preset_name(i);
        if (is_volcano_preset(name))
            g_array_append_val(volcanos, i);
        else
            g_array_append_val(canyons, i);
    }

    const char *group = NULL;
    const char *label = NULL;
    for (int step = 0; step < 3; step++) {
        int slot = (MP.vis_slot + 1 + step) % 3;
        if (slot == 0 && e_count > 0) {
            int idx = (e_count > 1) ? g_random_int_range(0, e_count) : 0;
            if (e_count > 1 && idx == MP.earth_idx)
                idx = (idx + 1) % e_count;
            MP.earth_idx = idx;
            MP.vis_mode = 0;
            MP.vis_slot = 0;
            group = "Earth";
            label = vis_earth_preset_name(idx);
            vis_earth_set_preset(label);
            break;
        }
        if (slot == 1 && canyons->len > 0) {
            int idx = pick_random_index(canyons, MP.canyon_idx);
            MP.canyon_idx = idx;
            MP.vis_mode = 1;
            MP.vis_slot = 1;
            group = "Canyon";
            label = vis_canyon_preset_name(idx);
            vis_canyon_set_preset(label);
            break;
        }
        if (slot == 2 && volcanos->len > 0) {
            int idx = pick_random_index(volcanos, MP.volcano_idx);
            MP.volcano_idx = idx;
            MP.vis_mode = 1;
            MP.vis_slot = 2;
            group = "Volcano";
            label = vis_canyon_preset_name(idx);
            vis_canyon_set_preset(label);
            break;
        }
    }
    g_array_free(canyons, TRUE);
    g_array_free(volcanos, TRUE);

    if (group) {
        g_free(MP.vis_toast);
        MP.vis_toast = g_strdup_printf("%s: %s", group, label ? label : "Default");
        MP.vis_toast_at = g_get_monotonic_time() / 1e6;
        hud_wake();
    }
}

static void toggle_shuffle(void)
{
    MP.shuffle = !MP.shuffle;
    ipc_cmd(MP.shuffle ? "[\"playlist-shuffle\"]" : "[\"playlist-unshuffle\"]");
    g_free(MP.vis_toast);
    MP.vis_toast = g_strdup(MP.shuffle ? "Shuffle: On" : "Shuffle: Off");
    MP.vis_toast_at = g_get_monotonic_time() / 1e6;
    hud_wake();
}

static void run_ctrl(int idx)
{
    switch (idx) {
    case CTRL_PREV:
        musicplayer_skip(-1);
        return;
    case CTRL_PLAY:
        ipc_cmd("[\"cycle\",\"pause\"]");
        MP.paused = !MP.paused;
        MP.paused_at = MP.paused ? (g_get_monotonic_time() / 1e6) : 0.0;
        audio_play(SND_DECIDE);
        break;
    case CTRL_NEXT:
        musicplayer_skip(1);
        return;
    case CTRL_SHUFFLE:
        toggle_shuffle();
        audio_play(SND_DECIDE);
        return;
    case CTRL_REPEAT:
        musicplayer_cycle_repeat();
        return;
    case CTRL_BACK10:
        ipc_cmd("[\"seek\",-10,\"relative\"]");
        break;
    case CTRL_FWD10:
        ipc_cmd("[\"seek\",10,\"relative\"]");
        break;
    case CTRL_VIS:
        cycle_visualizer();
        audio_play(SND_DECIDE);
        break;
    case CTRL_STOP:
        audio_play(SND_CANCEL);
        musicplayer_stop();
        return;
    }
    hud_wake();
}

void musicplayer_button(int b, bool repeat)
{
    if (!MP.open || !MP.active)
        return;
    hud_wake();

    /* Authentic 3-row PS3 control_panel_page order (row 0 = top, row 1 = transport, row 2 = modes) */
    static const int cp_row_len[3] = {1, 6, 2};
    static const int cp_rows[3][6] = {
        {CTRL_VIS},
        {CTRL_PREV, CTRL_NEXT, CTRL_BACK10, CTRL_FWD10, CTRL_PLAY, CTRL_STOP},
        {CTRL_REPEAT, CTRL_SHUFFLE},
    };
    if (MP.panel_open) {
        int cur_r = 1, cur_c = 0;
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < cp_row_len[r]; c++) {
                if (cp_rows[r][c] == MP.panel_sel) {
                    cur_r = r;
                    cur_c = c;
                }
            }
        }
        if (b == B_LEFT && !repeat) {
            cur_c = (cur_c + cp_row_len[cur_r] - 1) % cp_row_len[cur_r];
            MP.panel_sel = cp_rows[cur_r][cur_c];
            audio_play(SND_CURSOR);
        } else if (b == B_RIGHT && !repeat) {
            cur_c = (cur_c + 1) % cp_row_len[cur_r];
            MP.panel_sel = cp_rows[cur_r][cur_c];
            audio_play(SND_CURSOR);
        } else if ((b == B_UP || b == B_DOWN) && !repeat) {
            int nr = (cur_r + (b == B_UP ? 2 : 1)) % 3;
            int nc = cur_c;
            if (nc >= cp_row_len[nr])
                nc = cp_row_len[nr] - 1;
            MP.panel_sel = cp_rows[nr][nc];
            audio_play(SND_CURSOR);
        } else if (b == B_CROSS && !repeat) {
            run_ctrl(MP.panel_sel);
        } else if ((b == B_CIRCLE || b == B_TRIANGLE) && !repeat) {
            MP.panel_open = false;
            audio_play(SND_CANCEL);
        } else if (b == B_SQUARE && !repeat) {
            cycle_visualizer();
            audio_play(SND_DECIDE);
        } else if (b == B_START && !repeat) {
            toggle_shuffle();
            audio_play(SND_DECIDE);
        }
        return;
    }

    switch (b) {
    case B_CROSS:
        if (!repeat) run_ctrl(CTRL_PLAY);
        break;
    case B_SQUARE:
        if (!repeat) {
            cycle_visualizer();
            audio_play(SND_DECIDE);
        }
        break;
    case B_START:
        if (!repeat) {
            toggle_shuffle();
            audio_play(SND_DECIDE);
        }
        break;
    case B_TRIANGLE:
        if (!repeat) {
            MP.panel_open = true;
            MP.panel_sel = CTRL_PLAY;
            audio_play(SND_DECIDE);
        }
        break;
    case B_LEFT:
    case B_PAGE_UP:
        if (!repeat) run_ctrl(CTRL_PREV);
        break;
    case B_RIGHT:
    case B_PAGE_DOWN:
        if (!repeat) run_ctrl(CTRL_NEXT);
        break;
    case B_UP:
        run_ctrl(CTRL_FWD10);
        break;
    case B_DOWN:
        run_ctrl(CTRL_BACK10);
        break;
    case B_CIRCLE:
        if (!repeat && !MP.exiting) {
            MP.exiting = true;
            MP.exit_at = g_get_monotonic_time() / 1e6;
            MP.panel_open = false;
            audio_play(SND_CANCEL);
            if (app.wake)
                app.wake();
        }
        break;
    }
}

/* ---- fullscreen player HUD (matches PS3 audioplayer_plugin) ----------- */

static const Tex *play_glyph_tex(void)
{
    static Tex tex;
    static bool made;
    if (made)
        return &tex;
    made = true;
    const int n = 128;
    cairo_surface_t *cs = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, n, n);
    cairo_t *cr = cairo_create(cs);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_BEST);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
    /* Crisp PS3-style play triangle matching the height of the pause icon. */
    double pad_y = n * 0.04;
    double x0 = n * 0.06;
    double x1 = n * 0.94;
    cairo_move_to(cr, x0, pad_y);
    cairo_line_to(cr, x1, n * 0.5);
    cairo_line_to(cr, x0, n - pad_y);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_destroy(cr);
    cairo_surface_flush(cs);
    tex = gfx_upload(cairo_image_surface_get_data(cs), n, n,
                     cairo_image_surface_get_stride(cs), true);
    cairo_surface_destroy(cs);
    return &tex;
}

static const Tex *hint_box_tex(int bw, int bh)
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
    double r = 6.0;
    double x0 = 0.5, y0 = 0.5, w = bw - 1.0, h = bh - 1.0;

    cairo_new_sub_path(cr);
    cairo_arc(cr, x0 + w - r, y0 + r, r, -M_PI_2, 0);
    cairo_arc(cr, x0 + w - r, y0 + h - r, r, 0, M_PI_2);
    cairo_arc(cr, x0 + r, y0 + h - r, r, M_PI_2, M_PI);
    cairo_arc(cr, x0 + r, y0 + r, r, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    /* Subtle PS3 translucent grey rounded panel matching audioplayer_plugin. */
    cairo_pattern_t *g = cairo_pattern_create_linear(0, y0, 0, y0 + h);
    cairo_pattern_add_color_stop_rgba(g, 0.0, 0.34, 0.35, 0.36, 0.72);
    cairo_pattern_add_color_stop_rgba(g, 1.0, 0.20, 0.21, 0.22, 0.78);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);

    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.22);
    cairo_stroke(cr);

    cairo_destroy(cr);
    cairo_surface_flush(cs);
    tex = gfx_upload(cairo_image_surface_get_data(cs), bw, bh,
                     cairo_image_surface_get_stride(cs), false);
    cairo_surface_destroy(cs);
    return &tex;
}

static IconRef load_ap_icon(const char *file)
{
    char *rel = g_strdup_printf("icons/%s", file);
    char *path = asset_path(rel);
    g_free(rel);
    return (IconRef){.kind = path ? IMG_THEME : IMG_NONE, .name = path};
}

static void ensure_ap_icons(void)
{
    if (MP.icons_loaded)
        return;
    MP.icons_loaded = true;
    MP.ic_play = load_ap_icon("audioplayer_plugin.tex_play_status.png");
    MP.ic_pause = load_ap_icon("audioplayer_plugin.tex_pause_status.png");
    MP.ic_shuffle = load_ap_icon("audioplayer_plugin.tex_shuffle_status.png");
    MP.ic_repeat = load_ap_icon("audioplayer_plugin.tex_repeat_status.png");
    MP.ic_repeat1 = load_ap_icon("audioplayer_plugin.tex_1repeat_status.png");
    MP.ic_vol = load_ap_icon("audioplayer_plugin.tex_cp_volume.png");

    static const char *const base[CTRL_COUNT] = {
        [CTRL_PREV] = "prev",
        [CTRL_PLAY] = "play",
        [CTRL_NEXT] = "next",
        [CTRL_SHUFFLE] = "shuffle",
        [CTRL_REPEAT] = "repeat",
        [CTRL_BACK10] = "searchb",
        [CTRL_FWD10] = "searchf",
        [CTRL_VIS] = "vislizer",
        [CTRL_STOP] = "stop",
    };
    for (int i = 0; i < CTRL_COUNT; i++) {
        char *n1 = g_strdup_printf("audioplayer_plugin.tex_cp_%s.png", base[i]);
        char *n2 = g_strdup_printf("audioplayer_plugin.tex_cp_%s_focus.png", base[i]);
        char *n3 = g_strdup_printf("audioplayer_plugin.tex_cp_%s_shadow.png", base[i]);
        MP.ic_cp[i] = load_ap_icon(n1);
        MP.ic_cp_focus[i] = load_ap_icon(n2);
        MP.ic_cp_shadow[i] = load_ap_icon(n3);
        g_free(n1), g_free(n2), g_free(n3);
    }
    MP.ic_cp_pause = load_ap_icon("audioplayer_plugin.tex_cp_pause.png");
    MP.ic_cp_pause_focus = load_ap_icon("audioplayer_plugin.tex_cp_pause_focus.png");
    MP.ic_cp_pause_shadow = load_ap_icon("audioplayer_plugin.tex_cp_pause_shadow.png");
}

/* 9-slice cache for explore_category_music.tex_cp_panel.png (72x72). */
static const Tex *nine_slice_cp_panel(Tex *cached, int *cw, int *ch, bool *tried, int w, int h)
{
    if (cached->id && *cw == w && *ch == h)
        return cached;
    if (*tried && !cached->id)
        return NULL;
    *tried = true;
    char *path = asset_path("icons/explore_category_music.tex_cp_panel.png");
    if (!path)
        return NULL;
    cairo_surface_t *src = cairo_image_surface_create_from_png(path);
    g_free(path);
    if (cairo_surface_status(src) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(src);
        return NULL;
    }
    int sw = cairo_image_surface_get_width(src);
    int sh = cairo_image_surface_get_height(src);
    int b = 20; /* 9-slice corner inset */
    cairo_surface_t *dst = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(dst);
    int sx[4] = {0, b, sw - b, sw};
    int sy[4] = {0, b, sh - b, sh};
    int dx[4] = {0, b, w - b, w};
    int dy[4] = {0, b, h - b, h};
    for (int ry = 0; ry < 3; ry++) {
        for (int rx = 0; rx < 3; rx++) {
            int rsw = sx[rx + 1] - sx[rx], rsh = sy[ry + 1] - sy[ry];
            int rdw = dx[rx + 1] - dx[rx], rdh = dy[ry + 1] - dy[ry];
            if (rsw <= 0 || rsh <= 0 || rdw <= 0 || rdh <= 0)
                continue;
            cairo_save(cr);
            cairo_rectangle(cr, dx[rx], dy[ry], rdw, rdh);
            cairo_clip(cr);
            cairo_translate(cr, dx[rx], dy[ry]);
            cairo_scale(cr, (double)rdw / rsw, (double)rdh / rsh);
            cairo_set_source_surface(cr, src, -sx[rx], -sy[ry]);
            cairo_paint(cr);
            cairo_restore(cr);
        }
    }
    cairo_destroy(cr);
    cairo_surface_destroy(src);
    cairo_surface_flush(dst);
    if (cached->id)
        gfx_free(cached);
    *cached = gfx_upload(cairo_image_surface_get_data(dst), w, h,
                         cairo_image_surface_get_stride(dst), false);
    cairo_surface_destroy(dst);
    *cw = w;
    *ch = h;
    return cached;
}

static const Tex *cp_panel_tex(int w, int h)
{
    static Tex cached;
    static int cw, ch;
    static bool tried;
    return nine_slice_cp_panel(&cached, &cw, &ch, &tried, w, h);
}

static const Tex *vol_panel_tex(int w, int h)
{
    static Tex cached;
    static int cw, ch;
    static bool tried;
    return nine_slice_cp_panel(&cached, &cw, &ch, &tried, w, h);
}

static void draw_play_glyph(float x, float y, float sz, bool paused, Color c)
{
    const IconRef *ic = paused ? &MP.ic_pause : &MP.ic_play;
    if (ic->name) {
        image_draw_in(ic, x + sz * 0.5f, y + sz * 0.5f, sz, sz, c, 0);
        return;
    }
    if (paused) {
        float bw = sz * 0.28f;
        float gap = sz * 0.20f;
        gfx_rect(x, y, bw, sz, c);
        gfx_rect(x + bw + gap, y, bw, sz, c);
    } else {
        gfx_tex(play_glyph_tex(), x, y, sz, sz, c);
    }
}

void musicplayer_draw(int w, int h, float s, float alpha)
{
    if (!MP.open || !MP.active || alpha <= 0.01f)
        return;

    double now = g_get_monotonic_time() / 1e6;
    ensure_ap_icons();
    /* Native fade from black into the visualizer when a track starts (7 s). */
    float fade_in = 1.0f - smooth01((float)(now - MP.open_at) / 7.0f);
    float fade_out = 0.0f;
    if (MP.exiting) {
        fade_out = smooth01((float)(now - MP.exit_at) / 0.45f);
        if (fade_out >= 1.0f) {
            MP.exiting = false;
            MP.open = false;
            push_card();
            return;
        }
    }
    float target_cover = MP.cover_mode ? 1.0f : 0.0f;
    MP.cover_alpha += (target_cover - MP.cover_alpha) * 0.08f;
    if (MP.cover_alpha > 0.004f) {
        float ca = MP.cover_alpha * alpha;
        gfx_rect(0, 0, (float)w, (float)h, BLACK(ca));
        float big_sz = roundf(fminf((float)w, (float)h) * 0.48f);
        float big_cx = (float)w * 0.5f;
        float big_cy = (float)h * 0.46f;
        if (MP.art_path && g_file_test(MP.art_path, G_FILE_TEST_EXISTS)) {
            IconRef ref = {IMG_PHOTO, MP.art_path, "file-music", false};
            image_draw(&ref, big_cx, big_cy, big_sz, WHITE(ca), 0);
        } else {
            image_draw_builtin("file-music", big_cx, big_cy, big_sz, WHITE(ca), 0);
        }
    }

    float veil = fmaxf(fade_in, fade_out);
    if (veil > 0.004f)
        gfx_rect(0, 0, (float)w, (float)h, BLACK(veil * alpha));

    bool keep_hud = MP.paused || MP.panel_open || (now - MP.hud_at < HUD_TIMEOUT_S);
    float target = keep_hud ? 1.0f : 0.0f;
    MP.hud_alpha += (target - MP.hud_alpha) * 0.14f;
    float hud_a = alpha * MP.hud_alpha;

    /* Preset / mode toast at top-center */
    if (MP.vis_toast && now - MP.vis_toast_at < 2.2) {
        float ta = alpha * smooth01((float)(2.2 - (now - MP.vis_toast_at)) / 0.4f);
        const Text *vt = text_get(MP.vis_toast, S(20), 0, 1, ALIGN_CENTER);
        float bw = vt->w + S(44), bh = S(44);
        float bx = (w - bw) * 0.5f, by = S(44);
        gfx_rect(bx, by, bw, bh, (Color){0.06f, 0.07f, 0.09f, 0.72f * ta});
        text_draw(MP.vis_toast, S(20), w * 0.5f, by + bh * 0.5f, 0, ALIGN_CENTER, WHITE(0.95f * ta));
    }

    /* Native audioplayer_volume_page-style popup with 9-sliced tex_cp_panel.png */
    if (MP.vol_at > 0.0 && now - MP.vol_at < 2.2) {
        float va = alpha * smooth01((float)(2.2 - (now - MP.vol_at)) / 0.4f);
        float vw = roundf(S(364)), vh = roundf(S(74));
        float vx = roundf((w - vw) * 0.5f);
        float vy = roundf((MP.vis_toast && now - MP.vis_toast_at < 2.2) ? S(100) : S(42));
        const Tex *vp_tex = vol_panel_tex((int)vw, (int)vh);
        if (vp_tex) {
            gfx_tex(vp_tex, vx, vy, vw, vh, WHITE(0.95f * va));
        } else {
            gfx_rect(vx, vy, vw, vh, (Color){0.06f, 0.07f, 0.09f, 0.80f * va});
        }
        if (MP.ic_vol.name)
            image_draw_in(&MP.ic_vol, vx + S(38), vy + vh * 0.5f, S(30), S(30), WHITE(0.95f * va), 0);
        float bx = vx + S(68), bw = vw - S(142), bh = S(6);
        float by = vy + vh * 0.5f - bh * 0.5f;
        int segs = 10;
        float gap = S(4);
        float seg_w = (bw - gap * (segs - 1)) / segs;
        int lit = (MP.volume + 5) / 10;
        for (int i = 0; i < segs; i++) {
            float sx = bx + i * (seg_w + gap);
            gfx_rect(sx, by, seg_w, bh, WHITE((i < lit ? 0.95f : 0.24f) * va));
        }
        char vp[16];
        g_snprintf(vp, sizeof vp, "%d%%", MP.volume);
        text_draw(vp, S(18), vx + vw - S(28), vy + vh * 0.5f, 0, ALIGN_RIGHT, WHITE(0.95f * va));
    }

    /* Bottom-left: album art + Title + Artist/Album always stay visible;
     * only the play/pause glyph above fades out after the timeout. */
    float margin_x = S(78);
    float margin_b = S(58);
    float art_sz = S(86);
    float art_x = margin_x;
    float art_y = h - margin_b - art_sz;

    if (hud_a > 0.01f) {
        float gx = art_x + S(12), gy = art_y - S(38), gsz = S(24);
        draw_play_glyph(gx, gy, gsz, MP.paused, WHITE(0.92f * hud_a));
        float sx = gx + gsz + S(14);
        if (MP.shuffle && MP.ic_shuffle.name) {
            image_draw_in(&MP.ic_shuffle, sx + S(12), gy + gsz * 0.5f, S(24), S(24),
                          WHITE(0.88f * hud_a), 0);
            sx += S(34);
        }
        if (MP.repeat_mode == 1 && MP.ic_repeat.name)
            image_draw_in(&MP.ic_repeat, sx + S(12), gy + gsz * 0.5f, S(24), S(24),
                          WHITE(0.88f * hud_a), 0);
        else if (MP.repeat_mode == 2 && MP.ic_repeat1.name)
            image_draw_in(&MP.ic_repeat1, sx + S(12), gy + gsz * 0.5f, S(24), S(24),
                          WHITE(0.88f * hud_a), 0);
    }

    if (MP.art_path && g_file_test(MP.art_path, G_FILE_TEST_EXISTS)) {
        IconRef ref = {IMG_PHOTO, MP.art_path, "file-music", false};
        image_draw(&ref, art_x + art_sz * 0.5f, art_y + art_sz * 0.5f, art_sz, WHITE(alpha), 0);
    } else {
        image_draw_builtin("file-music", art_x + art_sz * 0.5f, art_y + art_sz * 0.5f,
                           art_sz, WHITE(alpha), 0);
    }

    float tx = art_x + art_sz + S(22);
    float tw = S(620);
    text_draw(MP.title ? MP.title : "Playing", S(30), tx, art_y + S(22), tw, ALIGN_LEFT, WHITE(0.96f * alpha));

    char sub[256];
    if (MP.artist && *MP.artist && MP.album && *MP.album)
        g_snprintf(sub, sizeof sub, "%s / %s", MP.artist, MP.album);
    else if (MP.artist && *MP.artist)
        g_strlcpy(sub, MP.artist, sizeof sub);
    else if (MP.album && *MP.album)
        g_snprintf(sub, sizeof sub, "- / %s", MP.album);
    else
        sub[0] = 0;
    if (sub[0])
        text_draw(sub, S(20), tx, art_y + S(56), tw, ALIGN_LEFT, WHITE(0.76f * alpha));

    if (MP.dur_s > 0.0) {
        char tl[16], tr[16];
        fmt_mmss(MP.pos_s, tl, sizeof tl);
        fmt_mmss(MP.dur_s, tr, sizeof tr);
        float bar_x = tx, bar_y = art_y + art_sz - S(6), bar_w = S(320), bar_h = fmaxf(2.0f, S(3));
        gfx_rect(bar_x, bar_y, bar_w, bar_h, WHITE(0.24f * alpha));
        float frac = (float)CLAMP(MP.pos_s / MP.dur_s, 0.0, 1.0);
        gfx_rect(bar_x, bar_y, bar_w * frac, bar_h, WHITE(0.92f * alpha));
        text_draw(tl, S(14), bar_x + bar_w + S(12), bar_y + bar_h * 0.5f, 0, ALIGN_LEFT, WHITE(0.70f * alpha));
        char dur_s[24];
        g_snprintf(dur_s, sizeof dur_s, "/ %s", tr);
        text_draw(dur_s, S(14), bar_x + bar_w + S(62), bar_y + bar_h * 0.5f, 0, ALIGN_LEFT, WHITE(0.55f * alpha));
    }

    if (hud_a <= 0.01f)
        return;

    /* Bottom-right: compact hint box with controller-appropriate button glyphs */
    if (!MP.panel_open) {
        float bw = roundf(S(246)), bh = roundf(S(154));
        float bx = roundf(w - bw - S(72)), by = roundf(h - bh - S(58));
        gfx_tex(hint_box_tex((int)bw, (int)bh), bx, by, bw, bh, WHITE(hud_a));
        bool sony = app.hints == HINT_SONY;
        const char *shuf_label = MP.shuffle ? ": Shuffle (On)" : ": Shuffle";
        const struct { const char *sony, *xbox, *key, *label; } hints[5] = {
            {"btn-triangle", "btn-y", "C", ": Control Panel"},
            {"btn-square", "btn-x", "V", ": Visualizer"},
            {"btn-start", "btn-start", "S", shuf_label},
            {"btn-rs", "btn-rs", "+/-", ": Volume"},
            {"btn-circle", "btn-b", "Esc", ": Home Menu"},
        };
        for (int i = 0; i < 5; i++) {
            float ry = by + S(21) + i * S(28);
            float gx = bx + S(32);
            float text_x = bx + S(60);
            if (app.hints == HINT_KEYS) {
                text_draw(hints[i].key, S(14), gx, ry, 0, ALIGN_CENTER, WHITE(0.95f * hud_a));
            } else {
                const char *icon = sony ? hints[i].sony : hints[i].xbox;
                float icon_sz = (i == 2) ? S(30) : S(21);
                image_draw_builtin(icon, gx, ry, icon_sz, WHITE(0.96f * hud_a), 0);
            }
            text_draw(hints[i].label, S(17), text_x, ry, bw - (text_x - bx) - S(12),
                      ALIGN_LEFT, WHITE(0.94f * hud_a));
        }
    } else {
        /* Authentic 3-row PS3 control_panel_page with native 9-sliced tex_cp_panel.png */
        static const char *labels[CTRL_COUNT] = {
            "Previous", "Play / Pause", "Next", "Shuffle", "Repeat",
            "Fast Reverse", "Fast Forward", "Visual Player", "Stop"
        };
        static const int cp_row_len[3] = {1, 6, 2};
        static const int cp_rows[3][6] = {
            {CTRL_VIS},
            {CTRL_PREV, CTRL_NEXT, CTRL_BACK10, CTRL_FWD10, CTRL_PLAY, CTRL_STOP},
            {CTRL_REPEAT, CTRL_SHUFFLE},
        };
        float icon_sz = S(54);
        float cell_w = S(68);
        float row_h = S(64);
        float pw = roundf(cell_w * 6.0f + S(64));
        float ph = roundf(row_h * 3.0f + S(74));
        float px = roundf((w - pw) * 0.5f);
        float py = roundf(h - ph - S(162));
        const Tex *panel = cp_panel_tex((int)pw, (int)ph);
        if (panel) {
            gfx_tex(panel, px, py, pw, ph, WHITE(0.95f * hud_a));
        } else {
            gfx_rect(px, py, pw, ph, (Color){0.06f, 0.07f, 0.09f, 0.78f * hud_a});
        }
        float mid_x = px + pw * 0.5f;
        float top_cy = py + S(52);
        for (int r = 0; r < 3; r++) {
            int n = cp_row_len[r];
            float gap = (r == 2) ? S(86) : cell_w;
            float start_x = mid_x - (n - 1) * gap * 0.5f;
            float icy = top_cy + r * row_h;
            for (int c = 0; c < n; c++) {
                int i = cp_rows[r][c];
                float icx = start_x + c * gap;
                bool sel = (i == MP.panel_sel);
                bool show_pause = (i == CTRL_PLAY && !MP.paused);
                const IconRef *sh = show_pause ? &MP.ic_cp_pause_shadow : &MP.ic_cp_shadow[i];
                const IconRef *ic = show_pause ? &MP.ic_cp_pause : &MP.ic_cp[i];
                const IconRef *fc = show_pause ? &MP.ic_cp_pause_focus : &MP.ic_cp_focus[i];
                float draw_sz = sel ? icon_sz * 1.12f : icon_sz;
                if (sh->name)
                    image_draw_in(sh, icx, icy + S(2), draw_sz, draw_sz, WHITE(0.55f * hud_a), 0);
                if (ic->name)
                    image_draw_in(ic, icx, icy, draw_sz, draw_sz,
                                  WHITE((sel ? 1.0f : 0.78f) * hud_a), 0);
                if (sel && fc->name)
                    image_draw_in(fc, icx, icy, draw_sz, draw_sz, WHITE(hud_a), 0);
            }
        }
        int sel = MP.panel_sel;
        const char *lbl = (sel == CTRL_PLAY) ? (MP.paused ? "Play" : "Pause")
                        : (sel == CTRL_SHUFFLE) ? (MP.shuffle ? "Shuffle (On)" : "Shuffle (Off)")
                        : (sel == CTRL_REPEAT) ? (MP.repeat_mode == 1 ? "Repeat: All"
                                                : MP.repeat_mode == 2 ? "Repeat: One"
                                                                      : "Repeat: Off")
                        : labels[sel];
        text_draw(lbl, S(19), mid_x, py + ph - S(28), pw - S(40), ALIGN_CENTER,
                  WHITE(0.96f * hud_a));
    }
}
