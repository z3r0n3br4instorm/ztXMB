#include "setup.h"
#include "app.h"
#include "boot.h"
#include "pages.h"
#include "stream.h"
#include "ui.h"
#include "util.h"
#include <string.h>

#define TOOL "ztxmb-install"
#define T(id, def) tr("sysconf_plugin/" id, def)
#define TITLE T("msg_initsetup", "Initial Setup")
#define S(o, k) json_str(o, k, "")

static const struct { const char *id, *zone, *name; } zones[] = {
    {"sysconf_plugin/msg_timezone_samoa_american", "Pacific/Pago_Pago", NULL},
    {"sysconf_plugin/msg_timezone_midway_islands", "Pacific/Midway", NULL},
    {"sysconf_plugin/msg_timezone_united_states_hawaii", "Pacific/Honolulu", NULL},
    {"sysconf_plugin/msg_timezone_united_states_alaska", "America/Anchorage", NULL},
    {"sysconf_plugin/msg_timezone_pacific_us_canada", "America/Los_Angeles", NULL},
    {"sysconf_plugin/msg_timezone_mexico_tijuana", "America/Tijuana", NULL},
    {"sysconf_plugin/msg_timezone_mountain_us_canada", "America/Denver", NULL},
    {"sysconf_plugin/msg_timezone_mexico_chihuahua", "America/Chihuahua", NULL},
    {"sysconf_plugin/msg_timezone_sanjose_costa_rica", "America/Costa_Rica", NULL},
    {"sysconf_plugin/msg_timezone_central_us_canada", "America/Chicago", NULL},
    {"sysconf_plugin/msg_timezone_mexico_mexico_city", "America/Mexico_City", NULL},
    {"sysconf_plugin/msg_timezone_quito_ecuador", "America/Guayaquil", NULL},
    {"sysconf_plugin/msg_timezone_eastern_us_canada", "America/New_York", NULL},
    {"sysconf_plugin/msg_timezone_panama", "America/Panama", NULL},
    {"sysconf_plugin/msg_timezone_bogota_colombia", "America/Bogota", NULL},
    {"sysconf_plugin/msg_timezone_lima_peru", "America/Lima", NULL},
    {"sysconf_plugin/msg_timezone_venezuela", "America/Caracas", NULL},
    {"sysconf_plugin/msg_timezone_chile_santiago", "America/Santiago", NULL},
    {"sysconf_plugin/msg_timezone_canada_atlantic", "America/Halifax", NULL},
    {"sysconf_plugin/msg_timezone_puerto_rico", "America/Puerto_Rico", NULL},
    {"sysconf_plugin/msg_timezone_la_paz_bolivia", "America/La_Paz", NULL},
    {"sysconf_plugin/msg_timezone_canada_newfoundland", "America/St_Johns", NULL},
    {"sysconf_plugin/msg_timezone_sao_paulo_brazil", "America/Sao_Paulo", NULL},
    {"sysconf_plugin/msg_timezone_buenos_aires_argentine", "America/Argentina/Buenos_Aires", NULL},
    {"sysconf_plugin/msg_timezone_portugal_azores", "Atlantic/Azores", NULL},
    {"sysconf_plugin/msg_timezone_morocco", "Africa/Casablanca", NULL},
    {"sysconf_plugin/msg_timezone_ireland", "Europe/Dublin", NULL},
    {"sysconf_plugin/msg_timezone_portugal_lisbon", "Europe/Lisbon", NULL},
    {"sysconf_plugin/msg_timezone_iceland", "Atlantic/Reykjavik", NULL},
    {"sysconf_plugin/msg_timezone_united_kingdom", "Europe/London", NULL},
    {"sysconf_plugin/msg_timezone_netherlands", "Europe/Amsterdam", NULL},
    {"sysconf_plugin/msg_timezone_algeria", "Africa/Algiers", NULL},
    {"sysconf_plugin/msg_timezone_andorra", "Europe/Andorra", NULL},
    {"sysconf_plugin/msg_timezone_austria", "Europe/Vienna", NULL},
    {"sysconf_plugin/msg_timezone_namibia", "Africa/Windhoek", NULL},
    {"sysconf_plugin/msg_timezone_norway", "Europe/Oslo", NULL},
    {"sysconf_plugin/msg_timezone_denmark", "Europe/Copenhagen", NULL},
    {"sysconf_plugin/msg_timezone_croatia", "Europe/Zagreb", NULL},
    {"sysconf_plugin/msg_timezone_bosnia_and_herzegovina", "Europe/Sarajevo", NULL},
    {"sysconf_plugin/msg_timezone_san_marino", "Europe/San_Marino", NULL},
    {"sysconf_plugin/msg_timezone_macedonia", "Europe/Skopje", NULL},
    {"sysconf_plugin/msg_timezone_sweden", "Europe/Stockholm", NULL},
    {"sysconf_plugin/msg_timezone_tunisia", "Africa/Tunis", NULL},
    {"sysconf_plugin/msg_timezone_albania", "Europe/Tirane", NULL},
    {"sysconf_plugin/msg_timezone_france", "Europe/Paris", NULL},
    {"sysconf_plugin/msg_timezone_malta", "Europe/Malta", NULL},
    {"sysconf_plugin/msg_timezone_liechtenstein", "Europe/Vaduz", NULL},
    {"sysconf_plugin/msg_timezone_hungary", "Europe/Budapest", NULL},
    {"sysconf_plugin/msg_timezone_slovakia", "Europe/Bratislava", NULL},
    {"sysconf_plugin/msg_timezone_czech_republic", "Europe/Prague", NULL},
    {"sysconf_plugin/msg_timezone_belgium", "Europe/Brussels", NULL},
    {"sysconf_plugin/msg_timezone_yugoslavia", "Europe/Belgrade", NULL},
    {"sysconf_plugin/msg_timezone_germany", "Europe/Berlin", NULL},
    {"sysconf_plugin/msg_timezone_switzerland", "Europe/Zurich", NULL},
    {"sysconf_plugin/msg_timezone_spain_madrid", "Europe/Madrid", NULL},
    {"sysconf_plugin/msg_timezone_monaco", "Europe/Monaco", NULL},
    {"sysconf_plugin/msg_timezone_slovenia", "Europe/Ljubljana", NULL},
    {"sysconf_plugin/msg_timezone_luxembourg", "Europe/Luxembourg", NULL},
    {"sysconf_plugin/msg_timezone_italy", "Europe/Rome", NULL},
    {"sysconf_plugin/msg_timezone_poland", "Europe/Warsaw", NULL},
    {"sysconf_plugin/msg_timezone_greece", "Europe/Athens", NULL},
    {"sysconf_plugin/msg_timezone_jordan", "Asia/Amman", NULL},
    {"sysconf_plugin/msg_timezone_turkey", "Europe/Istanbul", NULL},
    {"sysconf_plugin/msg_timezone_israel", "Asia/Jerusalem", NULL},
    {"sysconf_plugin/msg_timezone_egypt", "Africa/Cairo", NULL},
    {"sysconf_plugin/msg_timezone_ukraine", "Europe/Kyiv", NULL},
    {"sysconf_plugin/msg_timezone_bulgaria", "Europe/Sofia", NULL},
    {"sysconf_plugin/msg_timezone_syrian_arab_republic", "Asia/Damascus", NULL},
    {"sysconf_plugin/msg_timezone_estonia", "Europe/Tallinn", NULL},
    {"sysconf_plugin/msg_timezone_cyprus", "Asia/Nicosia", NULL},
    {"sysconf_plugin/msg_timezone_lithuania", "Europe/Vilnius", NULL},
    {"sysconf_plugin/msg_timezone_romania", "Europe/Bucharest", NULL},
    {"sysconf_plugin/msg_timezone_lebanon", "Asia/Beirut", NULL},
    {"sysconf_plugin/msg_timezone_finland", "Europe/Helsinki", NULL},
    {"sysconf_plugin/msg_timezone_belarus", "Europe/Minsk", NULL},
    {"sysconf_plugin/msg_timezone_south_africa", "Africa/Johannesburg", NULL},
    {"sysconf_plugin/msg_timezone_latvia", "Europe/Riga", NULL},
    {"sysconf_plugin/msg_timezone_kuwait", "Asia/Kuwait", NULL},
    {"sysconf_plugin/msg_timezone_iraq", "Asia/Baghdad", NULL},
    {"sysconf_plugin/msg_timezone_bahrain", "Asia/Bahrain", NULL},
    {"sysconf_plugin/msg_timezone_russian_federation_moscow", "Europe/Moscow", NULL},
    {"sysconf_plugin/msg_timezone_saudi_arabia", "Asia/Riyadh", NULL},
    {"sysconf_plugin/msg_timezone_iran", "Asia/Tehran", NULL},
    {"sysconf_plugin/msg_timezone_united_arab_emirates", "Asia/Dubai", NULL},
    {"sysconf_plugin/msg_timezone_armenia", "Asia/Yerevan", NULL},
    {"sysconf_plugin/msg_timezone_georgia", "Asia/Tbilisi", NULL},
    {"sysconf_plugin/msg_timezone_azerbaijan", "Asia/Baku", NULL},
    {"sysconf_plugin/msg_timezone_oman", "Asia/Muscat", NULL},
    {"sysconf_plugin/msg_timezone_afghanistan", "Asia/Kabul", NULL},
    {"sysconf_plugin/msg_timezone_pakistan", "Asia/Karachi", NULL},
    {"sysconf_plugin/msg_timezone_uzbekistan", "Asia/Tashkent", NULL},
    {"sysconf_plugin/msg_timezone_kyrgyzstan", "Asia/Bishkek", NULL},
    {"sysconf_plugin/msg_timezone_india", "Asia/Kolkata", NULL},
    {NULL, "Asia/Colombo", "GMT+05:30 Colombo"}, /* not on the console */
    {"sysconf_plugin/msg_timezone_nepal", "Asia/Kathmandu", NULL},
    {"sysconf_plugin/msg_timezone_astana_kazakstan", "Asia/Almaty", NULL},
    {"sysconf_plugin/msg_timezone_bangladesh", "Asia/Dhaka", NULL},
    {"sysconf_plugin/msg_timezone_thailand", "Asia/Bangkok", NULL},
    {"sysconf_plugin/msg_timezone_malaysia", "Asia/Kuala_Lumpur", NULL},
    {"sysconf_plugin/msg_timezone_singapore", "Asia/Singapore", NULL},
    {"sysconf_plugin/msg_timezone_taiwan_province_of_china", "Asia/Taipei", NULL},
    {"sysconf_plugin/msg_timezone_australia_perth", "Australia/Perth", NULL},
    {"sysconf_plugin/msg_timezone_china", "Asia/Shanghai", NULL},
    {"sysconf_plugin/msg_timezone_hong_kong", "Asia/Hong_Kong", NULL},
    {"sysconf_plugin/msg_timezone_korea", "Asia/Seoul", NULL},
    {"sysconf_plugin/msg_timezone_japan", "Asia/Tokyo", NULL},
    {"sysconf_plugin/msg_timezone_australia_adelaide", "Australia/Adelaide", NULL},
    {"sysconf_plugin/msg_timezone_australia_sydney", "Australia/Sydney", NULL},
    {"sysconf_plugin/msg_timezone_new_zealand", "Pacific/Auckland", NULL},
    {"sysconf_plugin/msg_timezone_fiji", "Pacific/Fiji", NULL},
    {"sysconf_plugin/msg_timezone_samoa_independent", "Pacific/Apia", NULL},
};

