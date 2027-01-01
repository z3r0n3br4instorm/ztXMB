/* Theme Settings: colour and background of the menu. */
#include "media.h"
#include "metrics.h"
#include "notify.h"
#include "settings.h"
#include "util.h"
#include "vis_canyon.h"
#include "wave.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Theme theme;

static const char *const months[] = {"January", "February", "March", "April", "May", "June", "July",
                                     "August", "September", "October", "November", "December"};
/* Picked colours beyond the twelve of the months. */
static const struct { const char *name, *hex; } picks[] = {
    {"Black", "101014"}, {"Navy", "10285a"}, {"Teal", "0e6a6a"}, {"Rose", "b83a62"}, {"Violet", "5a34a8"}};

void theme_load(void)
{
    char *c = config_str("colour", "original"), *bg = config_str("background", "wave");
    unsigned r, g, b;
    theme.month = 0;
    theme.own_colour = false;
    if (g_str_has_prefix(c, "month:"))
        theme.month = CLAMP(atoi(c + 6), 1, 12);
    else if (strlen(c) == 6 && sscanf(c, "%2x%2x%2x", &r, &g, &b) == 3) {
        theme.own_colour = true;
        theme.r = r / 255.0f, theme.g = g / 255.0f, theme.b = b / 255.0f;
    }
    g_free(theme.picture);
    theme.picture = NULL;
    g_free(theme.canyon_preset);
    theme.canyon_preset = config_str("canyon_preset", "Blue02");
    g_free(theme.earth_view);
    theme.earth_view = config_str("earth_view", "0");
    theme.visualizer_auto = config_int("visualizer_auto", 0) != 0;
    char *auto_kind = config_str("visualizer_auto_kind", "canyon");
    theme.visualizer_auto_earth = !g_strcmp0(auto_kind, "earth");
    g_free(auto_kind);
    theme.background = BG_WAVE;
    const char *env_wave = g_getenv("ZRN_XMB_WAVE");
    if (!g_strcmp0(env_wave, "earth") || !g_strcmp0(bg, "earth"))
        theme.background = BG_EARTH;
    else if (!g_strcmp0(env_wave, "canyon") || !g_strcmp0(bg, "canyon"))
        theme.background = BG_CANYON;
    else if (g_str_has_prefix(bg, "asset:"))
        theme.picture = asset_path(bg + 6);
    else if (g_path_is_absolute(bg) && g_file_test(bg, G_FILE_TEST_EXISTS))
        theme.picture = g_strdup(bg);
    if (theme.picture)
        theme.background = BG_PICTURE;
    if (theme.background == BG_CANYON || (theme.visualizer_auto && !theme.visualizer_auto_earth))
        vis_canyon_set_preset(theme.canyon_preset);
    if (theme.background == BG_EARTH || (theme.visualizer_auto && theme.visualizer_auto_earth))
        vis_earth_set_preset(theme.earth_view);
    g_free(c);
    g_free(bg);
}

static void set_colour(const char *v, int n)
{
    (void)n;
    config_set_str("colour", v);
    theme_load();
    ui_rebuild("set:theme");
}

static void act_colour(Item *it)
{
    char *cur = config_str("colour", "original");
    panel_begin(it->title);
    panel_add(SYS("msg_original", "Original"), !strcmp(cur, "original"), set_colour, "original", 0);
    for (int i = 0; i < 12; i++) {
        char v[16];
        g_snprintf(v, sizeof v, "month:%d", i + 1);
        Color c = wave_month_colour(i);
        panel_add(months[i], !strcmp(cur, v), set_colour, v, 0);
        panel_swatch(c.r, c.g, c.b);
    }
    for (unsigned i = 0; i < G_N_ELEMENTS(picks); i++) {
        unsigned r, g, b;
        sscanf(picks[i].hex, "%2x%2x%2x", &r, &g, &b);
        panel_add(picks[i].name, !strcmp(cur, picks[i].hex), set_colour, picks[i].hex, 0);
        panel_swatch(r / 255.0f, g / 255.0f, b / 255.0f);
    }
    panel_show();
    g_free(cur);
}

