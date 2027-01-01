#include "audio.h"
#include "util.h"
#include <math.h>
#include <string.h>
#ifdef __APPLE__
#include <SDL3/SDL.h>
#else
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#endif

#define RATE 48000
#define VOICES 8
#define RETRY_MS 500
#define TRIES 6           /* about 3 s: PipeWire may start after us */

typedef struct { float *data; int frames; } Clip;   /* interleaved stereo */

static struct {
    bool enabled, muted;
    Clip clips[SND_COUNT];
    Clip clips_090[SND_OK + 1];
    int use_090;                          /* atomic: prefer clips_090 for key/system tones */
    int clips_ready;                      /* atomic: set once by the worker */
    /* Requests from the main thread: one bit per sound, atomic. */
    int requests;
    int boot_stop_ms;                     /* atomic: > 0 fade the chime out */
    int streaming;                        /* atomic */
    int hold;                             /* atomic: no sleep */
    /* Only touched by the thread that plays. */
    struct { int sound, at; const Clip *clip; } voice[VOICES];
    float boot_gain, boot_step;
    int quiet;                            /* frames of silence sent */
#ifdef __APPLE__
    SDL_AudioStream *stream;              /* main thread */
#else
    struct pw_thread_loop *loop;
    struct pw_stream *stream;
    int tries;
#endif
} A;

/* ---- clips (worker thread) -------------------------------------------- */

static uint32_t le(const uint8_t *p, int n)
{
    uint32_t v = 0;
    for (int i = n; i-- > 0;)
        v = v << 8 | p[i];
    return v;
}