static struct {
    bool on;
    char *zone, *user, *password, *drive, *what; /* what: the drive in words */
    Json *drives;
    Stream *work;
    char *why;
    bool ok;
} su;

bool setup_running(void) { return su.on; }
bool setup_possible(void) { return have_program(TOOL); }

int setup_zone_count(void) { return (int)G_N_ELEMENTS(zones); }
const char *setup_zone_id(int i)
{
    return i >= 0 && i < (int)G_N_ELEMENTS(zones) ? zones[i].zone : NULL;
}
const char *setup_zone_label(int i)
{
    if (i < 0 || i >= (int)G_N_ELEMENTS(zones))
        return NULL;
    return zones[i].name ? zones[i].name : tr(zones[i].id, zones[i].zone);
}

static void set(char **at, const char *to)
{
    if (*at == to)
        return;
    char *copy = g_strdup(to);
    if (*at) /* one of them is a password */
        memset(*at, 0, strlen(*at));
    g_free(*at);
    *at = copy;
}

static void step_welcome(void);
static void step_zone(void);
static void step_user(void);
static void step_password(void);
static void step_drive(void);

/* The texts of the console name the button as %e. */
static char *with_button(const char *text)
{
    char **parts = g_strsplit(text, "%e", -1);
    char *s = g_strjoinv(app.hints == HINT_KEYS ? "Enter" : app.hints == HINT_SONY ? "\xC3\x97" : "A", parts);
    g_strfreev(parts);
    return s;
}

