/* Clock, network and battery for the top right corner. */
#ifndef ZRN_XMB_STATUS_H
#define ZRN_XMB_STATUS_H
#include <glib.h>
#include <stdbool.h>
typedef enum { NET_NONE, NET_WIRED, NET_WIFI } NetState;
typedef struct {
    NetState net;
    int battery;          /* percent, -1 = no battery */
    bool charging;
} Status;
extern Status status;
void status_poll(void);                       /* cheap reads from /sys */
/* Effective wall time with configured offset, time zone and DST applied. */
GDateTime *status_now(void);
const char *status_timezone_id(void);
void status_set_timezone(const char *tz_id);
int status_dst_mode(void);                    /* -1 auto, 0 standard, 1 daylight saving */
bool status_is_dst(void);
void status_set_dst_mode(int mode);
void status_set_datetime(int year, int month, int day, int hour, int minute);
void status_reset_time(void);
/* User-chosen formats; the caller frees. */
char *status_format_date(GDateTime *t);
char *status_format_clock(GDateTime *t);
const char *status_date_order(void);          /* "ymd", "dmy" or "mdy" */
bool status_24h(void);
#endif
