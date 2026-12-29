#include "gamepad.h"
#include "app.h"
#include "metrics.h"
#include "nowplaying.h"
#include "pages.h"
#include "scene.h"
#include "ui.h"
#include "ui.h"
#include <errno.h>
#include <fcntl.h>
#include <glib-unix.h>
#include <linux/input.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define BITS(n) (((n) + 8 * sizeof(long)) / (8 * sizeof(long)))
#define HAS(a, b) ((a)[(b) / (8 * sizeof(long))] >> ((b) % (8 * sizeof(long))) & 1)

typedef struct {
    char *path;
    int fd;
    unsigned source;
    unsigned short cross, circle, triangle, square;  /* button codes */
    HintStyle hints;

    struct { int mid, half; } axis[2];       /* left stick */
    struct { int mid, half; } raxis[2];      /* right stick X, Y */
    int stick[2], hat[2];                    /* -1, 0, 1 */
    int rstick_x, rstick;                    /* right stick X, Y: -1, 0, 1 */
    bool trig[2];                            /* analog triggers held */
    struct input_id id;
    char phys[64];
    bool dpad[4];
    bool grabbed;
} Pad;

static GPtrArray *pads;
static bool active, want_grab;
static int watch_fd = -1;
static unsigned watch_source, repeat_timer, rrepeat_timer;
static Button held;
static int rheld;

/* ---- movement with auto-repeat ---- */

static gboolean repeat(void *unused)
{
    if (!active || held == B_NONE) {
        repeat_timer = 0;
        return G_SOURCE_REMOVE;
    }
    (void)unused;
    repeat_timer = g_timeout_add(ui_repeat_ms(), repeat, NULL);
    scene_button(held, true);
    return G_SOURCE_REMOVE;
}

static Button direction(void)
{
    for (unsigned i = 0; i < pads->len; i++) {
        const Pad *p = pads->pdata[i];
        /* Left stick, then the right stick as a fallback. */
        int x = p->hat[0] ? p->hat[0] : p->dpad[3] - p->dpad[2] ? p->dpad[3] - p->dpad[2] : p->stick[0];
        int y = p->hat[1] ? p->hat[1] : p->dpad[1] - p->dpad[0] ? p->dpad[1] - p->dpad[0] : p->stick[1];
        if (!x && !y) {
            x = p->rstick_x;
            y = p->rstick;
        }
        if (y) {
            app.hints = p->hints;
            return y < 0 ? B_UP : B_DOWN;
        }
        if (x) {
            app.hints = p->hints;
            return x < 0 ? B_LEFT : B_RIGHT;
        }
    }
    return B_NONE;
}

static void update_direction(void)
{
    Button d = active ? direction() : B_NONE;
    if (d == held)
        return;
    held = d;
    if (repeat_timer)
        g_source_remove(repeat_timer);
    repeat_timer = 0;
    if (d != B_NONE) {
        scene_button(d, false);
        repeat_timer = g_timeout_add((unsigned)M.KEY_DELAY_MS, repeat, NULL);
    }
}

/* ---- one controller ---- */

static void pad_free(void *v)
{
    Pad *p = v;
    if (p->source)
        g_source_remove(p->source);
    close(p->fd);
    g_free(p->path);
    g_free(p);
}

static void set_stick(Pad *p, int a, int value)
{
    if (!p->axis[a].half)
        return;
    float v = (float)(value - p->axis[a].mid) / p->axis[a].half;
    /* Two thresholds, so that a stick near the edge does not flutter. */
    if (v > 0.55f)
        p->stick[a] = 1;
    else if (v < -0.55f)
        p->stick[a] = -1;
    else if (v < 0.35f && v > -0.35f)
        p->stick[a] = 0;
}

static void set_rstick_x(Pad *p, int value)
{
    if (!p->raxis[0].half)
        return;
    float v = (float)(value - p->raxis[0].mid) / p->raxis[0].half;
    int prev = p->rstick_x;
    if (v > 0.55f)
        p->rstick_x = 1;
    else if (v < -0.55f)
        p->rstick_x = -1;
    else if (v < 0.35f && v > -0.35f)
        p->rstick_x = 0;
    if (p->rstick_x != 0 && p->rstick_x != prev && active && !page_open() &&
        !g_strcmp0(ui_category_key(), "cat:music") &&
        !g_strcmp0(ui_selected_key(), "nowplaying")) {
        app.hints = p->hints;
        nowplaying_skip(p->rstick_x);
    }
}

static gboolean rrepeat(void *unused)
{
    (void)unused;
    if (!active || !rheld) {
        rrepeat_timer = 0;
        return G_SOURCE_REMOVE;
    }
    search_move(rheld);
    rrepeat_timer = g_timeout_add(ui_repeat_ms(), rrepeat, NULL);
    return G_SOURCE_REMOVE;
}