static bool load_wav(const char *path, Clip *out)
{
    char *raw = NULL;
    gsize len = 0;
    if (!path || !g_file_get_contents(path, &raw, &len, NULL))
        return false;
    const uint8_t *d = (const uint8_t *)raw, *pcm = NULL;
    uint32_t fmt = 0, ch = 0, rate = 0, bits = 0, bytes = 0;
    if (len > 12 && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WAVE", 4))
        for (gsize o = 12; o + 8 <= len;) {
            uint32_t n = le(d + o + 4, 4);
            const uint8_t *b = d + o + 8;
            gsize room = len - o - 8;
            if (!memcmp(d + o, "fmt ", 4) && n >= 16 && room >= 16) {
                fmt = le(b, 2), ch = le(b + 2, 2), rate = le(b + 4, 4), bits = le(b + 14, 2);
                if (fmt == 0xFFFE && n >= 26 && room >= 26)
                    fmt = le(b + 24, 2);
            } else if (!memcmp(d + o, "data", 4)) {
                pcm = b;
                bytes = MIN(n, room);
            }
            if (n > room)
                break;
            o += 8 + n + (n & 1);
        }
    bool ok = pcm && ch >= 1 && ch <= 8 && rate >= 4000 && rate <= 192000 &&
              ((fmt == 1 && bits == 16) || (fmt == 3 && bits == 32));
    if (ok) {
        int in = bytes / (ch * bits / 8);
        double step = (double)rate / RATE;
        out->frames = in > 1 ? (int)((in - 1) / step) : 0;
        out->data = g_new0(float, (gsize)out->frames * 2 + 2);
        for (int i = 0; i < out->frames; i++) {
            double pos = i * step;
            int k = (int)pos;
            float f = (float)(pos - k);
            for (int c = 0; c < 2; c++) {
                float s[2];
                for (int j = 0; j < 2; j++) {
                    const uint8_t *p = pcm + ((gsize)(k + j) * ch + MIN(c, (int)ch - 1)) * (bits / 8);
                    if (bits == 16) {
                        s[j] = (int16_t)le(p, 2) / 32768.0f;
                    } else {
                        uint32_t u = le(p, 4);
                        memcpy(&s[j], &u, 4);
                    }
                }
                out->data[i * 2 + c] = s[0] + (s[1] - s[0]) * f;
            }
        }
    }
    g_free(raw);
    return ok;
}

/* One soft partial: quick attack, exponential decay. */
static void tone(Clip *c, float at, float freq, float decay, float gain, float pan)
{
    int from = (int)(at * RATE);
    for (int i = from; i < c->frames; i++) {
        float t = (float)(i - from) / RATE;
        float env = (1 - expf(-t * 900)) * expf(-t / decay);
        float s = sinf(2 * (float)M_PI * freq * t) * env * gain;
        c->data[i * 2] += s * (1 - pan);
        c->data[i * 2 + 1] += s * (1 + pan);
    }
}

/* Original sounds, used when there are no assets. */
static void synth(Sound s, Clip *c)
{
    static const float len[SND_COUNT] = {0.06f, 0.08f, 0.35f, 0.25f, 0.2f, 0.2f, 0.5f, 7.0f, 7.0f, 0.01f};
    c->frames = (int)(len[s] * RATE);
    c->data = g_new0(float, (gsize)c->frames * 2 + 2);
    switch (s) {
    case SND_CURSOR: tone(c, 0, 1900, 0.008f, 0.10f, 0); tone(c, 0, 950, 0.012f, 0.06f, 0); break;
    case SND_CATEGORY: tone(c, 0, 1500, 0.012f, 0.10f, 0); tone(c, 0, 750, 0.016f, 0.07f, 0); break;
    case SND_DECIDE: tone(c, 0, 880, 0.05f, 0.09f, 0); tone(c, 0.045f, 1318, 0.09f, 0.09f, 0); break;
    case SND_CANCEL: tone(c, 0, 988, 0.04f, 0.08f, 0); tone(c, 0.04f, 659, 0.07f, 0.08f, 0); break;
    case SND_OPTION: tone(c, 0, 1175, 0.05f, 0.08f, 0); break;
    case SND_OK: tone(c, 0, 988, 0.04f, 0.07f, 0); tone(c, 0.05f, 1318, 0.08f, 0.07f, 0); break;
    case SND_TROPHY: tone(c, 0, 1046, 0.08f, 0.08f, 0); tone(c, 0.08f, 1318, 0.08f, 0.08f, 0); tone(c, 0.16f, 1568, 0.18f, 0.08f, 0); break;
    case SND_BOOT:
    case SND_BOOT_OLD:
    case SND_BOOT_090: {
        /* A slow open chord that blooms and fades. */
        static const float f[] = {146.8f, 220, 293.7f, 440, 554.4f, 659.3f, 880};
        for (int k = 0; k < 7; k++)
            for (int i = (int)((0.8f + k * 0.16f) * RATE); i < c->frames; i++) {
                float t = (float)i / RATE - (0.8f + k * 0.16f);
                float env = (1 - expf(-t * 2.2f)) * expf(-t / 1.7f) * 0.10f / (1 + k * 0.25f);
                float w = 2 * (float)M_PI * f[k] * t;
                c->data[i * 2] += env * (sinf(w) + 0.25f * sinf(w * 2.003f));
                c->data[i * 2 + 1] += env * (sinf(w * 1.0015f) + 0.25f * sinf(w * 1.997f));
            }
        break;
    }
    default: break;
    }
    int tail = MIN(c->frames, RATE / 100); /* no click at the end */
    for (int i = 0; i < tail; i++) {
        c->data[(c->frames - 1 - i) * 2] *= (float)i / tail;
        c->data[(c->frames - 1 - i) * 2 + 1] *= (float)i / tail;
    }
}

/* Long sounds: they fade when skipped and are not key tones. */
static bool chime(int s) { return s >= SND_BOOT && s < SND_COUNT; }

static char *theme_090_sound(const char *file)
{
    char *paths[] = {
        g_build_filename(g_get_user_data_dir(), "zrn-xmb", "themes", "0.90-hybrid", "assets", "sounds", file, NULL),
        g_build_filename(g_get_user_data_dir(), "zrn-xmb", "themes", "0.90-classic", "assets", "sounds", file, NULL),
        g_build_filename("/usr/share/zrn-xmb/assets/themes/0.90-hybrid/assets/sounds", file, NULL),
        g_build_filename("/usr/share/zrn-xmb/assets/themes/0.90-classic/assets/sounds", file, NULL),
    };
    char *hit = NULL;
    for (unsigned k = 0; k < G_N_ELEMENTS(paths); k++) {
        if (!hit && g_file_test(paths[k], G_FILE_TEST_EXISTS))
            hit = g_strdup(paths[k]);
        g_free(paths[k]);
    }
    return hit;
}

static void clips_work(void *unused)
{
    (void)unused;
    static const char *const role[SND_COUNT] = {"sound.cursor", "sound.cursor", "sound.decide",
                                                "sound.cancel", "sound.option", "sound.system_ok",
                                                "sound.trophy", "sound.boot",
                                                "sound.boot_old", "sound.boot", "sound.gameboot"};
    static const char *const key_file[SND_OK + 1] = {
        [SND_CURSOR] = "system_plugin.snd_cursor.wav",
        [SND_CATEGORY] = "system_plugin.snd_cursor.wav",
        [SND_DECIDE] = "system_plugin.snd_decide.wav",
        [SND_CANCEL] = "system_plugin.snd_cancel.wav",
        [SND_OPTION] = "system_plugin.snd_option.wav",
        [SND_OK] = "system_plugin.snd_system_ok.wav",
    };
    const char *env_assets = g_getenv("ZRN_XMB_ASSETS");
    for (int i = 0; i < SND_COUNT; i++) {
        char *p = NULL;
        if (i <= SND_OK) {
            /* Always keep retail 4.92 key tones available even when a 0.90 theme overlay is active. */
            char *retail = g_build_filename("/usr/share/zrn-xmb/assets/sounds", key_file[i], NULL);
            if ((!env_assets || !*env_assets) && g_file_test(retail, G_FILE_TEST_EXISTS))
                p = retail;
            else {
                g_free(retail);
                p = asset_role(role[i]);
            }
            char *p090 = theme_090_sound(key_file[i]);
            load_wav(p090, &A.clips_090[i]);
            g_free(p090);
        } else if (i == SND_BOOT) {
            /* Always keep retail 4.92 chime available even when a 0.90 theme overlay is active. */
            const char *retail = "/usr/share/zrn-xmb/assets/sounds/boot.wav";
            p = g_file_test(retail, G_FILE_TEST_EXISTS) ? g_strdup(retail) : asset_role(role[i]);
        } else if (i == SND_BOOT_OLD) {
            const char *old = "/usr/share/zrn-xmb/assets/sounds/boot_old.wav";
            p = g_file_test(old, G_FILE_TEST_EXISTS) ? g_strdup(old) : asset_role(role[i]);
        } else if (i == SND_BOOT_090) {
            p = theme_090_sound("boot.wav");
            if (!p)
                p = asset_role("sound.boot");
        } else {
            p = asset_role(role[i]);
        }
        if (!load_wav(p, &A.clips[i]))
            synth(i, &A.clips[i]);
        g_free(p);
    }
    g_atomic_int_set(&A.clips_ready, 1);
}

static void clips_done(void *unused) { (void)unused; }

/* ---- the thread that plays --------------------------------------------- */

/* n frames of what is to be heard; false: silence. */
static bool mix(float *out, int n)
{
    memset(out, 0, n * 2 * sizeof(float));
    int req = g_atomic_int_and((guint *)&A.requests, 0);
    bool use_090 = g_atomic_int_get(&A.use_090) != 0;
    for (int s = 0; s < SND_COUNT; s++) {
        if (!(req >> s & 1))
            continue;
        const Clip *clip = (s <= SND_OK && use_090 && A.clips_090[s].data)
                               ? &A.clips_090[s]
                               : &A.clips[s];
        if (!clip->data)
            continue;
        int slot = 0;
        for (int v = 0; v < VOICES; v++) {
            if (A.voice[v].sound < 0) {
                slot = v;
                break;
            }
            if (A.voice[v].at > A.voice[slot].at && !chime(A.voice[v].sound))
                slot = v;
        }
        A.voice[slot].sound = s;
        A.voice[slot].clip = clip;
        A.voice[slot].at = 0;
        if (chime(s))
            A.boot_gain = 1, A.boot_step = 0;
    }
    int stop = g_atomic_int_and((guint *)&A.boot_stop_ms, 0);
    if (stop > 0)
        A.boot_step = 1000.0f / (stop * (float)RATE);
    bool any = false;
    for (int v = 0; v < VOICES; v++) {
        int s = A.voice[v].sound;
        if (s < 0)
            continue;
        const Clip *c = A.voice[v].clip;
        if (!c || !c->data) {
            A.voice[v].sound = -1;
            continue;
        }
        any = true;
        int m = MIN(n, c->frames - A.voice[v].at);
        const float *in = c->data + A.voice[v].at * 2;
        for (int i = 0; i < m; i++) {
            float g = 1;
            if (chime(s)) {
                A.boot_gain = MAX(0, A.boot_gain - A.boot_step);
                g = A.boot_gain;
            }
            out[i * 2] += in[i * 2] * g;
            out[i * 2 + 1] += in[i * 2 + 1] * g;
        }
        A.voice[v].at += m;
        if (A.voice[v].at >= c->frames || (chime(s) && A.boot_gain <= 0))
            A.voice[v].sound = -1;
    }
    return any;
}

#ifndef __APPLE__
/* ---- PipeWire thread -------------------------------------------------- */

static void on_process(void *unused)
{
    (void)unused;
    struct pw_buffer *b = pw_stream_dequeue_buffer(A.stream);
    if (!b)
        return;
    struct spa_data *d = &b->buffer->datas[0];
    float *out = d->data;
    if (!out) {
        pw_stream_queue_buffer(A.stream, b);
        return;
    }
    int n = d->maxsize / (2 * sizeof(float));
    if (b->requested)
        n = MIN(n, (int)b->requested);
    bool any = mix(out, n);
    d->chunk->offset = 0;
    d->chunk->stride = 2 * sizeof(float);
    d->chunk->size = n * 2 * sizeof(float);
    pw_stream_queue_buffer(A.stream, b);
    /* After two silent seconds let the sound card sleep. */
    A.quiet = any ? 0 : A.quiet + n;
    if (A.quiet > 2 * RATE && !g_atomic_int_get(&A.hold))
        pw_stream_set_active(A.stream, false);
}

static void on_state(void *unused, enum pw_stream_state old, enum pw_stream_state st, const char *err)
{
    (void)unused, (void)old, (void)err;
    g_atomic_int_set(&A.streaming, st == PW_STREAM_STATE_STREAMING || st == PW_STREAM_STATE_PAUSED);
}

static const struct pw_stream_events events = {
    PW_VERSION_STREAM_EVENTS, .state_changed = on_state, .process = on_process};

static bool try_connect(void)
{
    if (A.stream)
        pw_stream_destroy(A.stream);
    A.stream = pw_stream_new_simple(pw_thread_loop_get_loop(A.loop), "zrn-xmb-shell",
        pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback",
                          PW_KEY_MEDIA_ROLE, "Game", PW_KEY_APP_NAME, "XMB", PW_KEY_NODE_LATENCY,
                          "512/48000", NULL), &events, NULL);
    if (!A.stream)
        return false;
    uint8_t buf[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof buf);
    struct spa_audio_info_raw info = SPA_AUDIO_INFO_RAW_INIT(
        .format = SPA_AUDIO_FORMAT_F32, .channels = 2, .rate = RATE,
        .position = {SPA_AUDIO_CHANNEL_FL, SPA_AUDIO_CHANNEL_FR});
    const struct spa_pod *params[] = {spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat, &info)};
    A.quiet = 0;
    return pw_stream_connect(A.stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                             PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS, params, 1) == 0;
}

