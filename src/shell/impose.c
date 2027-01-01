/* Native PS3 impose_plugin overlay, driven by the extracted
 * layout/impose_plugin.json geometry, strings/en.json labels, and
 * icons/impose_plugin.*.png textures (loaded at runtime from assets/). */
#include "impose.h"
#include "anim.h"
#include "app.h"
#include "audio.h"
#include "gamepad.h"
#include "gfx.h"
#include "images.h"
#include "metrics.h"
#include "text.h"
#include "util.h"
#include <cairo.h>
#include <glib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { IMP_QUIT, IMP_OFF, IMP_RESTART, IMP_SUSPEND, IMP_LOGOUT };

typedef struct {
    const char *label;
    int action;
} ImposeEntry;

static struct {
    bool open;
    float alpha;
    int sel;
    double sel_at;      /* resets the glow blink cycle when selection moves */
    float item_scale[5];
    float confirm_scale[2];
    ImposeEntry items[5];
    int count;
    bool confirm;       /* impose_confirm_yn sub-page */
    float confirm_mix;  /* 0 = menu visible, 1 = confirm visible (100ms hide + 100ms show) */
    double page_at;     /* timestamp of last page switch */
    int confirm_sel;    /* 0 = Yes, 1 = No */
    int confirm_action;
    const char *confirm_title;
    bool icons_loaded;
    IconRef ic_pad, ic_numbers, ic_red, ic_charge;
    IconRef ic_batt[4]; /* sliced frames of impose_plugin.tex_battery.png: 0=3bar .. 3=empty */
    int batt_pct;       /* 0..100, or -1 if unknown */
    bool batt_charging;
    double batt_polled_at;
} IM = {.batt_pct = -1};

/* impose_plugin.tex_battery.png is a 45x105 vertical sprite sheet with 4 frames
 * (3 bars, 2 bars, 1 bar, empty), each 25px tall starting at y=3. */
static void slice_battery_sheet(const char *src_path)
{
    cairo_surface_t *sheet = cairo_image_surface_create_from_png(src_path);
    if (cairo_surface_status(sheet) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(sheet);
        return;
    }
    int sw = cairo_image_surface_get_width(sheet);
    int sh = cairo_image_surface_get_height(sheet);
    char *cache_dir = g_build_filename(g_get_user_cache_dir(), "zrn-xmb", NULL);
    g_mkdir_with_parents(cache_dir, 0755);
    const int frame_h = 25;
    const int y0 = 3;
    for (int i = 0; i < 4; i++) {
        int fy = y0 + i * frame_h;
        if (fy + frame_h > sh)
            break;
        char *out_path = g_strdup_printf("%s/impose_batt_%d.png", cache_dir, i);
        if (!g_file_test(out_path, G_FILE_TEST_EXISTS)) {
            cairo_surface_t *frame = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, sw, frame_h);
            cairo_t *cr = cairo_create(frame);
            cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
            cairo_set_source_surface(cr, sheet, 0, -fy);
            cairo_paint(cr);
            cairo_destroy(cr);
            cairo_surface_write_to_png(frame, out_path);
            cairo_surface_destroy(frame);
        }
        IM.ic_batt[i] = (IconRef){.kind = IMG_THEME, .name = out_path};
    }
    g_free(cache_dir);
    cairo_surface_destroy(sheet);
}

static void ensure_icons(void)
{
    if (IM.icons_loaded)
        return;
    IM.icons_loaded = true;
    char *pad = asset_path("icons/impose_plugin.tex_controller.png");
    if (pad)
        IM.ic_pad = (IconRef){.kind = IMG_THEME, .name = pad};
    char *numbers = asset_path("icons/impose_plugin.tex_controller_number.png");
    if (numbers)
        IM.ic_numbers = (IconRef){.kind = IMG_THEME, .name = numbers};
    char *red = asset_path("icons/impose_plugin.tex_red.png");
    if (red)
        IM.ic_red = (IconRef){.kind = IMG_THEME, .name = red};
    char *chg = asset_path("icons/impose_plugin.tex_charge_arrow.png");
    if (chg)
        IM.ic_charge = (IconRef){.kind = IMG_THEME, .name = chg};
    char *batt = asset_path("icons/impose_plugin.tex_battery.png");
    if (batt) {
        slice_battery_sheet(batt);
        g_free(batt);
    }
}

