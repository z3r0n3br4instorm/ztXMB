/* Native PS3-style fullscreen music player over the live Canyon/Earth visualizer.
 * Uses a headless mpv process controlled via JSON IPC so all audio formats work
 * (MP3, FLAC, WAV, AAC, M4A, OGG, Opus, WMA, AIFF, etc.) with zero extra deps. */
#ifndef ZRN_XMB_MUSICPLAYER_H
#define ZRN_XMB_MUSICPLAYER_H
#include "app.h"
#include "ui.h"
#include <stdbool.h>

void musicplayer_init(void);
void musicplayer_shutdown(void);

/* Launch a track (and optional folder playlist of paths) and enter fullscreen player. */
void musicplayer_play(const char *path, char **playlist, int count, int start_idx);
void musicplayer_stop(void);

/* Whether the fullscreen player view is currently open (hides XMB columns). */
bool musicplayer_open(void);
/* Whether a local track is currently loaded and playing (not paused). */
bool musicplayer_is_playing(void);
/* Whether a local track is currently loaded (playing or paused). */
bool musicplayer_active(void);
/* Whether the player forces Earth or Canyon visualizer while open. */
bool musicplayer_wants_earth(void);
bool musicplayer_wants_canyon(void);

/* Extract/locate cached album art for a local audio track (caller frees). */
char *musicplayer_art_for(const char *track_path);

void musicplayer_tick(void);
void musicplayer_add_items(Level *l);
void musicplayer_skip(int dir); /* dir > 0: Next track, dir < 0: Previous track */
void musicplayer_cycle_repeat(void); /* Off -> Repeat All -> Repeat One */
void musicplayer_volume(int delta); /* e.g. +5 / -5 (0..100%) */
void musicplayer_toggle_cover_mode(void);
void musicplayer_button(int b, bool repeat);
void musicplayer_draw(int w, int h, float s, float alpha);

#endif
