#include "audio.h"
#include "vis_audio.h"
#include <string.h>

#ifdef __APPLE__
void vis_audio_start(void) {}
void vis_audio_stop(void) {}
void vis_audio_read(float *left, float *right, int count)
{
    memset(left, 0, (size_t)count * sizeof(float));
    memset(right, 0, (size_t)count * sizeof(float));
}
#else
#include <glib.h>
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <stdint.h>
#ifdef HAVE_PULSE
#include <pulse/simple.h>
#endif

#define RING_SIZE 4096

static struct {
    struct pw_thread_loop *loop;
    struct pw_stream *stream;
    GThread *thread;
    GMutex lock;
    GCond cond;
    bool sync_init;
    int stop;       /* atomic */
    int pw_state;   /* atomic: 0 connecting, 1 ok, -1 error */
    float left[RING_SIZE];
    float right[RING_SIZE];
    uint32_t write_pos;
    bool running;
} cap;

static void push_frames(const float *data, uint32_t frames)
{
    uint32_t w = (uint32_t)g_atomic_int_get((int *)&cap.write_pos);
    for (uint32_t i = 0; i < frames; i++) {
        uint32_t idx = (w + i) & (RING_SIZE - 1);
        cap.left[idx] = data[i * 2];
        cap.right[idx] = data[i * 2 + 1];
    }
    g_atomic_int_set((int *)&cap.write_pos, (int)((w + frames) & (RING_SIZE - 1)));
}

static void on_state(void *userdata, enum pw_stream_state old, enum pw_stream_state st, const char *err)
{
    (void)userdata, (void)old, (void)err;
    if (st == PW_STREAM_STATE_STREAMING || st == PW_STREAM_STATE_PAUSED)
        g_atomic_int_set(&cap.pw_state, 1);
    else if (st == PW_STREAM_STATE_ERROR)
        g_atomic_int_set(&cap.pw_state, -1);
}

static void on_process(void *userdata)
{
    (void)userdata;
    struct pw_buffer *b = pw_stream_dequeue_buffer(cap.stream);
    if (!b)
        return;
    struct spa_buffer *buf = b->buffer;
    float *data = buf->datas[0].data;
    if (data && buf->datas[0].chunk->size > 0)
        push_frames(data, buf->datas[0].chunk->size / (2 * sizeof(float)));
    pw_stream_queue_buffer(cap.stream, b);
}

static const struct pw_stream_events stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .state_changed = on_state,
    .process = on_process,
};

static bool try_pipewire(void)
{
    pw_init(NULL, NULL);
    cap.loop = pw_thread_loop_new("zrn-vis-audio", NULL);
    if (!cap.loop)
        return false;
    struct pw_properties *props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_STREAM_CAPTURE_SINK, "true",
        PW_KEY_APP_NAME, "ztXMB Visualizer",
        NULL);
    cap.stream = pw_stream_new_simple(
        pw_thread_loop_get_loop(cap.loop),
        "zrn-vis-capture",
        props,
        &stream_events,
        NULL);
    if (!cap.stream) {
        pw_thread_loop_destroy(cap.loop);
        cap.loop = NULL;
        return false;
    }

    uint8_t buffer[1024];
    struct spa_pod_builder pod = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    struct spa_audio_info_raw info = {
        .format = SPA_AUDIO_FORMAT_F32,
        .rate = 48000,
        .channels = 2,
    };
    const struct spa_pod *params[1] = {spa_format_audio_raw_build(&pod, SPA_PARAM_EnumFormat, &info)};

    if (pw_stream_connect(cap.stream, PW_DIRECTION_INPUT, PW_ID_ANY,
                          PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS,
                          params, 1) < 0 ||
        pw_thread_loop_start(cap.loop) < 0) {
        pw_stream_destroy(cap.stream);
        pw_thread_loop_destroy(cap.loop);
        cap.stream = NULL;
        cap.loop = NULL;
        return false;
    }
    for (int i = 0; i < 20 && !g_atomic_int_get(&cap.stop); i++) {
        int st = g_atomic_int_get(&cap.pw_state);
        if (st == 1)
            return true;
        if (st < 0)
            break;
        g_usleep(20000);
    }
    pw_thread_loop_stop(cap.loop);
    pw_stream_destroy(cap.stream);
    pw_thread_loop_destroy(cap.loop);
    cap.stream = NULL;
    cap.loop = NULL;
    return false;
}