static void set_background(const char *v, int n)
{
    (void)n;
    config_set_str("background", v);
    theme_load();
    ui_rebuild("set:theme");
}

static void picked(const char *path, int n)
{
    ui_pop();
    set_background(path, n);
}

static void pick_own(const char *arg, int n)
{
    (void)arg, (void)n;
    const char *dir = g_get_user_special_dir(G_USER_DIRECTORY_PICTURES);
    media_pick(MEDIA_PHOTO, SYS("msg_wallpaper", "Wallpaper"), dir ? dir : g_get_home_dir(), picked);
}

/* Picture entries of wallpapers/index.json; the wave ones are the colours. */
static void add_assets(const char *cur)
{
    char *path = asset_path("wallpapers/index.json");
    Json *list = path ? json_load(path) : NULL;
    for (unsigned i = 0; list && list->kids && i < list->kids->len; i++) {
        const Json *w = list->kids->pdata[i];
        if (strcmp(json_str(w, "kind", ""), "image"))
            continue;
        const Json *files = json_get(w, "files");
        for (unsigned k = 0; files && files->kids && k < files->kids->len; k++) {
            const Json *f = files->kids->pdata[k];
            const char *file = f->type == J_STR ? f->str : json_str(f, "file", NULL);
            if (!file || strstr(file, "-sd."))
                continue; /* the same picture for 4:3 screens */
            char *v = g_strconcat("asset:", file, NULL);
            char *name = k ? g_strdup_printf("%s %u", json_str(w, "name", file), k + 1)
                           : g_strdup(json_str(w, "name", file));
            panel_add(name, !strcmp(cur, v), set_background, v, 0);
            g_free(name);
            g_free(v);
        }
    }
    json_free(list);
    g_free(path);
}

static void act_background(Item *it)
{
    char *cur = config_str("background", "wave");
    bool own = g_path_is_absolute(cur);
    panel_begin(it->title);
    panel_add(SYS("msg_original", "Original"), !strcmp(cur, "wave"), set_background, "wave", 0);
    panel_add("Canyon Visualizer", !strcmp(cur, "canyon"), set_background, "canyon", 0);
    panel_add("Earth Visualizer", !strcmp(cur, "earth"), set_background, "earth", 0);
    add_assets(cur);
    panel_add(SYS("msg_wallpaper", "Wallpaper"), own, pick_own, NULL, 0);
    panel_show();
    g_free(cur);
}

static void set_canyon_preset(const char *v, int n)
{
    (void)n;
    config_set_str("canyon_preset", v);
    theme_load();
    ui_rebuild("set:theme");
}

static void act_canyon_preset(Item *it)
{
    const char *cur = theme.canyon_preset ? theme.canyon_preset : "Blue02";
    int count = vis_canyon_preset_count();
    panel_begin(it->title);
    if (count > 0) {
        for (int i = 0; i < count; i++) {
            const char *name = vis_canyon_preset_name(i);
            if (name)
                panel_add(name, !strcmp(cur, name), set_canyon_preset, name, 0);
        }
    } else {
        panel_add(cur, true, set_canyon_preset, cur, 0);
    }
    panel_show();
}

static void set_earth_view(const char *v, int n)
{
    (void)n;
    config_set_str("earth_view", v);
    theme_load();
    ui_rebuild("set:theme");
}

static void set_visualizer_auto(const char *v, int n)
{
    config_set_int("visualizer_auto", n);
    if (v && *v)
        config_set_str("visualizer_auto_kind", v);
    theme_load();
    ui_rebuild("set:theme");
    ui_rebuild("cat:music");
}

static void act_visualizer_auto(Item *it)
{
    panel_begin(it->title);
    panel_add("Off", !theme.visualizer_auto, set_visualizer_auto, "", 0);
    panel_add("Canyon", theme.visualizer_auto && !theme.visualizer_auto_earth, set_visualizer_auto, "canyon", 1);
    panel_add("Earth", theme.visualizer_auto && theme.visualizer_auto_earth, set_visualizer_auto, "earth", 1);
    panel_show();
}