/* ---- the questions ---------------------------------------------------- */

static void leave(const char *arg, int n)
{
    (void)arg, (void)n;
    page_close();
    set(&su.password, NULL);
    su.on = false;
}

static void ask_leave(void)
{
    dialog_confirm(NULL, "Do you want to cancel the setup?\nNothing has been changed on this computer.", NULL, leave, NULL, 0);
}

static void welcomed(const char *arg)
{
    (void)arg;
    step_zone();
}

static void step_welcome(void)
{
    char *text = with_button("This system will be installed on a drive of this computer.\n\n"
                             "Press the %e button to continue.");
    choice_begin(TITLE, text, welcomed, ask_leave);
    g_free(text);
    choice_show(NULL);
}

static void zone_chosen(const char *zone)
{
    set(&su.zone, zone);
    step_user();
}

static void step_zone(void)
{
    choice_begin(TITLE, T("msg_tz_select", "Select a time zone."), zone_chosen, step_welcome);
    for (unsigned i = 0; i < G_N_ELEMENTS(zones); i++)
        choice_add(zones[i].name ? zones[i].name : tr(zones[i].id, zones[i].zone), NULL, NULL, zones[i].zone);
    choice_show(su.zone ? su.zone : "Europe/London");
}

static void user_entered(const char *text, const char *arg)
{
    (void)arg;
    set(&su.user, text);
    step_password();
}

