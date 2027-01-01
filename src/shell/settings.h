/* The Settings column. Each screen lives in its own set_*.c file. */
#ifndef ZRN_XMB_SETTINGS_H
#define ZRN_XMB_SETTINGS_H
#include "ui.h"

#define CAT(id, def) tr("explore_category_sysconf/" id, def)
#define SYS(id, def) tr("sysconf_plugin/" id, def)
#define WAIT_TEXT tr("explore_plugin_full/msg_wait", "Please wait...")

void settings_populate(Level *l);
/* A settings row: wrench icon, title, explanation, current value. */
Item *set_row(Level *l, const char *key, const char *title, const char *info, const char *value,
              void (*activate)(Item *));

void sound_refresh(void);              /* reads volume and sinks */
void sound_step_volume(int delta);     /* adjusts system volume by delta% */
bool sound_volume_active(void);        /* top-center volume pill visible */
void sound_volume_draw(int w, int h, float s);
void sound_populate(Level *l);
bool sound_available(void);
void display_populate(Level *l);
void displays_populate(Level *l); /* the Displays submenu */
void theme_populate(Level *l);
void datetime_populate(Level *l);
void network_refresh(void);
void network_populate(Level *l);
bool bluetooth_available(void);
void bluetooth_open(Item *it);
void system_populate(Level *l);
void power_refresh(void);
bool power_available(void);
void power_populate(Level *l);
void power_tick(void);                 /* once a second from the main timer */

/* Theme state used by the renderer. */
typedef enum { BG_WAVE, BG_PICTURE, BG_CANYON, BG_EARTH } Background;
typedef struct {
    int month;              /* 0 = month of the clock, 1..12 fixed */
    bool own_colour;        /* r, g, b instead of a month */
    float r, g, b;
    Background background;
    char *picture;
    char *canyon_preset;
    char *earth_view;
    bool visualizer_auto;   /* switch to visualizer whenever MPRIS music is playing */
    bool visualizer_auto_earth; /* false = Canyon, true = Earth */
    float overlay_alpha;    /* overlay background opacity over a running app */
} Theme;
extern Theme theme;
void theme_load(void);
#endif