static void act_earth_view(Item *it)
{
    const char *cur = theme.earth_view ? theme.earth_view : "0";
    int count = vis_earth_preset_count();
    panel_begin(it->title);
    if (count > 0) {
        for (int i = 0; i < count; i++) {
            const char *name = vis_earth_preset_name(i);
            if (name)
                panel_add(name, !strcmp(cur, name), set_earth_view, name, 0);
        }
    } else {
        panel_add(cur, true, set_earth_view, cur, 0);
    }
    panel_show();
}

static const struct { const char *id, *label; } system_styles[] = {
    {"4.92", "4.92 (Retail)"},
    {"0.90-hybrid", "0.90 Hybrid"},
    {"0.90-classic", "0.90 Classic"},
};

static const char *system_style_label(const char *id)
{
    for (unsigned i = 0; i < G_N_ELEMENTS(system_styles); i++)
        if (!g_strcmp0(system_styles[i].id, id))
            return system_styles[i].label;
    return system_styles[0].label;
}

static void set_system_style(const char *v, int n)
{
    (void)n;
    config_set_str("xmb_theme", v);
    if (g_strcmp0(v, xmb_theme_active()) != 0)
        notify("set_theme", "Restart XMB to apply System Style");
    ui_rebuild("set:theme");
}

static void act_system_style(Item *it)
{
    char *cur = config_str("xmb_theme", "4.92");
    panel_begin(it->title);
    for (unsigned i = 0; i < G_N_ELEMENTS(system_styles); i++)
        panel_add(system_styles[i].label, !g_strcmp0(cur, system_styles[i].id), set_system_style,
                  system_styles[i].id, 0);
    panel_show();
    g_free(cur);
}

void theme_populate(Level *l)
{
    char *style = config_str("xmb_theme", "4.92");
    const char *slabel = system_style_label(style);
    char *sval = g_strcmp0(style, xmb_theme_active()) != 0
                     ? g_strdup_printf("%s (Restart)", slabel)
                     : g_strdup(slabel);
    set_row(l, "xmb_theme", "System Style",
            "Changes boot, wave shaders, and sounds. Restart to apply.",
            sval, act_system_style);
    g_free(sval);
    g_free(style);
    char *c = config_str("colour", "original");
    const char *name = SYS("msg_original", "Original");
    if (theme.month)
        name = months[theme.month - 1];
    for (unsigned i = 0; i < G_N_ELEMENTS(picks); i++)
        if (!strcmp(picks[i].hex, c))
            name = picks[i].name;
    if (theme.own_colour && name == SYS("msg_original", "Original"))
        name = c;
    set_row(l, "colour", SYS("msg_color", "Color"),
            SYS("msg_color_explanation", "Sets the color of the background and options menu."), name,
            act_colour);
    char *base = theme.picture ? g_filename_display_basename(theme.picture) : NULL;
    const char *bg_val = theme.background == BG_EARTH    ? "Earth Visualizer"
                         : theme.background == BG_CANYON ? "Canyon Visualizer"
                         : base                          ? base
                                                         : SYS("msg_original", "Original");
    set_row(l, "background", SYS("msg_background", "Background"),
            SYS("msg_background_explanation", "Sets the background of the menu."),
            bg_val, act_background);
    if (theme.background == BG_CANYON || (theme.visualizer_auto && !theme.visualizer_auto_earth))
        set_row(l, "canyon_preset", "Canyon Preset",
                "Selects the landscape preset for the PS3 Canyon visualizer.",
                theme.canyon_preset ? theme.canyon_preset : "Blue02", act_canyon_preset);
    if (theme.background == BG_EARTH || (theme.visualizer_auto && theme.visualizer_auto_earth))
        set_row(l, "earth_view", "Earth View",
                "Selects the camera flight for the PS3 Earth (Gaia) visualizer.",
                theme.earth_view ? theme.earth_view : "0", act_earth_view);
    const char *auto_val = !theme.visualizer_auto        ? "Off"
                           : theme.visualizer_auto_earth ? "Earth"
                                                         : "Canyon";
    set_row(l, "visualizer_auto", "Visualizer Auto",
            "Automatically switch to a music visualizer when music is playing.",
            auto_val, act_visualizer_auto);
    g_free(base);
    g_free(c);
}