static void step_user(void)
{
    text_show(T("msg_user_name", "User Name"), su.user ? su.user : "User1", user_entered, NULL);
    text_back(step_zone);
}

static void repeated(const char *text, const char *arg)
{
    (void)arg;
    if (!strcmp(text, su.password)) {
        step_drive();
    } else {
        step_password();
        dialog_message(NULL, "The passwords are different.\nEnter the password again.");
    }
}

static void password_entered(const char *text, const char *arg)
{
    (void)arg;
    set(&su.password, text);
    text_show("Password (Confirm)", "", repeated, NULL);
    text_secret();
    text_back(step_password);
}

static void step_password(void)
{
    text_show("Password", "", password_entered, NULL);
    text_secret();
    text_back(step_user);
}

/* ---- the drive -------------------------------------------------------- */

static void install(const char *arg, int n);

static void drive_chosen(const char *key)
{
    if (!key) { /* there was none: look again */
        step_drive();
        return;
    }
    set(&su.drive, key);
    for (unsigned i = 0; su.drives && i < su.drives->kids->len; i++) {
        const Json *d = su.drives->kids->pdata[i];
        if (!strcmp(S(d, "key"), key)) {
            g_free(su.what);
            su.what = g_strdup_printf("%s (%s)", S(d, "name"), S(d, "size"));
        }
    }
    char *text = g_strdup_printf("%s\n\n%s", su.what, "If you format, all data on this drive will be deleted.\n"
                                 "This data cannot be restored.\nAre you sure you want to continue?");
    dialog_confirm(T("msg_hdd_format", "Format System Storage"), text, NULL, install, NULL, 0);
    g_free(text);
}