static bool is_controller_supply(const char *dir, const char *name)
{
    char *low = g_ascii_strdown(name, -1);
    bool hit = g_str_has_prefix(low, "ps-controller-battery") ||
               g_str_has_prefix(low, "sony_controller_battery") ||
               strstr(low, "controller") || strstr(low, "dualshock") ||
               strstr(low, "dualsense") || strstr(low, "gamepad") ||
               strstr(low, "xbox") || strstr(low, "gip") ||
               strstr(low, "steam") || strstr(low, "nintendo") ||
               strstr(low, "joycon") || strstr(low, "procon");
    g_free(low);
    if (hit)
        return true;
    /* Fallback: check Linux power_supply scope == "Device" and model_name */
    char *scope_path = g_build_filename(dir, name, "scope", NULL);
    char *model_path = g_build_filename(dir, name, "model_name", NULL);
    char *scope = NULL, *model = NULL;
    if (g_file_get_contents(scope_path, &scope, NULL, NULL) &&
        g_str_has_prefix(scope, "Device") &&
        g_file_get_contents(model_path, &model, NULL, NULL)) {
        char *mlow = g_ascii_strdown(model, -1);
        hit = strstr(mlow, "controller") || strstr(mlow, "gamepad") ||
              strstr(mlow, "dualshock") || strstr(mlow, "dualsense") ||
              strstr(mlow, "xbox") || strstr(mlow, "wireless");
        g_free(mlow);
    }
    g_free(scope);
    g_free(model);
    g_free(scope_path);
    g_free(model_path);
    return hit;
}

static int parse_capacity_level(const char *lvl)
{
    if (!lvl)
        return -1;
    if (g_str_has_prefix(lvl, "Full"))
        return 100;
    if (g_str_has_prefix(lvl, "High"))
        return 75;
    if (g_str_has_prefix(lvl, "Normal"))
        return 50;
    if (g_str_has_prefix(lvl, "Low"))
        return 20;
    if (g_str_has_prefix(lvl, "Critical"))
        return 5;
    return -1;
}

static void poll_controller_battery(void)
{
    IM.batt_pct = -1;
    IM.batt_charging = false;
    IM.batt_polled_at = app.now;
    const char *dir = "/sys/class/power_supply";
    GDir *d = g_dir_open(dir, 0, NULL);
    if (!d)
        return;
    const char *name;
    while ((name = g_dir_read_name(d))) {
        if (!is_controller_supply(dir, name))
            continue;
        char *cap_path = g_build_filename(dir, name, "capacity", NULL);
        char *lvl_path = g_build_filename(dir, name, "capacity_level", NULL);
        char *st_path = g_build_filename(dir, name, "status", NULL);
        char *buf = NULL;
        if (g_file_get_contents(cap_path, &buf, NULL, NULL)) {
            IM.batt_pct = CLAMP(atoi(buf), 0, 100);
            g_free(buf);
            buf = NULL;
        } else if (g_file_get_contents(lvl_path, &buf, NULL, NULL)) {
            IM.batt_pct = parse_capacity_level(buf);
            g_free(buf);
            buf = NULL;
        }
        if (g_file_get_contents(st_path, &buf, NULL, NULL)) {
            IM.batt_charging = g_str_has_prefix(buf, "Charging");
            g_free(buf);
        }
        g_free(cap_path);
        g_free(lvl_path);
        g_free(st_path);
        if (IM.batt_pct >= 0 || IM.batt_charging)
            break;
    }
    g_dir_close(d);
}

