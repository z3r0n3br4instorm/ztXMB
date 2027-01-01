/* Date and Time Settings: matches native PS3 XMB (manual clock picker, reset
 * to system/network time, formats, 111 PS3 time zones, daylight saving). */
#include "pages.h"
#include "settings.h"
#include "setup.h"
#include "status.h"
#include "util.h"
#include <string.h>

static void set_int(const char *key, int v)
{
    config_set_int(key, v);
    ui_rebuild("set:date");
}

static const char *date_name(int i)
{
    return i == 0 ? SYS("msg_datetime_fmt_mdy", "MM/DD/YYYY")
         : i == 1 ? SYS("msg_datetime_fmt_dmy", "DD/MM/YYYY") : SYS("msg_datetime_fmt_ymd", "YYYY/MM/DD");
}

static void clock_saved(int year, int month, int day, int hour, int minute)
{
    status_set_datetime(year, month, day, hour, minute);
    ui_rebuild("set:date");
}

static void set_datetime_mode(const char *arg, int mode)
{
    (void)arg;
    if (mode == 0) {
        GDateTime *now = status_now();
        clock_show(SYS("msg_datetime", "Date and Time"),
                   g_date_time_get_year(now), g_date_time_get_month(now),
                   g_date_time_get_day_of_month(now), g_date_time_get_hour(now),
                   g_date_time_get_minute(now), clock_saved);
        g_date_time_unref(now);
    } else {
        status_reset_time();
        ui_rebuild("set:date");
        dialog_message(NULL, SYS("msg_set_datetime_completed", "Date and time set completed."));
    }
}

static void act_datetime(Item *it)
{
    panel_begin(it->title);
    panel_add(SYS("msg_set_manual", "Set Manually"), true, set_datetime_mode, NULL, 0);
    panel_add(SYS("msg_set_viainternet", "Set via Internet"), false, set_datetime_mode, NULL, 1);
    panel_show();
}

static void act_date(Item *it)
{
    int cur = CLAMP(config_int("date_format", 0), 0, 2);
    panel_begin(it->title);
    for (int i = 0; i < 3; i++)
        panel_add(date_name(i), i == cur, set_int, "date_format", i);
    panel_show();
}

static void act_clock(Item *it)
{
    panel_begin(it->title);
    panel_add(SYS("msg_time_fmt_12", "12-Hour Clock"), !status_24h(), set_int, "clock_24h", 0);
    panel_add(SYS("msg_time_fmt_24", "24-Hour Clock"), status_24h(), set_int, "clock_24h", 1);
    panel_show();
}

static void set_zone(const char *tz_id, int unused)
{
    (void)unused;
    status_set_timezone(tz_id);
    ui_rebuild("set:date");
}

static const char *zone_label_for(const char *tz_id)
{
    int n = setup_zone_count();
    for (int i = 0; i < n; i++)
        if (!g_strcmp0(setup_zone_id(i), tz_id))
            return setup_zone_label(i);
    return tz_id;
}

static void act_zone(Item *it)
{
    const char *cur = status_timezone_id();
    int n = setup_zone_count();
    panel_begin(it->title);
    for (int i = 0; i < n; i++) {
        const char *id = setup_zone_id(i);
        panel_add(setup_zone_label(i), !g_strcmp0(id, cur), set_zone, id, 0);
    }
    panel_show();
}

static void set_dst(const char *unused, int mode)
{
    (void)unused;
    status_set_dst_mode(mode);
    ui_rebuild("set:date");
}

static void act_dst(Item *it)
{
    bool dst = status_is_dst();
    panel_begin(it->title);
    panel_add(SYS("msg_time_standard", "Standard"), !dst, set_dst, NULL, 0);
    panel_add(SYS("msg_summertime", "Daylight Saving"), dst, set_dst, NULL, 1);
    panel_show();
}

void datetime_populate(Level *l)
{
    GDateTime *now = status_now();
    char *day = status_format_date(now), *clock = status_format_clock(now);
    char *both = g_strdup_printf("%s %s", day, clock);
    set_row(l, "now", SYS("msg_datetime", "Date and Time"),
            SYS("msg_datetime_explanation", "Sets the date and time for this system."),
            both, act_datetime);
    set_row(l, "date", SYS("msg_date_fmt", "Date Format"),
            SYS("msg_date_fmt_explanation", "Sets the order of display for year, month and day."),
            date_name(CLAMP(config_int("date_format", 0), 0, 2)), act_date);
    set_row(l, "clock", SYS("msg_time_fmt", "Time Format"),
            SYS("msg_time_fmt_explanation", "Sets the time display to either a 12-hour or 24-hour clock."),
            status_24h() ? SYS("msg_time_fmt_24", "24-Hour Clock") : SYS("msg_time_fmt_12", "12-Hour Clock"),
            act_clock);
    set_row(l, "zone", SYS("msg_timezone", "Time Zone"),
            SYS("msg_timezone_explanation", "Sets the time zone to be used as the basis for time settings."),
            zone_label_for(status_timezone_id()), act_zone);
    set_row(l, "dst", SYS("msg_summertime", "Daylight Saving"),
            SYS("msg_summertime_explanation", "Sets for daylight saving time."),
            status_is_dst() ? SYS("msg_summertime", "Daylight Saving") : SYS("msg_time_standard", "Standard"),
            act_dst);
    g_free(both);
    g_free(day);
    g_free(clock);
    g_date_time_unref(now);
}