/* Connecting may block for a moment, so it has a thread of its own. */
static void *connect_thread(void *unused)
{
    (void)unused;
    pw_init(NULL, NULL);
    A.loop = pw_thread_loop_new("zrn-xmb-audio", NULL);
    if (!A.loop || pw_thread_loop_start(A.loop) < 0)
        return NULL;
    for (A.tries = 0; A.tries < TRIES; A.tries++) {
        pw_thread_loop_lock(A.loop);
        bool ok = try_connect();
        pw_thread_loop_unlock(A.loop);
        for (int i = 0; ok && i < 10 && !g_atomic_int_get(&A.streaming); i++)
            g_usleep(RETRY_MS * 100);
        if (g_atomic_int_get(&A.streaming))
            return NULL;
        if (!ok)
            g_usleep(RETRY_MS * 1000);
    }
    return NULL;
}

static int wake(struct spa_loop *l, bool async, uint32_t seq, const void *data, size_t size, void *u)
{
    (void)l, (void)async, (void)seq, (void)data, (void)size, (void)u;
    A.quiet = 0;
    if (A.stream)
        pw_stream_set_active(A.stream, true);
    return 0;
}
#endif

/* ---- main thread ------------------------------------------------------ */

#ifdef __APPLE__
#define SLEEP_S 20 /* an open device keeps the Mac awake */

