/* The start-up sequence: chime, logo, hand-over to the menu. */
#ifndef ZRN_XMB_BOOT_H
#define ZRN_XMB_BOOT_H
#include <stdbool.h>
void boot_init(bool play);     /* false: straight to a short fade-in */
/* The background can be drawn. Until then all stays black and no time passes. */
void boot_ready(void);
void boot_drawn(void);         /* it was, once: the first time takes longer */
/* The menu is on this display from now on: its connector, or NULL. Before the
 * sequence has begun, the wait for the display starts again. */
void boot_display(const char *name);
int boot_delay(void);          /* seconds of black before the sequence */
void boot_step(void);
bool boot_started(void);       /* true once wait is over and start-up began */
bool boot_locked(void);        /* the menu is not shown yet: no input */
void boot_skip(void);
float boot_background(void);   /* 0 black .. 1 normal background */
/* The ribbon's preset blend for the active start-up sequence: two sequential
 * layer entries laid over the clock preset (each lerps toward its target).
 * Returns false when not booting. */
bool boot_presets(const char *presets[2], float weights[2]);
float boot_menu(void);         /* opacity of the menu */
void boot_draw(int w, int h);  /* the logo layers */
/* True once per login session (marker file in XDG_RUNTIME_DIR). */
bool boot_first_time(void);
#endif
