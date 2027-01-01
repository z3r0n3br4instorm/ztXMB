/* PS3-style quick Power / Quit overlay (long-press PS / Guide button
 * while the XMB overlay has controller grab). */
#ifndef ZRN_XMB_IMPOSE_H
#define ZRN_XMB_IMPOSE_H
#include "ui.h"
#include <stdbool.h>

void impose_open(void);
void impose_close(void);
bool impose_active(void);       /* visible or fading out */
bool impose_button(Button b);   /* returns true if input was consumed */
void impose_draw(int w, int h, float s);

#endif