static void update_rstick(void)
{
    int dir = 0;
    if (active) {
        for (unsigned i = 0; i < pads->len; i++) {
            const Pad *p = pads->pdata[i];
            if (p->rstick) {
                app.hints = p->hints;
                dir = p->rstick;
                break;
            }
        }
    }
    if (dir == rheld)
        return;
    rheld = dir;
    if (rrepeat_timer)
        g_source_remove(rrepeat_timer);
    rrepeat_timer = 0;
    if (dir) {
        search_move(dir);
        rrepeat_timer = g_timeout_add((unsigned)M.KEY_DELAY_MS, rrepeat, NULL);
    }
}

static void set_rstick(Pad *p, int value)
{
    if (!p->raxis[1].half)
        return;
    float v = (float)(value - p->raxis[1].mid) / p->raxis[1].half;
    if (v > 0.55f)
        p->rstick = 1;
    else if (v < -0.55f)
        p->rstick = -1;
    else if (v < 0.35f && v > -0.35f)
        p->rstick = 0;
    update_rstick();
}

static void pad_event(Pad *p, const struct input_event *e)
{
    if (e->type == EV_ABS) {
        if (e->code == ABS_X || e->code == ABS_Y)
            set_stick(p, e->code == ABS_Y, e->value);

        else if (e->code == ABS_RX)
            set_rstick_x(p, e->value);
        else if (e->code == ABS_RY)
            set_rstick(p, e->value);
        else if (e->code == ABS_HAT0X || e->code == ABS_HAT0Y)
            p->hat[e->code == ABS_HAT0Y] = (e->value > 0) - (e->value < 0);
        else if (e->code == ABS_Z || e->code == ABS_RZ) {
            bool held = e->value > 180;
            int i = e->code == ABS_RZ;
            if (active && held && !p->trig[i])
                scene_button(i ? B_PAGE_DOWN : B_PAGE_UP, false);
            p->trig[i] = held;
        }
        return;
    }
    if (e->type != EV_KEY || e->value == 2)
        return;
    if (e->code >= BTN_DPAD_UP && e->code <= BTN_DPAD_RIGHT)
        p->dpad[e->code - BTN_DPAD_UP] = e->value;
    if (!active || !e->value)
        return;
    app.hints = p->hints;
    if (e->code == p->cross)
        scene_button(B_CROSS, false);
    else if (e->code == p->circle)
        scene_button(B_CIRCLE, false);
    else if (e->code == p->triangle)
        scene_button(B_TRIANGLE, false);
    else if (e->code == p->square)
        scene_button(B_SQUARE, false);
    else if (e->code == BTN_START)
        scene_button(B_START, false);
    else if (e->code == BTN_TL)
        scene_button(B_PAGE_UP, false);
    else if (e->code == BTN_TR)
        scene_button(B_PAGE_DOWN, false);
    else if (e->code == BTN_SELECT)
        scene_button(B_CIRCLE, false);

    else if (e->code == BTN_THUMBR) {
        if (page_wants_text()) {
            search_launch();
            if (app.wake)
                app.wake();
        }
    }
    else if (e->code == BTN_THUMBL) {
        search_toggle();
        if (app.wake)
            app.wake();
    }
    else if (e->code == BTN_MODE && p->grabbed)
        app_menu_toggle(); /* the compositor cannot see a grabbed pad */
}

static gboolean pad_read(int fd, GIOCondition cond, void *v)
{
    (void)cond;
    Pad *p = v;
    struct input_event ev[32];
    ssize_t n;
    while ((n = read(fd, ev, sizeof ev)) > 0) {
        for (unsigned i = 0; i < n / sizeof *ev; i++)
            pad_event(p, &ev[i]);
    }
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
        update_direction();
        return G_SOURCE_CONTINUE;
    }
    p->source = 0; /* unplugged */
    g_ptr_array_remove(pads, p);
    update_direction();
    return G_SOURCE_REMOVE;
}

static void apply_grab(Pad *p)
{
    if (p->grabbed != want_grab && ioctl(p->fd, EVIOCGRAB, want_grab ? (void *)1 : NULL) == 0)
        p->grabbed = want_grab;
}