static void drives_read(bool ok, const char *out, void *user)
{
    (void)user;
    if (!su.on)
        return;
    json_free(su.drives);
    su.drives = json_records(ok ? out : "");
    unsigned n = 0;
    for (unsigned i = 0; i < su.drives->kids->len; i++)
        n += *S(su.drives->kids->pdata[i], "key") != 0;
    choice_begin(TITLE, !ok ? proc_error(out, "The drives could not be read.")
                        : n ? "Select the drive to install the system on."
                            : "There is no drive of 16 GB or more.\nConnect a drive, and then try again.",
                 drive_chosen, step_password);
    for (unsigned i = 0; i < su.drives->kids->len; i++) {
        const Json *d = su.drives->kids->pdata[i];
        if (*S(d, "key"))
            choice_add(S(d, "name"), S(d, "size"), S(d, "note"), S(d, "key"));
    }
    choice_show(su.drive);
}

static void step_drive(void)
{
    progress_show("Checking the drives...\nPlease wait.", NULL);
    proc_run(ARGV(TOOL, "drives"), 30000, drives_read, NULL);
}

/* ---- the work --------------------------------------------------------- */

static void restart_failed(bool ok, const char *out, void *user)
{
    (void)user;
    if (!ok)
        dialog_message(NULL, proc_error(out, "The operation could not be performed."));
}

static void restart(const char *arg)
{
    (void)arg;
    proc_change(ARGV("systemctl", "reboot"), 20000, restart_failed, NULL);
}

static void line_read(const char *line, void *user)
{
    (void)user;
    Json *j = json_parse(line);
    if (!j)
        return;
    if (json_get(j, "part"))
        progress_update(json_num(j, "part", 0), NULL);
    if (*S(j, "error"))
        set(&su.why, S(j, "error"));
    su.ok |= json_true(j, "ok");
    json_free(j);
}

static void work_done(bool ok, void *user)
{
    (void)user;
    su.work = NULL;
    if (ok && su.ok) {
        set(&su.password, NULL);
        char *button = with_button("Press the %e button to restart the system."), *text;
        text = g_strdup_printf("%s\n\n%s\nWhen the screen goes dark, remove the medium you started from.", T("msg_installed", "Install completed."), button);
        choice_begin(TITLE, text, restart, NULL);
        g_free(text);
        g_free(button);
        choice_show(NULL);
        return;
    }
    step_drive();
    dialog_message(NULL, su.why ? su.why : "The system could not be installed.");
}

static void install(const char *arg, int n)
{
    (void)arg, (void)n;
    if (su.work || proc_pretend(ARGV(TOOL, "run")))
        return;
    set(&su.why, NULL);
    su.ok = false;
    GString *in = g_string_new("{\"drive\":");
    json_quote(in, su.drive);
    g_string_append(in, ",\"zone\":");
    json_quote(in, su.zone);
    g_string_append(in, ",\"user\":");
    json_quote(in, su.user);
    g_string_append(in, ",\"password\":"); /* through stdin: nobody else sees it */
    json_quote(in, su.password);
    g_string_append(in, "}\n");
    progress_show(T("msg_installing", "Installing...\nDo not turn off the system."), NULL);
    progress_update(0, NULL);
    su.work = stream_start(ARGV(TOOL, "run"), STREAM_PLAIN, in->str, line_read, work_done, NULL);
    memset(in->str, 0, in->len);
    g_string_free(in, TRUE);
    if (!su.work)
        work_done(false, NULL);
}

/* ---- */

void setup_start(void)
{
    if (su.work || !setup_possible())
        return;
    su.on = true;
    step_welcome();
}

static gboolean after_start(void *unused)
{
    (void)unused;
    if (boot_locked() || app.mode != MODE_HOME)
        return TRUE;
    setup_start();
    return FALSE;
}

void setup_init(void)
{
    char *line = read_file_line("/proc/cmdline");
    bool asked = g_getenv("ZRN_SETUP") || (line && strstr(line, "ztxmb.install"));
    g_free(line);
    if (!asked || !setup_possible())
        return;
    su.on = true; /* from now on: the menu does not flash up before the first page */
    g_timeout_add(100, after_start, NULL);
}
