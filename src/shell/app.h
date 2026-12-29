/* Shared state of the shell. The UI knows nothing about Wayland: it draws
 * into the current framebuffer, so the offscreen mode uses the same code. */
#ifndef ZRN_XMB_APP_H
#define ZRN_XMB_APP_H

#include <glib.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

typedef enum {
    B_NONE, B_UP, B_DOWN, B_LEFT, B_RIGHT,
    B_CROSS, B_CIRCLE, B_TRIANGLE, B_PAGE_UP, B_PAGE_DOWN,
    B_SQUARE, B_START, /* text entry; square also does Item.square */
    B_SPACE            /* the space bar: Item.square, else like cross */
} Button;

typedef enum {
    MODE_HOME,    /* no app is open: opaque background, menu shown */
    MODE_HIDDEN,  /* an app is in front: nothing is drawn */
    MODE_OVERLAY  /* menu summoned over an app */
} Mode;

typedef enum { HINT_KEYS, HINT_SONY, HINT_LETTERS } HintStyle;

typedef struct {
    double now;          /* seconds, monotonic; virtual when offscreen */
    bool offscreen;
    bool dry_run;        /* never run a command that changes anything */
    bool run_tools;      /* ... but zrn-drives, zrn-games and zrn-files do run: tests with stand-ins */
    int64_t time_offset; /* --time: seconds added to the wall clock */

    Mode mode;
    bool have_manager;   /* zrn_xmb_manager_v1 is there */
    unsigned running;    /* open apps, from app_state */
    char *app_title, *app_id;
    char *active_output;    /* connector of the active app, or "" */
    HintStyle hints;
    bool quit;

    /* Set by the platform (Wayland or offscreen); any may be NULL. */
    void (*on_mode)(Mode mode);
    void (*wake)(void);          /* something has to be drawn */
    void (*close_active)(void);
    bool (*return_to_app)(void); /* where the menu is a program beside the others */
    bool (*quit_session)(void);
    /* Asks compositor to focus an already-running app; calls cb(found) on reply.
     * Returns false if not supported (caller should launch directly). */
    bool (*focus_matching)(const char *wm_class, const char *id, void (*cb)(bool found, void *user), void *user);
} App;

extern App app;

time_t app_walltime(void);
void app_set_mode(Mode mode);
void app_menu_toggle(void);
void app_state_changed(unsigned running, const char *id, const char *title, const char *output);

#endif
