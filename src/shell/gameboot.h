/* The sequence shown when a game starts: background out, logo, sparks. */
#ifndef ZRN_XMB_GAMEBOOT_H
#define ZRN_XMB_GAMEBOOT_H
#include <stdbool.h>

/* Starts the game while the sequence runs. Without the logo: at once. */
void gameboot_start(const char *const *argv, const char *name);
void gameboot_step(void);
void gameboot_stop(void);          /* back to the menu, or the game is up */
bool gameboot_running(void);       /* it has the screen instead of the menu */
bool gameboot_locked(void);        /* input is ignored */
void gameboot_presets(const char *presets[2], float weights[2]); /* for WaveLook.start_* */
void gameboot_draw(int w, int h);
#endif
