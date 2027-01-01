/* Menu sounds and the chimes through PipeWire. Everything here
 * returns at once; the sound server is only touched from its own thread. */
#ifndef ZRN_XMB_AUDIO_H
#define ZRN_XMB_AUDIO_H
#include <stdbool.h>

typedef enum { SND_CURSOR, SND_CATEGORY, SND_DECIDE, SND_CANCEL, SND_OPTION, SND_OK, SND_TROPHY, SND_BOOT, SND_BOOT_OLD, SND_BOOT_090, SND_GAMEBOOT, SND_COUNT } Sound;

void audio_init(bool enabled);   /* false: never connects (tests) */
void audio_set_muted(bool muted);
void audio_set_key_mode(int mode); /* 0 = off, 1 = theme default, 2 = 4.92, 3 = 0.90 */
void audio_play(Sound s);
bool audio_ready(void);          /* the server has accepted the stream */
void audio_hold(bool on);        /* keep the sound card awake with silence */
void audio_boot_stop(float fade_s);
void audio_shutdown(void);
#endif
