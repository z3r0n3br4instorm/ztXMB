#include "scene.h"
#include "anim.h"
#include "app.h"
#include "apps.h"
#include "audio.h"
#include "boot.h"
#include "drives.h"
#include "gameboot.h"
#include "games.h"
#include "gamepad.h"
#include "media.h"
#include "metrics.h"
#include "notify.h"
#include "nowplaying.h"
#include "padmap.h"
#include "settings.h"
#include "wl.h"
#include "status.h"
#include "text.h"
#include "ui_state.h"
#include "update.h"
#include "setup.h"
#include "users.h"
#include "util.h"
#include "wave.h"
#include <string.h>

App app;

static Spring cover;       /* 1 = opaque background, 0 = over an app */
static double wave_time;

time_t app_walltime(void) { return time(NULL) + app.time_offset; }

/* ---- the columns ---- */

static void add_media(Level *l, MediaKind k)
{
    drives_add_items(l, k);
    media_root(k, l);
}

static void photo_populate(Level *l) { add_media(l, MEDIA_PHOTO); apps_add_folder(l, COL_PHOTO); }
static void music_populate(Level *l) { nowplaying_add_items(l); add_media(l, MEDIA_MUSIC); apps_add_folder(l, COL_MUSIC); }
static void video_populate(Level *l) { add_media(l, MEDIA_VIDEO); apps_add_folder(l, COL_VIDEO); }

static void net_populate(Level *l)
{
    apps_add_browsers(l);
    apps_add_folder(l, COL_NETWORK);
    if (!l->items->len)
        ui_note(l, tr("explore_plugin_full/msg_error_no_title", "There are no titles."));
}

static gboolean every_second(void *unused)
{
    static int n;
    (void)unused;
    if (app.mode != MODE_HIDDEN && ++n % 5 == 0)
        status_poll();
    if (app.mode != MODE_HIDDEN)
        nowplaying_tick();
    power_tick();
    return G_SOURCE_CONTINUE;
}

static void look_at(WaveLook *k, int w, int h)
{
    GDateTime *t = g_date_time_new_from_unix_local(app_walltime());
    int month = theme.month ? theme.month : g_date_time_get_month(t);
    k->month = wave_month(month, theme.month ? 1 : g_date_time_get_day_of_month(t));
    int hour = g_date_time_get_hour(t), minute = g_date_time_get_minute(t);
    g_date_time_unref(t);
    char day[32], night[32];
    g_snprintf(day, sizeof day, "wave.month.day.%02d", month);
    g_snprintf(night, sizeof night, "wave.month.night.%02d", month);
    k->hour = hour + minute / 60.0f;
    k->night_mix = wave_night_mix(k->hour);
    k->level = wave_day_level(hour, minute);
    k->own_colour = theme.own_colour;
    if (theme.own_colour) {
        k->base = (Color){theme.r, theme.g, theme.b, 1};
    } else {
        k->base = wave_month_colour(month - 1);
        k->day = asset_tex(day);
        k->night = asset_tex(night);
    }
    if (theme.background == BG_PICTURE)
        k->picture = image_wallpaper(theme.picture, MAX(w, h));
    bool auto_on = theme.visualizer_auto && nowplaying_is_playing();
    k->earth = theme.background == BG_EARTH || (auto_on && theme.visualizer_auto_earth);
    k->canyon = !k->earth && (theme.background == BG_CANYON || (auto_on && !theme.visualizer_auto_earth));
}

bool scene_init(bool boot)
{
    metrics_load();
    theme_load();
    if (!gfx_init())
        return false;
    text_init();
    ui_init();
    status_poll();
    static const struct { const char *key, *id, *title, *icon; Populate p; } cats[] = {
        {"cat:users", "xmb_ingame/msg_user", "Users", "users", users_populate},
        {"cat:settings", "xmb_ingame/msg_setting", "Settings", "settings", settings_populate},
        {"cat:photo", "xmb_ingame/msg_photo", "Photo", "photo", photo_populate},
        {"cat:music", "xmb_ingame/msg_music", "Music", "music", music_populate},
        {"cat:video", "xmb_ingame/msg_video", "Video", "video", video_populate},
        {"cat:game", "xmb_ingame/msg_game", "Game", "game", games_populate},
        {"cat:network", "xmb_ingame/msg_net", "Network", "network", net_populate},
    };
    for (unsigned i = 0; i < G_N_ELEMENTS(cats); i++)
        ui_add_category(cats[i].key, tr(cats[i].id, cats[i].title), cats[i].icon, cats[i].p);
    ui_select_category("cat:game", NULL);
    ui.cat_pos.x = ui.cat_pos.to;
    spring_set(&cover, 1, M.MS_VISIBLE);
    apps_scan();
    games_refresh();
    power_refresh();
    audio_set_muted(!config_int("sounds", 1));
    boot_init(boot);
    drives_init();
    notify_init();
    nowplaying_init();
    update_init();
    setup_init();
    g_timeout_add_seconds(1, every_second, NULL);
    WaveLook first = {0};
    look_at(&first, 1920, 1080);
    wave_prepare(&first, app.offscreen);
    return true;
}