static void SDLCALL feed(void *unused, SDL_AudioStream *s, int need, int total)
{
    (void)unused, (void)total;
    float buf[2 * 512];
    for (int n = need / (int)(2 * sizeof(float)); n > 0; n -= 512) {
        int k = MIN(n, 512);
        bool any = mix(buf, k);
        g_atomic_int_set(&A.quiet, any ? 0 : MIN(A.quiet + k, SLEEP_S * RATE));
        SDL_PutAudioStreamData(s, buf, k * 2 * sizeof(float));
    }
}

static gboolean may_sleep(void *unused)
{
    (void)unused;
    if (A.stream && g_atomic_int_get(&A.quiet) >= SLEEP_S * RATE && !g_atomic_int_get(&A.hold)) {
        SDL_DestroyAudioStream(A.stream);
        A.stream = NULL;
    }
    return G_SOURCE_CONTINUE;
}

static void sound_open(void)
{
    if (A.stream)
        return;
    const SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, RATE};
    g_atomic_int_set(&A.quiet, 0);
    A.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
    if (A.stream)
        SDL_ResumeAudioStreamDevice(A.stream);
    else
        g_printerr("no sound: %s\n", SDL_GetError());
}
#endif

void audio_init(bool enabled)
{
    A.enabled = enabled;
    g_atomic_int_set(&A.use_090, xmb_theme_is_090() ? 1 : 0);
    for (int i = 0; i < VOICES; i++)
        A.voice[i].sound = -1;
    if (!enabled)
        return;
    job_run(clips_work, clips_done, NULL);
#ifdef __APPLE__
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        g_printerr("no sound: %s\n", SDL_GetError());
        return;
    }
    sound_open();
    g_atomic_int_set(&A.streaming, A.stream != NULL);
    g_timeout_add_seconds(5, may_sleep, NULL);
