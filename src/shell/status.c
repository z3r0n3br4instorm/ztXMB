#include "status.h"
#include "app.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>

Status status = {.battery = -1};

#ifndef __APPLE__ /* there: status_mac.c */
static char *sys(const char *base, const char *name, const char *file)
{
    char *p = g_build_filename(base, name, file, NULL), *v = read_file_line(p);
    g_free(p);
    return v;
}

static void poll_battery(void)
{
    static const char base[] = "/sys/class/power_supply";
    status.battery = -1;
    status.charging = false;
    GDir *d = g_dir_open(base, 0, NULL);
    const char *n;
    while (d && (n = g_dir_read_name(d))) {
        char *type = sys(base, n, "type"), *scope = sys(base, n, "scope");
        /* scope=Device is the battery of a mouse or gamepad. */
        if (!g_strcmp0(type, "Battery") && g_strcmp0(scope, "Device")) {
            char *cap = sys(base, n, "capacity"), *st = sys(base, n, "status");
            if (cap)
                status.battery = CLAMP(atoi(cap), 0, 100);
            status.charging = !g_strcmp0(st, "Charging");
            g_free(cap);
            g_free(st);
        }
        g_free(type);
        g_free(scope);
    }
    if (d)
        g_dir_close(d);
}

static void poll_net(void)
{
    static const char base[] = "/sys/class/net";
    NetState best = NET_NONE;
    GDir *d = g_dir_open(base, 0, NULL);
    const char *n;
    while (d && (n = g_dir_read_name(d))) {
        char *dev = g_build_filename(base, n, "device", NULL); /* real hardware only */
        char *wl = g_build_filename(base, n, "wireless", NULL);
        char *st = sys(base, n, "operstate");
        if (!g_strcmp0(st, "up") && g_file_test(dev, G_FILE_TEST_EXISTS)) {
            if (!g_file_test(wl, G_FILE_TEST_EXISTS))
                best = NET_WIRED;
            else if (best == NET_NONE)
                best = NET_WIFI;
        }
        g_free(dev);
        g_free(wl);
        g_free(st);
    }
    if (d)
        g_dir_close(d);
    status.net = best;
}

void status_poll(void)
{
    poll_battery();
    poll_net();
}
#endif

static GTimeZone *cached_tz;
static char *cached_tz_id;

static GTimeZone *active_tz(void)
{
    if (!cached_tz) {
        char *cfg = config_str("timezone", "");
        if (cfg && *cfg)
            cached_tz = g_time_zone_new_identifier(cfg);
        if (!cached_tz)
            cached_tz = g_time_zone_new_local();
        g_free(cached_tz_id);
        cached_tz_id = g_strdup(g_time_zone_get_identifier(cached_tz));
        g_free(cfg);
    }
    return cached_tz;
}

static int64_t config_time_offset(void)
{
    char *s = config_str("time_offset", "0");
    int64_t off = s ? (int64_t)g_ascii_strtoll(s, NULL, 10) : 0;
    g_free(s);
    return off;
}

static int dst_delta_for(bool tz_dst, int mode)
{
    if (mode == 1 && !tz_dst)
        return 3600;
    if (mode == 0 && tz_dst)
        return -3600;
    return 0;
}

int status_dst_mode(void)
{
    int m = config_int("dst_mode", -1);
    return (m == 0 || m == 1) ? m : -1;
}

GDateTime *status_now(void)
{
    time_t base = time(NULL) + (app.has_time_override ? app.time_offset : config_time_offset());
    GTimeZone *tz = active_tz();
    GDateTime *utc = g_date_time_new_from_unix_utc(base);
    GDateTime *local = g_date_time_to_timezone(utc, tz);
    g_date_time_unref(utc);
    int delta = dst_delta_for(g_date_time_is_daylight_savings(local), status_dst_mode());
    if (delta) {
        GDateTime *shifted = g_date_time_add_seconds(local, delta);
        g_date_time_unref(local);
        local = shifted;
    }
    return local;
}

const char *status_timezone_id(void)
{
    active_tz();
    return cached_tz_id ? cached_tz_id : "";
}

void status_set_timezone(const char *tz_id)
{
    config_set_str("timezone", tz_id ? tz_id : "");
    g_clear_pointer(&cached_tz, g_time_zone_unref);
    g_clear_pointer(&cached_tz_id, g_free);
    active_tz();
}

bool status_is_dst(void)
{
    int mode = status_dst_mode();
    if (mode == 0)
        return false;
    if (mode == 1)
        return true;
    GDateTime *now = status_now();
    bool dst = g_date_time_is_daylight_savings(now);
    g_date_time_unref(now);
    return dst;
}

void status_set_dst_mode(int mode)
{
    config_set_int("dst_mode", mode == 1 ? 1 : mode == 0 ? 0 : -1);
}

void status_set_datetime(int year, int month, int day, int hour, int minute)
{
    GTimeZone *tz = active_tz();
    GDateTime *dt = g_date_time_new(tz, year, month, day, hour, minute, 0);
    if (!dt)
        return;
    int delta = dst_delta_for(g_date_time_is_daylight_savings(dt), status_dst_mode());
    int64_t target_utc = (int64_t)g_date_time_to_unix(dt) - delta;
    g_date_time_unref(dt);
    int64_t off = target_utc - (int64_t)time(NULL);
    char buf[32];
    g_snprintf(buf, sizeof buf, "%" G_GINT64_FORMAT, off);
    config_set_str("time_offset", buf);
    app.has_time_override = false;
    app.time_offset = 0;
}

void status_reset_time(void)
{
    config_set_str("time_offset", "0");
    app.has_time_override = false;
    app.time_offset = 0;
}

const char *status_date_order(void)
{
    static const char *const o[] = {"mdy", "dmy", "ymd"};
    return o[CLAMP(config_int("date_format", 0), 0, 2)];
}

bool status_24h(void) { return config_int("clock_24h", 1) != 0; }

char *status_format_date(GDateTime *t)
{
    const char *o = status_date_order();
    return g_date_time_format(t, o[0] == 'm' ? "%-m/%-d/%Y" : o[0] == 'd' ? "%-d/%-m/%Y" : "%Y/%-m/%-d");
}

char *status_format_clock(GDateTime *t)
{
    return g_date_time_format(t, status_24h() ? "%-H:%M" : "%-I:%M %p");
}