/* ---- modes ---- */

static void apply_input(void)
{
    gamepad_set_active(app.mode != MODE_HIDDEN, app.mode == MODE_OVERLAY);
}

void app_set_mode(Mode mode)
{
    Mode old = app.mode;
    if (mode == old)
        return;
    app.mode = mode;
    if (mode != MODE_HIDDEN)
        status_poll();
    if (mode == MODE_OVERLAY && old == MODE_HIDDEN) {
        padmap_pause(true);
        /* The running program is at the top of the Game column; an open folder stays open. */
        ui_rebuild("cat:game");
        ui_select_category("cat:game", "running");
    }
    if (old == MODE_OVERLAY)
        padmap_pause(false);
    cover.to = mode == MODE_HOME;
    if (old == MODE_HIDDEN)
        cover.x = mode == MODE_HOME;
    ui_mode_changed(mode);
    apply_input();
    if (app.on_mode)
        app.on_mode(mode);
}

void app_menu_toggle(void)
{
    if (app.mode == MODE_HIDDEN)
        app_set_mode(MODE_OVERLAY);
    else if (app.mode == MODE_OVERLAY)
        app_set_mode(MODE_HIDDEN);
}

void app_state_changed(unsigned running, const char *id, const char *title, const char *output)
{
    unsigned before = app.running;
    app.running = running;
    g_free(app.app_id);
    g_free(app.app_title);
    g_free(app.active_output);
    app.app_id = g_strdup(id);
    app.app_title = g_strdup(title);
    app.active_output = g_strdup(output ? output : "");
    ui_rebuild("cat:game");
    if (running > before) {
        /* A dialog of the running program does not close the menu over it. */
        bool wanted = ui.launching || app.mode == MODE_HOME;
        ui_launch_done();
        boot_skip();
        /* An app on a secondary display does not black out the primary:
         * the menu stays up here; only an app on the primary hides it. */
        const char *primary = tile_primary();
        if (wanted && (!output || !*output || !primary || !strcmp(output, primary)))
            app_set_mode(MODE_HIDDEN);
    } else if (running && before && strcmp(output ? output : "", app.active_output ? app.active_output : "")) {
        /* The active app moved displays: re-evaluate, even with the
         * same app count, so moving to a secondary un-blacks the
         * primary and moving to the primary hides the menu again. */
        const char *primary = tile_primary();
        if (!output || !*output || !primary || !strcmp(output, primary))
            app_set_mode(MODE_HIDDEN);
        else if (app.mode == MODE_HIDDEN)
            app_set_mode(MODE_HOME);
    } else if (!running && before) {
        app_set_mode(MODE_HOME);
        games_refresh();
        media_refresh();
    }
}

/* ---- frames ---- */

bool scene_visible(void)
{
    return app.mode != MODE_HIDDEN || !spring_done(&ui.visible) || ui.visible.x > 0.004f || notify_active();
}

void scene_step(double now)
{
    static bool started;
    /* After a pause (hidden, suspended) go on as if nothing had happened. */
    double exact = started ? CLAMP(now - app.now, 0, 0.1) : 0;
    float dt = (float)exact;
    started = true;
    app.now = now;
    wave_time += dt;
    wave_step(exact);
    if (wave_ready() || app.mode != MODE_HOME)
        boot_ready();
    boot_step();
    gameboot_step();
    spring_step(&cover, dt);
    ui_step(dt);
}

void scene_draw(int w, int h, bool menu)
{
    glViewport(0, 0, w, h);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_begin(w, h);
    float shown = ui.visible.x; /* fades out when an app takes over */
    WaveLook k = {.fade = boot_background()};
    k.alpha = lerpf(M.OVERLAY_ALPHA * shown, 1, cover.x);
    if (k.alpha > 0.004f) {
        look_at(&k, w, h);
        gameboot_presets(k.start);
        k.booting = boot_presets(k.boot);
        if (app.mode != MODE_HOME || cover.x < 1)
            k.fade *= lerpf(0.55f, 1, cover.x); /* darker, so that text stays readable */
        wave_draw(w, h, wave_time, &k);
        if (menu)
            boot_drawn();
    }
    if (menu) {
        boot_draw(w, h);
        gameboot_draw(w, h);
        ui_draw(w, h, boot_menu());
    }
    gfx_flush();
    text_collect(app.now);
    image_collect(app.now);
}

void scene_button(int b, bool repeat)
{
    if (app.mode == MODE_HIDDEN) /* a program has the controls */
        return;
    static bool swallowed; /* so that a key held from before does not move the menu later */
    if (!repeat)
        swallowed = boot_locked();
    if (swallowed || boot_locked())
        return;
    ui_button(b, repeat);
}

bool scene_typing(void) { return ui_typing() && !boot_locked(); }

void scene_type(EditKey k, const char *text, bool repeat)
{
    if (!repeat || (k != EDIT_OK && k != EDIT_CANCEL))
        page_type(k, text);
}