static void build_items(void)
{
    IM.count = 0;
    if (app.running > 0)
        IM.items[IM.count++] = (ImposeEntry){
            tr("impose_plugin/msg_game_quit", "Quit Game"), IMP_QUIT};
    IM.items[IM.count++] = (ImposeEntry){
        tr("impose_plugin/msg_power_off_console", "Turn Off the System"), IMP_OFF};
    IM.items[IM.count++] = (ImposeEntry){"Restart System", IMP_RESTART};
    IM.items[IM.count++] = (ImposeEntry){"Standby Mode", IMP_SUSPEND};
    IM.items[IM.count++] = (ImposeEntry){"Log Out", IMP_LOGOUT};
    if (IM.sel >= IM.count)
        IM.sel = 0;
}

static void action_failed(bool ok, const char *out, void *u)
{
    (void)u;
    if (!ok)
        dialog_message(NULL, proc_error(out, "The operation could not be performed."));
}

static void run_action(int action)
{
    switch (action) {
    case IMP_QUIT:
        if (app.close_active)
            app.close_active();
        break;
    case IMP_LOGOUT:
        if (app.dry_run) {
            g_printerr("dry-run: log out\n");
            return;
        }
        if (app.quit_session && app.quit_session())
            return;
        {
            const char *id = g_getenv("XDG_SESSION_ID");
            if (id)
                proc_change(ARGV("loginctl", "terminate-session", id), 10000, action_failed, NULL);
            else
                app.quit = true;
        }
        break;
    case IMP_OFF:
#ifdef __APPLE__
        proc_change(ARGV("pmset", "sleepnow"), 20000, action_failed, NULL);
#else
        proc_change(ARGV("systemctl", "poweroff"), 20000, action_failed, NULL);
#endif
        break;
    case IMP_RESTART:
#ifdef __APPLE__
        proc_change(ARGV("pmset", "sleepnow"), 20000, action_failed, NULL);
#else
        proc_change(ARGV("systemctl", "reboot"), 20000, action_failed, NULL);
#endif
        break;
    case IMP_SUSPEND:
#ifdef __APPLE__
        proc_change(ARGV("pmset", "sleepnow"), 20000, action_failed, NULL);
#else
        proc_change(ARGV("systemctl", "suspend"), 20000, action_failed, NULL);
#endif
        break;
    }
}

void impose_open(void)
{
    if (app.mode == MODE_HIDDEN || IM.open)
        return;
    ensure_icons();
    poll_controller_battery();
    build_items();
    IM.sel = 0;
    IM.sel_at = app.now;
    for (int i = 0; i < 5; i++)
        IM.item_scale[i] = (i == 0) ? 1.12f : 1.0f;
    IM.confirm_scale[0] = 1.12f;
    IM.confirm_scale[1] = 1.0f;
    IM.confirm = false;
    IM.confirm_mix = 0.0f;
    IM.page_at = app.now;
    IM.confirm_sel = 0;
    IM.open = true;
    audio_play(SND_DECIDE);
    if (app.wake)
        app.wake();
}

void impose_close(void)
{
    if (!IM.open)
        return;
    IM.open = false;
    IM.confirm = false;
    if (app.wake)
        app.wake();
}

bool impose_active(void)
{
    return IM.open || IM.alpha > 0.004f;
}

static void open_confirm(int action)
{
    IM.confirm = true;
    IM.confirm_action = action;
    IM.confirm_sel = 0; /* Yes */
    IM.sel_at = app.now;
    IM.page_at = app.now;
    switch (action) {
    case IMP_QUIT:
        IM.confirm_title = tr("impose_plugin/msg_game_quit_ask", "Do you want to quit the game?");
        break;
    case IMP_OFF:
        IM.confirm_title = tr("impose_plugin/msg_turnoff_system_ask", "Do you want to turn off the system?");
        break;
    case IMP_RESTART:
        IM.confirm_title = "Do you want to restart the system?";
        break;
    case IMP_SUSPEND:
        IM.confirm_title = "Do you want to put the system in standby mode?";
        break;
    case IMP_LOGOUT:
        IM.confirm_title = "Do you want to log out?";
        break;
    default:
        IM.confirm_title = tr("impose_plugin/msg_quit2_ask", "Do you want to quit?");
        break;
    }
}

