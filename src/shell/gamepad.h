/* Game controllers through evdev, found and lost at run time. */
#ifndef ZRN_XMB_GAMEPAD_H
#define ZRN_XMB_GAMEPAD_H
#include <stdbool.h>
void gamepad_init(void);
/* on: buttons move the menu. grab: keep them from the app behind it. */
void gamepad_set_active(bool on, bool grab);
int gamepad_count(void);
void gamepad_shutdown(void);
#endif
