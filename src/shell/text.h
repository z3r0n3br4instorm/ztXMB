/* Text drawn from textures made by Pango on top of FreeType and HarfBuzz, so
 * every script, right-to-left text and font fallback work. */
#ifndef ZRN_XMB_TEXT_H
#define ZRN_XMB_TEXT_H
#include "gfx.h"

typedef enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT } Align;

typedef struct {
    Tex tex, glow;
    float w, h;        /* logical size in pixels */
    float base;        /* baseline below the logical top */
    int pad;           /* texture border around the logical box */
} Text;

void text_init(void);
void text_scale(float s);      /* size of the screen, 1 at 1080 lines */
/* px: em size in real pixels. max_w: ellipsis there (0 = no limit); with
 * lines > 1 it wraps first. */
const Text *text_get(const char *s, float px, float max_w, int lines, Align align);
/* y is the middle of the capitals. Returns the drawn width. */
float text_draw(const char *s, float px, float x, float y, float max_w, Align align, Color c);
/* The same, drawn at another scale (for motion) and with a glow around it. */
float text_draw_ex(const char *s, float px, float scale, float x, float y, float max_w,
                   Align align, Color c, float glow);
/* New Rodin (for format badges like AAC / MP3 / FLAC / WAV). */
const Text *text_get_badge(const char *s, float px);
float text_draw_badge(const char *s, float px, float x, float y, Align align, Color c);
void text_collect(double now); /* once per frame: drop unused textures */
#endif