bool impose_button(Button b)
{
    if (!IM.open)
        return false;
    if (IM.confirm) {
        switch (b) {
        case B_LEFT:
            if (IM.confirm_sel != 0) {
                IM.confirm_sel = 0;
                IM.sel_at = app.now;
                audio_play(SND_CURSOR);
            }
            return true;
        case B_RIGHT:
            if (IM.confirm_sel != 1) {
                IM.confirm_sel = 1;
                IM.sel_at = app.now;
                audio_play(SND_CURSOR);
            }
            return true;
        case B_CROSS:
            if (IM.confirm_sel == 0) {
                int act = IM.confirm_action;
                audio_play(SND_DECIDE);
                impose_close();
                run_action(act);
            } else {
                audio_play(SND_CANCEL);
                IM.confirm = false;
                IM.page_at = app.now;
            }
            return true;
        case B_CIRCLE:
        case B_TRIANGLE:
            audio_play(SND_CANCEL);
            IM.confirm = false;
            IM.page_at = app.now;
            return true;
        default:
            return true;
        }
    }
    switch (b) {
    case B_UP:
        IM.sel = (IM.sel - 1 + IM.count) % IM.count;
        IM.sel_at = app.now;
        audio_play(SND_CURSOR);
        return true;
    case B_DOWN:
        IM.sel = (IM.sel + 1) % IM.count;
        IM.sel_at = app.now;
        audio_play(SND_CURSOR);
        return true;
    case B_CROSS:
        audio_play(SND_DECIDE);
        open_confirm(IM.items[IM.sel].action);
        return true;
    case B_CIRCLE:
    case B_TRIANGLE:
        audio_play(SND_CANCEL);
        impose_close();
        return true;
    default:
        return true; /* swallow other inputs while overlay is open */
    }
}

static void draw_led_status(float cx, float cy, float s, float a)
{
    int pads = gamepad_count();
    /* impose_plugin.json exact 1080p coords (origin center, y-up -> screen y-down):
     * numbers_icon: x=-835, y=-258, w=164, h=54
     * led_red_1..4: x=-819,-775,-731,-687, y=-297, w=18, h=17
     * impose_text_0 ("Controller"): x=-650, y=-280
     * impose_text_3 ("Charge Level"): x=-650, y=-320 */
    float num_x = cx - 835.0f * s;
    float num_y = cy + 258.0f * s;
    float num_cx = num_x + 82.0f * s;
    float num_cy = num_y + 27.0f * s;

    /* Native 1 2 3 4 + dark/black box strip (164x54) */
    if (IM.ic_numbers.name)
        image_draw_in(&IM.ic_numbers, num_cx, num_cy, 164.0f * s, 54.0f * s, WHITE(a), 0.0f);

    /* Overlay native red LED (18x17) over active slots */
    if (IM.ic_red.name) {
        static const float led_xs[4] = {-819.0f, -775.0f, -731.0f, -687.0f};
        float led_y = cy + 297.0f * s;
        for (int i = 0; i < 4 && i < pads; i++) {
            float lx = cx + led_xs[i] * s;
            image_draw_in(&IM.ic_red, lx, led_y, 18.0f * s, 17.0f * s, WHITE(a), 0.0f);
        }
    }

    float info_x = cx - 650.0f * s;
    float row1_y = cy + 276.0f * s;
    float row2_y = cy + 314.0f * s;
    float fs = 23.0f * s;

    const char *lbl_ctrl = tr("impose_plugin/msg_controller", "Controller");
    const Text *tc = text_get(lbl_ctrl, fs, 0, 1, ALIGN_LEFT);
    text_draw(lbl_ctrl, fs, info_x, row1_y, 0, ALIGN_LEFT, WHITE(0.92f * a));
    float pad_x = info_x + tc->w + 30.0f * s;
    if (IM.ic_pad.name)
        image_draw_in(&IM.ic_pad, pad_x, row1_y, 34.0f * s, 25.0f * s, WHITE(0.95f * a), 0.0f);
    if (pads > 0)
        text_draw("1", 21.0f * s, pad_x + 26.0f * s, row1_y, 0, ALIGN_LEFT, WHITE(0.95f * a));
    else
        text_draw("-", 21.0f * s, pad_x + 26.0f * s, row1_y, 0, ALIGN_LEFT, WHITE(0.55f * a));

    const char *lbl_chg = "Charge Level";
    const Text *tl = text_get(lbl_chg, fs, 0, 1, ALIGN_LEFT);
    text_draw(lbl_chg, fs, info_x, row2_y, 0, ALIGN_LEFT, WHITE(0.92f * a));
    float batt_x = info_x + tl->w + 38.0f * s;
    if (IM.batt_pct < 0 && !IM.batt_charging) {
        text_draw("-", 22.0f * s, batt_x - 10.0f * s, row2_y, 0, ALIGN_LEFT, WHITE(0.55f * a));
    } else {
        int frame = IM.batt_pct < 0     ? 0
                    : IM.batt_pct >= 70 ? 0
                    : IM.batt_pct >= 35 ? 1
                    : IM.batt_pct >= 10 ? 2
                                        : 3;
        if (IM.batt_charging) {
            /* Animate charging bar cycle smoothly while plugged in */
            int step = (int)fmod(app.now * 1.5, 4.0);
            frame = 3 - step;
        }
        if (IM.ic_batt[frame].name)
            image_draw_in(&IM.ic_batt[frame], batt_x, row2_y, 45.0f * s, 26.0f * s,
                          WHITE(0.95f * a), 0.0f);
        if (IM.batt_charging && IM.ic_charge.name)
            image_draw_in(&IM.ic_charge, batt_x - 36.0f * s, row2_y, 24.0f * s, 28.0f * s,
                          WHITE(0.95f * a), 0.0f);
    }
}

