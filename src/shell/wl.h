/* The Wayland side: outputs, layer surfaces, input, frame callbacks. */
#ifndef ZRN_XMB_WL_H
#define ZRN_XMB_WL_H
#include <stdbool.h>
#include <glib.h>
int wl_run(bool boot);

/* ---- display settings (zrn-xmb-comp only) ----
 * One display as reported by the compositor. `modes` is the raw
 * "WxH@REFRESH[,preferred]..." list, as sent on the wire. */
typedef struct {
    char *name, *make, *model, *modes;
    int w, h, refresh; /* current mode */
    int rotation;      /* degrees clockwise */
    bool primary;
} DisplayInfo;
typedef void (*DisplayDone)(GPtrArray *infos, void *user);
bool display_available(void);
/* Asynchronous: done runs once, from the Wayland event loop. */
void display_query(DisplayDone done, void *user);
/* primary: 1 set, 2 clear, 0 leave. mode: "auto", "keep" or "WxH@Hz".
 * rotation: -1 keep, else 0/90/180/270. */
void display_set(const char *name, const char *mode, int rotation, int primary);
void displays_changed(void); /* the compositor applied a change */

/* ---- open apps ---- */
typedef struct { uint32_t serial; char *id, *title, *output; } AppEntry;
GPtrArray *app_list(void); /* last get_apps answer; refreshed on state changes */
void close_app_serial(uint32_t serial);
void close_all_serials(const char *arg, int n); /* comma-separated serials */
void tile_move_serial(uint32_t serial, const char *name);
void tile_resize_serial(uint32_t serial, int mode);
void tile_shift_serial(uint32_t serial, int dir); /* 0 up, 1 down, 2 left, 3 right */

/* ---- tiling: secondary displays only ---- */
/* Names of the in-layout displays that are not the primary. Empty
 * until the compositor has answered; the first call asks for them. */
GPtrArray *tile_secondaries(void);
void tile_next(const char *name); /* the next app started goes here */
/* Pin (assign=1) or unpin (assign=2) an app id to a display. */
void tile_assign(const char *name, const char *app_id, int assign);
void tile_move_active(const char *name);
const char *tile_primary(void);   /* cached primary connector name */
void tile_resize_active(int mode); /* 0 full, 1 half, 2 two-thirds, 3 third */
#endif