static void pad_open(const char *name)
{
    if (!g_str_has_prefix(name, "event"))
        return;
    char *path = g_build_filename("/dev/input", name, NULL);
    for (unsigned i = 0; i < pads->len; i++)
        if (!strcmp(((Pad *)pads->pdata[i])->path, path)) {
            g_free(path);
            return;
        }
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    unsigned long keys[BITS(KEY_MAX)] = {0}, abs[BITS(ABS_MAX)] = {0};
    if (fd < 0 || ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) < 0 ||
        ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs) < 0)
        goto no;
    bool pad = HAS(keys, BTN_GAMEPAD), stick = HAS(keys, BTN_TRIGGER) && HAS(abs, ABS_X);
    if (!pad && !stick)
        goto no;
    struct input_id id = {0};
    char phys[64] = "";
    ioctl(fd, EVIOCGID, &id);
    ioctl(fd, EVIOCGPHYS(sizeof(phys)), phys);
    /* One Pad per physical device: several event nodes for one pad
     * would fire every button twice. */
    for (unsigned i = 0; i < pads->len; i++) {
        Pad *q = pads->pdata[i];
        if (q->id.bustype == id.bustype && q->id.vendor == id.vendor &&
            q->id.product == id.product && q->id.version == id.version &&
            (!q->phys[0] || !phys[0] || !strcmp(q->phys, phys)))
            goto no;
    }
    Pad *p = g_new0(Pad, 1);
    p->id = id;
    g_strlcpy(p->phys, phys, sizeof p->phys);
    p->path = path;
    p->fd = fd;
    p->hints = HINT_LETTERS;
    if (!pad) {               /* old DirectInput numbering */
        p->cross = BTN_THUMB, p->circle = BTN_THUMB2, p->triangle = BTN_TOP, p->square = BTN_TRIGGER;
    } else if (id.vendor == 0x054c) {  /* Sony: named by position */
        p->cross = BTN_SOUTH, p->circle = BTN_EAST, p->triangle = BTN_NORTH, p->square = BTN_WEST;
        p->hints = HINT_SONY;
    } else if (id.vendor == 0x28de && !HAS(keys, BTN_A)) {
        /* Steam Controller in Steam Input mode reports position codes;
         * in XInput mode it reports BTN_A/B/X/Y like an Xbox pad. */
        p->cross = BTN_SOUTH, p->circle = BTN_EAST, p->triangle = BTN_NORTH, p->square = BTN_WEST;
        p->hints = HINT_SONY;
    } else if (id.vendor == 0x057e) {  /* Nintendo: A is the right button */
        p->cross = BTN_EAST, p->circle = BTN_SOUTH, p->triangle = BTN_NORTH, p->square = BTN_WEST;
    } else {                  /* Xbox drivers report the letters */
        p->cross = BTN_A, p->circle = BTN_B, p->triangle = BTN_Y, p->square = BTN_X;
    }
    static const int axes[2] = {ABS_X, ABS_Y};
    for (int a = 0; a < 2; a++) {
        struct input_absinfo ai;
        if (HAS(abs, axes[a]) && ioctl(fd, EVIOCGABS(axes[a]), &ai) == 0 && ai.maximum > ai.minimum) {
            p->axis[a].mid = (int)(((long)ai.maximum + ai.minimum) / 2);
            p->axis[a].half = (int)(((long)ai.maximum - ai.minimum) / 2);
        }
    }
    for (int a = 0; a < 2; a++) {
        struct input_absinfo ai;
        int code = a ? ABS_RY : ABS_RX;
        if (HAS(abs, code) && ioctl(fd, EVIOCGABS(code), &ai) == 0 && ai.maximum > ai.minimum) {
            p->raxis[a].mid = (int)(((long)ai.maximum + ai.minimum) / 2);
            p->raxis[a].half = (int)(((long)ai.maximum - ai.minimum) / 2);
        }
    }
    p->source = g_unix_fd_add(fd, G_IO_IN | G_IO_HUP | G_IO_ERR, pad_read, p);
    g_ptr_array_add(pads, p);
    apply_grab(p);
    return;
no:
    if (fd >= 0)
        close(fd);
    g_free(path);
}

/* ---- hotplug ---- */

static gboolean watch_read(int fd, GIOCondition cond, void *v)
{
    (void)cond, (void)v;
    _Alignas(struct inotify_event) char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof buf)) > 0)
        for (char *p = buf; p < buf + n;) {
            struct inotify_event *e = (void *)p;
            /* ATTRIB: udev gives access a moment after the node appears. */
            if (e->len)
                pad_open(e->name);
            p += sizeof *e + e->len;
        }
    return G_SOURCE_CONTINUE;
}

void gamepad_init(void)
{
    pads = g_ptr_array_new_with_free_func(pad_free);
    watch_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watch_fd >= 0 && inotify_add_watch(watch_fd, "/dev/input", IN_CREATE | IN_ATTRIB) >= 0)
        watch_source = g_unix_fd_add(watch_fd, G_IO_IN, watch_read, NULL);
    GDir *d = g_dir_open("/dev/input", 0, NULL);
    const char *n;
    while (d && (n = g_dir_read_name(d)))
        pad_open(n);
    if (d)
        g_dir_close(d);
}

void gamepad_set_active(bool on, bool grab)
{
    bool woke = on && !active;
    active = on;
    want_grab = on && grab;
    if (!pads)
        return;
    for (unsigned i = 0; i < pads->len; i++)
        apply_grab(pads->pdata[i]);
    if (woke) /* a stick still held from the game must be let go first */
        held = direction();
    if (!on) {
        held = B_NONE;
        if (repeat_timer)
            g_source_remove(repeat_timer);
        repeat_timer = 0;
    }
}

void gamepad_shutdown(void)
{
    if (!pads)
        return;
    if (watch_source)
        g_source_remove(watch_source);
    if (watch_fd >= 0)
        close(watch_fd);
    g_ptr_array_free(pads, TRUE);
    pads = NULL;
}