void impose_draw(int w, int h, float s)
{
    float target = IM.open ? 1.0f : 0.0f;
    IM.alpha += (target - IM.alpha) * (IM.open ? 0.22f : 0.26f);
    if (IM.alpha < 0.004f) {
        IM.alpha = 0.0f;
        return;
    }
    float a = IM.alpha;
    float cx = w * 0.5f, cy = h * 0.5f;
    if (IM.open && app.now - IM.batt_polled_at > 2.0)
        poll_controller_battery();

    /* solid black full-screen background */
    gfx_rect(0, 0, (float)w, (float)h, (Color){0.0f, 0.0f, 0.0f, 1.0f * a});

    /* Top & bottom horizontal hairline bars: msgdlg_line_top/btm (y = ±340, h = 4, a = 0.7) */
    float line_off = 340.0f * s;
    float line_h = 2.5f * s;
    gfx_rect(0, cy - line_off - line_h * 0.5f, (float)w, line_h, WHITE(0.70f * a));
    gfx_rect(0, cy + line_off - line_h * 0.5f, (float)w, line_h, WHITE(0.70f * a));

    /* Date and time at top right, just above the top hairline */
    time_t t = time(NULL);
    struct tm tm_buf;
    if (localtime_r(&t, &tm_buf)) {
        char clock_str[64];
        strftime(clock_str, sizeof clock_str, "%-m/%-d %-I:%M %p", &tm_buf);
        text_draw(clock_str, 24.0f * s, w - 82.0f * s, cy - line_off - 30.0f * s, 0, ALIGN_RIGHT,
                  WHITE(0.92f * a));
    }

    /* Exact PS3 XMB measured blink cycle (metrics.h: GLOW_PERIOD_S = 1.2s,
     * triangle wave between GLOW_LOW = 0.30 and GLOW_HIGH = 0.68). */
    float gt = (float)fmod(fmax(0.0, app.now - IM.sel_at), M.GLOW_PERIOD_S) / M.GLOW_PERIOD_S;
    float glow = lerpf(M.GLOW_LOW, M.GLOW_HIGH, 1.0f - fabsf(2.0f * gt - 1.0f));

    /* Native impose_plugin.rco animations: anim_*_hide = 100ms, anim_*_show = 100ms */
    float dt_page = (float)fmax(0.0, app.now - IM.page_at);
    float target_mix = IM.confirm ? 1.0f : 0.0f;
    /* Two-phase 100ms out + 100ms in fade */
    float menu_a = 0.0f, conf_a = 0.0f;
    if (IM.confirm_mix == target_mix) {
        menu_a = IM.confirm ? 0.0f : 1.0f;
        conf_a = IM.confirm ? 1.0f : 0.0f;
    } else if (dt_page < 0.10f) {
        float out = 1.0f - (dt_page / 0.10f);
        menu_a = IM.confirm ? out : 0.0f;
        conf_a = IM.confirm ? 0.0f : out;
    } else if (dt_page < 0.20f) {
        float in = (dt_page - 0.10f) / 0.10f;
        menu_a = IM.confirm ? 0.0f : in;
        conf_a = IM.confirm ? in : 0.0f;
    } else {
        IM.confirm_mix = target_mix;
        menu_a = IM.confirm ? 0.0f : 1.0f;
        conf_a = IM.confirm ? 1.0f : 0.0f;
    }

    if (conf_a > 0.004f) {
        float ca = a * conf_a;
        /* impose_confirm_yn: title above, Yes/No side-by-side */
        text_draw(IM.confirm_title, 28.0f * s, cx, cy - 28.0f * s, w * 0.7f, ALIGN_CENTER,
                  WHITE(0.95f * ca));
        const char *yes = tr("impose_plugin/msg_yes", "Yes");
        const char *no = tr("impose_plugin/msg_no", "No");
        float opt_x = 90.0f * s;
        float opt_y = cy + 32.0f * s;
        for (int i = 0; i < 2; i++) {
            float target_sc = (IM.confirm_sel == i) ? 1.12f : 1.0f;
            IM.confirm_scale[i] += (target_sc - IM.confirm_scale[i]) * 0.22f;
        }
        text_draw_ex(yes, 26.0f * s, IM.confirm_scale[0], cx - opt_x, opt_y, 0, ALIGN_CENTER,
                     WHITE((IM.confirm_sel == 0 ? 1.0f : 0.48f) * ca),
                     IM.confirm_sel == 0 ? glow : 0.0f);
        text_draw_ex(no, 26.0f * s, IM.confirm_scale[1], cx + opt_x, opt_y, 0, ALIGN_CENTER,
                     WHITE((IM.confirm_sel == 1 ? 1.0f : 0.48f) * ca),
                     IM.confirm_sel == 1 ? glow : 0.0f);
    }
    if (menu_a > 0.004f) {
        float ma = a * menu_a;
        /* impose_menu_item_0..4 exact 1080p vertical step: 40px (y = 60, 20, -20, -60, -100) */
        float step = 40.0f * s;
        float top_y = cy - ((IM.count - 1) * 0.5f) * step;
        for (int i = 0; i < IM.count; i++) {
            float y = top_y + i * step;
            bool sel = (i == IM.sel);
            float target_sc = sel ? 1.12f : 1.0f;
            IM.item_scale[i] += (target_sc - IM.item_scale[i]) * 0.22f;
            Color fg = sel ? WHITE(1.0f * ma) : WHITE(0.55f * ma);
            text_draw_ex(IM.items[i].label, 26.0f * s, IM.item_scale[i], cx, y, w * 0.6f,
                         ALIGN_CENTER, fg, sel ? glow : 0.0f);
        }
    }

    /* Bottom-left LEDs (1 2 3 4) + Controller / Charge Level */
    draw_led_status(cx, cy, s, a);

    /* Widened Enter / Back footer below the bottom hairline (Western layout) */
    const char *enter_lbl = app.hints == HINT_SONY   ? "✕  Enter"
                            : app.hints == HINT_KEYS ? "Enter  Select"
                                                     : "A  Enter";
    const char *back_lbl = app.hints == HINT_SONY   ? "○  Back"
                           : app.hints == HINT_KEYS ? "Esc  Back"
                                                    : "B  Back";
    float leg_y = cy + line_off + 38.0f * s;
    float leg_off = 190.0f * s;
    text_draw(enter_lbl, 21.0f * s, cx - leg_off, leg_y, 0, ALIGN_CENTER, WHITE(0.88f * a));
    text_draw(back_lbl, 21.0f * s, cx + leg_off, leg_y, 0, ALIGN_CENTER, WHITE(0.88f * a));
}