#else
    g_thread_unref(g_thread_new("audio-connect", connect_thread, NULL));
#endif
}

void audio_set_muted(bool muted) { A.muted = muted; }
void audio_set_key_mode(int mode)
{
    A.muted = (mode == 0);
    bool want_090 = mode == 3 ? true : mode == 2 ? false : xmb_theme_is_090();
    g_atomic_int_set(&A.use_090, want_090 ? 1 : 0);
}
bool audio_ready(void) { return g_atomic_int_get(&A.streaming) && g_atomic_int_get(&A.clips_ready); }

void audio_play(Sound s)
{
    if (!A.enabled || (A.muted && !chime(s)) || !audio_ready())
        return;
    g_atomic_int_or((guint *)&A.requests, 1u << s);
#ifdef __APPLE__
    g_atomic_int_set(&A.quiet, 0);
    sound_open();
#else
    pw_loop_invoke(pw_thread_loop_get_loop(A.loop), wake, 0, NULL, 0, false, NULL);
#endif
}

void audio_hold(bool on) { g_atomic_int_set(&A.hold, on); }

void audio_boot_stop(float fade_s)
{
    if (A.enabled)
        g_atomic_int_set(&A.boot_stop_ms, MAX(1, (int)(fade_s * 1000)));
}

void audio_shutdown(void)
{
#ifdef __APPLE__
    if (A.stream)
        SDL_DestroyAudioStream(A.stream);
    A.stream = NULL;
#else
    if (A.loop && g_atomic_int_get(&A.streaming)) {
        pw_thread_loop_stop(A.loop);
        pw_stream_destroy(A.stream);
        pw_thread_loop_destroy(A.loop);
    }
#endif
}