#ifdef HAVE_PULSE
static void run_pulse(void)
{
    static const pa_sample_spec ss = {
        .format = PA_SAMPLE_FLOAT32LE, .rate = 48000, .channels = 2};
    static const pa_buffer_attr attr = {
        .maxlength = (uint32_t)-1,
        .tlength = (uint32_t)-1,
        .prebuf = (uint32_t)-1,
        .minreq = (uint32_t)-1,
        .fragsize = 512 * 2 * sizeof(float),
    };
    int err = 0;
    pa_simple *pa = pa_simple_new(NULL, "ztXMB Visualizer", PA_STREAM_RECORD,
                                  "@DEFAULT_MONITOR@", "zrn-vis-capture",
                                  &ss, NULL, &attr, &err);
    if (!pa)
        return;
    float buf[512 * 2];
    while (!g_atomic_int_get(&cap.stop)) {
        if (pa_simple_read(pa, buf, sizeof buf, &err) < 0)
            break;
        push_frames(buf, 512);
    }
    pa_simple_free(pa);
}
#endif

static void *vis_worker(void *unused)
{
    (void)unused;
#ifdef HAVE_PULSE
    if (audio_is_standalone_pulse()) {
        if (!g_atomic_int_get(&cap.stop))
            run_pulse();
        return NULL;
    }
#endif
    if (try_pipewire()) {
        g_mutex_lock(&cap.lock);
        while (!g_atomic_int_get(&cap.stop))
            g_cond_wait(&cap.cond, &cap.lock);
        g_mutex_unlock(&cap.lock);
        pw_thread_loop_stop(cap.loop);
        pw_stream_destroy(cap.stream);
        pw_thread_loop_destroy(cap.loop);
        cap.stream = NULL;
        cap.loop = NULL;
        return NULL;
    }
#ifdef HAVE_PULSE
    if (!g_atomic_int_get(&cap.stop))
        run_pulse();
#endif
    return NULL;
}

void vis_audio_start(void)
{
    if (cap.running)
        return;
    if (!cap.sync_init) {
        g_mutex_init(&cap.lock);
        g_cond_init(&cap.cond);
        cap.sync_init = true;
    }
    g_atomic_int_set(&cap.stop, 0);
    g_atomic_int_set(&cap.pw_state, 0);
    cap.running = true;
    cap.thread = g_thread_new("zrn-vis-audio", vis_worker, NULL);
}

void vis_audio_stop(void)
{
    if (!cap.running)
        return;
    g_atomic_int_set(&cap.stop, 1);
    g_mutex_lock(&cap.lock);
    g_cond_signal(&cap.cond);
    g_mutex_unlock(&cap.lock);
    if (cap.thread) {
        g_thread_join(cap.thread);
        cap.thread = NULL;
    }
    cap.running = false;
}

void vis_audio_read(float *left, float *right, int count)
{
    if (!cap.running || count <= 0) {
        memset(left, 0, (size_t)count * sizeof(float));
        memset(right, 0, (size_t)count * sizeof(float));
        return;
    }
    uint32_t w = (uint32_t)g_atomic_int_get((int *)&cap.write_pos);
    int start = (int)w - count;
    for (int i = 0; i < count; i++) {
        uint32_t idx = (uint32_t)(start + i) & (RING_SIZE - 1);
        left[i] = cap.left[idx];
        right[i] = cap.right[idx];
    }
}
#endif
