/*
 * Test client driven by commands on stdin; prints every event it gets.
 * See run_tests.py for how it is used. Aborts on bad input: it is a test tool.
 */
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

#include "pointer-constraints-unstable-v1-client-protocol.h"
#include "virtual-keyboard-unstable-v1-client-protocol.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "wlr-screencopy-unstable-v1-client-protocol.h"
#include "wlr-virtual-pointer-unstable-v1-client-protocol.h"
#include "xdg-decoration-unstable-v1-client-protocol.h"
#include "xdg-shell-client-protocol.h"
#include "zrn-xmb-v1-client-protocol.h"

static struct wl_display *dpy;
static struct wl_registry *registry;
static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct wl_seat *seat;
static struct wl_pointer *pointer;
static struct wl_keyboard *keyboard;
static struct xdg_wm_base *wm;
static struct zwlr_layer_shell_v1 *layer_shell;
static struct zwlr_screencopy_manager_v1 *screencopy;
static struct zwp_virtual_keyboard_manager_v1 *vk_mgr;
static struct zwlr_virtual_pointer_manager_v1 *vp_mgr;
static struct zwp_pointer_constraints_v1 *constraints;
static struct zxdg_decoration_manager_v1 *deco_mgr;
static struct zrn_xmb_manager_v1 *zrn;
static struct zwp_virtual_keyboard_v1 *vk;
static struct zwlr_virtual_pointer_v1 *vp;

struct out { struct wl_output *wl; uint32_t global; char name[64]; } outs[16];

struct win {
	char name[32];
	struct wl_surface *surface;
	struct xdg_surface *xdg;
	struct xdg_toplevel *top;
	struct xdg_popup *popup;
	struct zwlr_layer_surface_v1 *layer;
	struct zxdg_toplevel_decoration_v1 *deco;
	int w, h;        /* wanted size, 0 = take what is offered */
	int cw, ch;      /* offered */
	uint32_t color;
	char states[128];
} wins[32];

#define NOP(name, ...) static void name(void *d, __VA_ARGS__) {}

static struct win *by_name(const char *n) {
	for (int i = 0; i < 32; i++) {
		if (wins[i].surface && !strcmp(wins[i].name, n)) {
			return &wins[i];
		}
	}
	fprintf(stderr, "client: no window '%s'\n", n);
	exit(3);
}

static const char *surface_name(struct wl_surface *s) {
	for (int i = 0; i < 32; i++) {
		if (s && wins[i].surface == s) {
			return wins[i].name;
		}
	}
	return "?";
}

static struct wl_buffer *make_buffer(int w, int h, uint32_t fmt, int stride,
		void **data) {
	int fd = memfd_create("buf", MFD_CLOEXEC);
	if (fd < 0 || ftruncate(fd, (off_t)stride * h) < 0) {
		exit(4);
	}
	*data = mmap(NULL, (size_t)stride * h, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, stride * h);
	struct wl_buffer *b = wl_shm_pool_create_buffer(pool, 0, w, h, stride, fmt);
	wl_shm_pool_destroy(pool);
	close(fd);
	return b;
}

static void on_release(void *d, struct wl_buffer *b) { wl_buffer_destroy(b); }
static const struct wl_buffer_listener buffer_l = {on_release};

static void draw(struct win *w) {
	int cw = w->w ? w->w : w->cw ? w->cw : 300;
	int ch = w->h ? w->h : w->ch ? w->ch : 200;
	void *data;
	struct wl_buffer *b = make_buffer(cw, ch, WL_SHM_FORMAT_ARGB8888, cw * 4, &data);
	for (int i = 0; i < cw * ch; i++) {
		((uint32_t *)data)[i] = w->color;
	}
	munmap(data, (size_t)cw * ch * 4);
	wl_buffer_add_listener(b, &buffer_l, NULL);
	wl_surface_attach(w->surface, b, 0, 0);
	wl_surface_damage_buffer(w->surface, 0, 0, cw, ch);
	wl_surface_commit(w->surface);
}

/* --- shells --- */
static void on_ping(void *d, struct xdg_wm_base *b, uint32_t s) { xdg_wm_base_pong(b, s); }
static const struct xdg_wm_base_listener wm_l = {on_ping};

static void on_xdg_configure(void *d, struct xdg_surface *x, uint32_t serial) {
	struct win *w = d;
	xdg_surface_ack_configure(x, serial);
	printf("configure %s %d %d %s\n", w->name, w->cw, w->ch, w->states);
	draw(w);
}
static const struct xdg_surface_listener xdg_l = {on_xdg_configure};

static void on_top_configure(void *d, struct xdg_toplevel *t, int32_t cw,
		int32_t ch, struct wl_array *states) {
	static const char *names[] = {"", "maximized", "fullscreen", "resizing", "activated"};
	struct win *w = d;
	uint32_t *s;
	w->cw = cw;
	w->ch = ch;
	strcpy(w->states, "-");
	wl_array_for_each(s, states) {
		if (*s < 5) {
			strcat(w->states, ",");
			strcat(w->states, names[*s]);
		}
	}
}
static void on_top_close(void *d, struct xdg_toplevel *t) {
	printf("close %s\n", ((struct win *)d)->name);
}
NOP(on_bounds, struct xdg_toplevel *t, int32_t w, int32_t h)
NOP(on_caps, struct xdg_toplevel *t, struct wl_array *a)
static const struct xdg_toplevel_listener top_l = {on_top_configure, on_top_close,
	on_bounds, on_caps};

static void on_popup_configure(void *d, struct xdg_popup *p, int32_t x, int32_t y,
		int32_t pw, int32_t ph) {
	struct win *w = d;
	w->cw = pw;
	w->ch = ph;
	snprintf(w->states, sizeof(w->states), "at %d %d", x, y);
}
static void on_popup_done(void *d, struct xdg_popup *p) {
	printf("popup_done %s\n", ((struct win *)d)->name);
}
NOP(on_repositioned, struct xdg_popup *p, uint32_t t)
static const struct xdg_popup_listener popup_l = {on_popup_configure, on_popup_done,
	on_repositioned};

static void on_layer_configure(void *d, struct zwlr_layer_surface_v1 *l,
		uint32_t serial, uint32_t cw, uint32_t ch) {
	struct win *w = d;
	w->cw = cw;
	w->ch = ch;
	zwlr_layer_surface_v1_ack_configure(l, serial);
	printf("configure %s %u %u layer\n", w->name, cw, ch);
	draw(w);
}
static void on_layer_closed(void *d, struct zwlr_layer_surface_v1 *l) {
	printf("closed %s\n", ((struct win *)d)->name);
}
static const struct zwlr_layer_surface_v1_listener layer_l = {on_layer_configure,
	on_layer_closed};

static void on_deco(void *d, struct zxdg_toplevel_decoration_v1 *t, uint32_t mode) {
	printf("decoration %s %s\n", ((struct win *)d)->name, mode == 2 ? "server" : "client");
}
static const struct zxdg_toplevel_decoration_v1_listener deco_l = {on_deco};

/* --- seat --- */
static void on_keymap(void *d, struct wl_keyboard *k, uint32_t f, int32_t fd, uint32_t s) { close(fd); }
static void on_kenter(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *w,
		struct wl_array *keys) {
	printf("kb_enter %s keys=%zu\n", surface_name(w), keys->size / 4);
}
static void on_kleave(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *w) {
	printf("kb_leave %s\n", surface_name(w));
}
static void on_key(void *d, struct wl_keyboard *k, uint32_t s, uint32_t t, uint32_t key,
		uint32_t st) {
	printf("key %u %u\n", key, st);
}
NOP(on_mods, struct wl_keyboard *k, uint32_t a, uint32_t b, uint32_t c, uint32_t e, uint32_t f)
static void on_rep(void *d, struct wl_keyboard *k, int32_t rate, int32_t delay) {
	printf("repeat %d %d\n", rate, delay);
}
static const struct wl_keyboard_listener kb_l = {on_keymap, on_kenter, on_kleave, on_key,
	on_mods, on_rep};

static void on_penter(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *w,
		wl_fixed_t x, wl_fixed_t y) {
	printf("ptr_enter %s %d %d\n", surface_name(w), wl_fixed_to_int(x), wl_fixed_to_int(y));
}
static void on_pleave(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *w) {
	printf("ptr_leave %s\n", surface_name(w));
}
static void on_pmotion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
	printf("ptr_motion %d %d\n", wl_fixed_to_int(x), wl_fixed_to_int(y));
}
static void on_pbutton(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b,
		uint32_t st) {
	printf("button %u %u\n", b, st);
}
NOP(on_paxis, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v)
NOP(on_pframe, struct wl_pointer *p)
NOP(on_paxis1, struct wl_pointer *p, uint32_t s)
NOP(on_paxis2, struct wl_pointer *p, uint32_t t, uint32_t a)
NOP(on_paxis3, struct wl_pointer *p, uint32_t a, int32_t v)
static const struct wl_pointer_listener ptr_l = {.frame = on_pframe,
	.axis_source = on_paxis1, .axis_stop = on_paxis2, .axis_discrete = on_paxis3,
	.enter = on_penter, .leave = on_pleave,
	.motion = on_pmotion, .button = on_pbutton, .axis = on_paxis};

static void on_caps_seat(void *d, struct wl_seat *s, uint32_t caps) {
	if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
		keyboard = wl_seat_get_keyboard(s);
		wl_keyboard_add_listener(keyboard, &kb_l, NULL);
	}
	if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
		pointer = wl_seat_get_pointer(s);
		wl_pointer_add_listener(pointer, &ptr_l, NULL);
	}
}
NOP(on_seat_name, struct wl_seat *s, const char *n)
static const struct wl_seat_listener seat_l = {on_caps_seat, on_seat_name};

static void on_locked(void *d, struct zwp_locked_pointer_v1 *l) { puts("locked"); }
static void on_unlocked(void *d, struct zwp_locked_pointer_v1 *l) { puts("unlocked"); }
static const struct zwp_locked_pointer_v1_listener lock_l = {on_locked, on_unlocked};

/* --- zrn-xmb --- */
static void on_toggle(void *d, struct zrn_xmb_manager_v1 *m) { puts("menu_toggle"); }
static void on_state(void *d, struct zrn_xmb_manager_v1 *m, uint32_t n, const char *id,
		const char *title, const char *out) {
	(void)m;
	printf("app_state %u '%s' '%.40s' on '%s' %zu\n", n, id, title, out, strlen(title));
}
static void on_app_info(void *d, struct zrn_xmb_manager_v1 *m, uint32_t serial,
		const char *id, const char *title, const char *out) {
	(void)d, (void)m;
	printf("app_info %u '%s' '%.40s' on '%s'\n", serial, id, title, out);
}
NOP(zrn_apps_done, struct zrn_xmb_manager_v1 *m)
NOP(zrn_info, struct zrn_xmb_manager_v1 *m, const char *a, const char *b, const char *cc,
	int32_t dd, int32_t ee, int32_t ff, uint32_t gg, const char *h, uint32_t ii)
NOP(zrn_done, struct zrn_xmb_manager_v1 *m)
static void on_secondary(void *d, struct zrn_xmb_manager_v1 *m, const char *n) {
	(void)d, (void)m; printf("secondary_info %s\n", n);
}
NOP(zrn_secondaries_done, struct zrn_xmb_manager_v1 *m)
static void on_tiles(void *d, struct zrn_xmb_manager_v1 *m) { (void)d, (void)m; puts("tiles_changed"); }
NOP(zrn_primary_info, struct zrn_xmb_manager_v1 *m, const char *n)
NOP(zrn_display_changed, struct zrn_xmb_manager_v1 *m)
/* Order follows the generated header: menu_toggle, app_state,
 * app_info, apps_done, output_info, outputs_done, secondary_info,
 * secondaries_done, tiles_changed, primary_info, display_changed. */
static void on_focus_result(void *d, struct zrn_xmb_manager_v1 *m, uint32_t found) {
	printf("focus_result %u\n", found);
}
static const struct zrn_xmb_manager_v1_listener zrn_l =
	{on_toggle, on_state, on_focus_result, on_app_info, zrn_apps_done, zrn_info, zrn_done,
	 on_secondary, zrn_secondaries_done, on_tiles, zrn_primary_info,
	 zrn_display_changed};

/* --- outputs and registry --- */
NOP(o_geo, struct wl_output *o, int32_t a, int32_t b, int32_t c, int32_t e, int32_t f,
	const char *g, const char *h, int32_t i)
static void o_mode(void *d, struct wl_output *o, uint32_t f, int32_t w, int32_t h, int32_t r) {
	printf("mode %d %d\n", w, h);
}
NOP(o_done, struct wl_output *o)
NOP(o_scale, struct wl_output *o, int32_t s)
static void o_name(void *d, struct wl_output *o, const char *n) {
	struct out *out = d;
	snprintf(out->name, sizeof(out->name), "%s", n);
	printf("output %s\n", n);
}
NOP(o_desc, struct wl_output *o, const char *n)
static const struct wl_output_listener out_l = {o_geo, o_mode, o_done, o_scale, o_name, o_desc};

static void on_global(void *d, struct wl_registry *r, uint32_t id, const char *i, uint32_t v) {
	printf("global %s %u\n", i, v);
#define BIND(var, iface, ver) if (!strcmp(i, iface.name)) { \
	var = wl_registry_bind(r, id, &iface, v < ver ? v : ver); return; }
	BIND(compositor, wl_compositor_interface, 4)
	BIND(shm, wl_shm_interface, 1)
	BIND(wm, xdg_wm_base_interface, 5)
	BIND(layer_shell, zwlr_layer_shell_v1_interface, 4)
	BIND(screencopy, zwlr_screencopy_manager_v1_interface, 1)
	BIND(vk_mgr, zwp_virtual_keyboard_manager_v1_interface, 1)
	BIND(vp_mgr, zwlr_virtual_pointer_manager_v1_interface, 2)
	BIND(constraints, zwp_pointer_constraints_v1_interface, 1)
	BIND(deco_mgr, zxdg_decoration_manager_v1_interface, 1)
	BIND(zrn, zrn_xmb_manager_v1_interface, 3)
	BIND(seat, wl_seat_interface, 5)
	if (!strcmp(i, "wl_output")) {
		for (int n = 0; n < 16; n++) {
			if (!outs[n].wl) {
				outs[n].global = id;
				outs[n].wl = wl_registry_bind(r, id, &wl_output_interface, 4);
				wl_output_add_listener(outs[n].wl, &out_l, &outs[n]);
				break;
			}
		}
	}
}
static void on_global_remove(void *d, struct wl_registry *r, uint32_t id) {
	for (int n = 0; n < 16; n++) {
		if (outs[n].wl && outs[n].global == id) {
			printf("output_gone %s\n", outs[n].name);
			wl_output_destroy(outs[n].wl);
			outs[n].wl = NULL;
		}
	}
}
static const struct wl_registry_listener reg_l = {on_global, on_global_remove};

static struct wl_output *output_named(const char *n) {
	for (int i = 0; i < 16; i++) {
		if (outs[i].wl && !strcmp(outs[i].name, n)) {
			return outs[i].wl;
		}
	}
	return NULL;
}

/* --- screenshot --- */
static struct { struct wl_buffer *buf; void *data; int w, h, stride; uint32_t fmt; int done; } shot;
static void s_buffer(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t fmt, uint32_t w,
		uint32_t h, uint32_t stride) {
	shot.w = w; shot.h = h; shot.stride = stride; shot.fmt = fmt;
	shot.buf = make_buffer(w, h, fmt, stride, &shot.data);
	zwlr_screencopy_frame_v1_copy(f, shot.buf);
}
NOP(s_flags, struct zwlr_screencopy_frame_v1 *f, uint32_t fl)
static void s_ready(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t a, uint32_t b,
		uint32_t c) { shot.done = 1; }
static void s_failed(void *d, struct zwlr_screencopy_frame_v1 *f) { shot.done = -1; }
static const struct zwlr_screencopy_frame_v1_listener shot_l = {.buffer = s_buffer,
	.flags = s_flags, .ready = s_ready, .failed = s_failed};

static void screenshot(const char *path, const char *output, int cursor) {
	struct wl_output *o = output_named(output);
	if (!o) {
		puts("shot failed");
		return;
	}
	memset(&shot, 0, sizeof(shot));
	struct zwlr_screencopy_frame_v1 *f = zwlr_screencopy_manager_v1_capture_output(
		screencopy, cursor, o);
	zwlr_screencopy_frame_v1_add_listener(f, &shot_l, NULL);
	while (!shot.done && wl_display_dispatch(dpy) >= 0) {
	}
	zwlr_screencopy_frame_v1_destroy(f);
	if (shot.done == 1) {
		/* ARGB/XRGB (0, 1) are B,G,R,x in memory; ABGR/XBGR are R,G,B,x. */
		bool bgr = shot.fmt <= 1;
		FILE *out = fopen(path, "wb");
		fprintf(out, "P6\n%d %d\n255\n", shot.w, shot.h);
		for (int y = 0; y < shot.h; y++) {
			unsigned char *p = (unsigned char *)shot.data + y * shot.stride;
			for (int x = 0; x < shot.w; x++, p += 4) {
				unsigned char rgb[3] = {p[bgr ? 2 : 0], p[1], p[bgr ? 0 : 2]};
				fwrite(rgb, 1, 3, out);
			}
		}
		fclose(out);
	}
	if (shot.buf) {
		wl_buffer_destroy(shot.buf);
		munmap(shot.data, (size_t)shot.stride * shot.h);
	}
	printf("shot %s\n", shot.done == 1 ? "ok" : "failed");
}

/* --- virtual input --- */
static struct xkb_context *xctx;
static struct xkb_keymap *xmap;
static struct xkb_state *xstate;

static uint32_t now(void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void need_keyboard(void) {
	if (vk) {
		return;
	}
	xctx = xkb_context_new(0);
	struct xkb_rule_names us = {.layout = "us"};
	xmap = xkb_keymap_new_from_names(xctx, &us, 0);
	xstate = xkb_state_new(xmap);
	char *str = xkb_keymap_get_as_string(xmap, XKB_KEYMAP_FORMAT_TEXT_V1);
	size_t len = strlen(str) + 1;
	int fd = memfd_create("keymap", MFD_CLOEXEC);
	if (write(fd, str, len) != (ssize_t)len) {
		exit(4);
	}
	vk = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(vk_mgr, seat);
	zwp_virtual_keyboard_v1_keymap(vk, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd, len);
	close(fd);
	free(str);
}

static void press(int code, int down) {
	need_keyboard();
	zwp_virtual_keyboard_v1_key(vk, now(), code, down);
	xkb_state_update_key(xstate, code + 8, down ? XKB_KEY_DOWN : XKB_KEY_UP);
	zwp_virtual_keyboard_v1_modifiers(vk,
		xkb_state_serialize_mods(xstate, XKB_STATE_MODS_DEPRESSED),
		xkb_state_serialize_mods(xstate, XKB_STATE_MODS_LATCHED),
		xkb_state_serialize_mods(xstate, XKB_STATE_MODS_LOCKED), 0);
}

static void need_pointer(void) {
	if (!vp) {
		vp = zwlr_virtual_pointer_manager_v1_create_virtual_pointer(vp_mgr, seat);
	}
}

/* --- windows --- */
static struct win *new_win(const char *name, uint32_t color, int w, int h) {
	for (int i = 0; i < 32; i++) {
		if (!wins[i].surface) {
			struct win *n = &wins[i];
			*n = (struct win){.color = color, .w = w, .h = h};
			snprintf(n->name, sizeof(n->name), "%s", name);
			n->surface = wl_compositor_create_surface(compositor);
			return n;
		}
	}
	exit(5);
}

static void destroy_win(struct win *w) {
	if (w->popup) xdg_popup_destroy(w->popup);
	if (w->deco) zxdg_toplevel_decoration_v1_destroy(w->deco);
	if (w->top) xdg_toplevel_destroy(w->top);
	if (w->xdg) xdg_surface_destroy(w->xdg);
	if (w->layer) zwlr_layer_surface_v1_destroy(w->layer);
	wl_surface_destroy(w->surface);
	memset(w, 0, sizeof(*w));
}

static void run(char *line) {
	char c[32] = "", a[256] = "", b[256] = "";
	int v[8] = {0};
	unsigned color = 0;
	sscanf(line, "%31s %255s", c, a);
	if (!strcmp(c, "win")) { /* win NAME COLOR W H FIXED [PARENT] */
		int n = sscanf(line, "%*s %255s %x %d %d %d %255s", a, &color, &v[0], &v[1],
			&v[2], b);
		struct win *w = new_win(a, color, v[0], v[1]);
		w->xdg = xdg_wm_base_get_xdg_surface(wm, w->surface);
		xdg_surface_add_listener(w->xdg, &xdg_l, w);
		w->top = xdg_surface_get_toplevel(w->xdg);
		xdg_toplevel_add_listener(w->top, &top_l, w);
		xdg_toplevel_set_app_id(w->top, a);
		xdg_toplevel_set_title(w->top, a);
		if (v[2]) {
			xdg_toplevel_set_min_size(w->top, v[0], v[1]);
			xdg_toplevel_set_max_size(w->top, v[0], v[1]);
		}
		if (n == 6) {
			xdg_toplevel_set_parent(w->top, by_name(b)->top);
		}
		if (deco_mgr) {
			w->deco = zxdg_decoration_manager_v1_get_toplevel_decoration(deco_mgr,
				w->top);
			zxdg_toplevel_decoration_v1_add_listener(w->deco, &deco_l, w);
		}
		wl_surface_commit(w->surface);
	} else if (!strcmp(c, "popup")) { /* popup NAME PARENT COLOR X Y W H GRAB */
		sscanf(line, "%*s %255s %255s %x %d %d %d %d", a, b, &color, &v[0], &v[1],
			&v[2], &v[3]);
		struct win *p = by_name(b), *w = new_win(a, color, 0, 0);
		struct xdg_positioner *pos = xdg_wm_base_create_positioner(wm);
		xdg_positioner_set_size(pos, v[2], v[3]);
		xdg_positioner_set_anchor_rect(pos, v[0], v[1], 1, 1);
		xdg_positioner_set_anchor(pos, XDG_POSITIONER_ANCHOR_TOP_LEFT);
		xdg_positioner_set_gravity(pos, XDG_POSITIONER_GRAVITY_BOTTOM_RIGHT);
		xdg_positioner_set_constraint_adjustment(pos,
			XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_X |
			XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_Y);
		w->xdg = xdg_wm_base_get_xdg_surface(wm, w->surface);
		xdg_surface_add_listener(w->xdg, &xdg_l, w);
		w->popup = xdg_surface_get_popup(w->xdg, p->xdg, pos);
		if (p->layer) {
			zwlr_layer_surface_v1_get_popup(p->layer, w->popup);
		}
		xdg_popup_add_listener(w->popup, &popup_l, w);
		xdg_popup_grab(w->popup, seat, 0);
		wl_surface_commit(w->surface);
		xdg_positioner_destroy(pos);
	} else if (!strcmp(c, "layer")) { /* layer NAME NS OUTPUT LAYER KB ZONE HEIGHT COLOR */
		char o[64];
		sscanf(line, "%*s %255s %255s %63s %d %d %d %d %x", a, b, o, &v[0], &v[1],
			&v[2], &v[3], &color);
		struct win *w = new_win(a, color, 0, 0);
		w->layer = zwlr_layer_shell_v1_get_layer_surface(layer_shell, w->surface,
			output_named(o), v[0], b);
		zwlr_layer_surface_v1_add_listener(w->layer, &layer_l, w);
		zwlr_layer_surface_v1_set_anchor(w->layer, v[3] ? 13 : 15);
		zwlr_layer_surface_v1_set_size(w->layer, 0, v[3]);
		zwlr_layer_surface_v1_set_exclusive_zone(w->layer, v[2]);
		zwlr_layer_surface_v1_set_keyboard_interactivity(w->layer, v[1]);
		wl_surface_commit(w->surface);
	} else if (!strcmp(c, "lset")) { /* lset NAME LAYER KB */
		sscanf(line, "%*s %*s %d %d", &v[0], &v[1]);
		struct win *w = by_name(a);
		zwlr_layer_surface_v1_set_layer(w->layer, v[0]);
		zwlr_layer_surface_v1_set_keyboard_interactivity(w->layer, v[1]);
		wl_surface_commit(w->surface);
	} else if (!strcmp(c, "destroy")) {
		destroy_win(by_name(a));
	} else if (!strcmp(c, "unmap")) {
		struct win *w = by_name(a);
		wl_surface_attach(w->surface, NULL, 0, 0);
		wl_surface_commit(w->surface);
	} else if (!strcmp(c, "remap")) {
		wl_surface_commit(by_name(a)->surface);
	} else if (!strcmp(c, "title")) {
		xdg_toplevel_set_title(by_name(a)->top, strstr(line, a) + strlen(a) + 1);
	} else if (!strcmp(c, "unfullscreen")) {
		xdg_toplevel_unset_fullscreen(by_name(a)->top);
	} else if (!strcmp(c, "fullscreen")) {
		xdg_toplevel_set_fullscreen(by_name(a)->top, NULL);
	} else if (!strcmp(c, "lock")) {
		zwp_locked_pointer_v1_add_listener(zwp_pointer_constraints_v1_lock_pointer(
			constraints, by_name(a)->surface, pointer, NULL,
			ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_PERSISTENT), &lock_l, NULL);
	} else if (!strcmp(c, "key")) { /* key CODE DOWN */
		sscanf(line, "%*s %d %d", &v[0], &v[1]);
		press(v[0], v[1]);
	} else if (!strcmp(c, "pointer")) {
		need_pointer();
	} else if (!strcmp(c, "rel")) {
		sscanf(line, "%*s %d %d", &v[0], &v[1]);
		need_pointer();
		zwlr_virtual_pointer_v1_motion(vp, now(), wl_fixed_from_int(v[0]),
			wl_fixed_from_int(v[1]));
		zwlr_virtual_pointer_v1_frame(vp);
	} else if (!strcmp(c, "button")) {
		sscanf(line, "%*s %d", &v[0]);
		need_pointer();
		zwlr_virtual_pointer_v1_button(vp, now(), 0x110, v[0]);
		zwlr_virtual_pointer_v1_frame(vp);
	} else if (!strcmp(c, "shot")) { /* shot PATH OUTPUT [WITH_CURSOR] */
		sscanf(line, "%*s %*s %255s %d", b, &v[0]);
		screenshot(a, b, v[0]);
	} else	if (!strcmp(c, "zrn")) {
		if (!strcmp(a, "close_active")) zrn_xmb_manager_v1_close_active(zrn);
		if (!strcmp(a, "focus_app")) zrn_xmb_manager_v1_focus_app(zrn);
		if (!strcmp(a, "quit_session")) zrn_xmb_manager_v1_quit_session(zrn);
		if (!strcmp(a, "get_secondaries")) zrn_xmb_manager_v1_get_secondaries(zrn);
		if (!strcmp(a, "tile_next")) {
			sscanf(line, "%*s %*s %255s", b);
			if (b[0]) zrn_xmb_manager_v1_tile_next(zrn, b);
		}
		if (!strcmp(a, "tile_assign")) {
			char c2[256] = ""; int n = 0;
			sscanf(line, "%*s %*s %255s %255s %d", b, c2, &n);
			if (b[0] && c2[0])
				zrn_xmb_manager_v1_tile_assign(zrn, b, c2, (uint32_t)n);
		}
		if (!strcmp(a, "get_apps")) zrn_xmb_manager_v1_get_apps(zrn);
		if (!strcmp(a, "close_app")) {
			unsigned s = 0;
			sscanf(line, "%*s %*s %u", &s);
			if (s) zrn_xmb_manager_v1_close_app(zrn, s);
		}
		if (!strcmp(a, "tile_move_serial")) {
			unsigned s = 0; char b2[256] = "";
			sscanf(line, "%*s %*s %u %255s", &s, b2);
			if (s && b2[0]) zrn_xmb_manager_v1_tile_move_serial(zrn, s, b2);
		}
		if (!strcmp(a, "tile_resize_serial")) {
			unsigned s = 0, mode = 0;
			sscanf(line, "%*s %*s %u %u", &s, &mode);
			if (s) zrn_xmb_manager_v1_tile_resize_serial(zrn, s, mode);
		}
		if (!strcmp(a, "tile_shift_serial")) {
			unsigned s = 0, dir = 0;
			sscanf(line, "%*s %*s %u %u", &s, &dir);
			if (s) zrn_xmb_manager_v1_tile_shift_serial(zrn, s, dir);
		}
		if (!strcmp(a, "tile_move_active")) {
			sscanf(line, "%*s %*s %255s", b);
			if (b[0]) zrn_xmb_manager_v1_tile_move_active(zrn, b);
		}

	} else if (!strcmp(c, "match")) { /* match WM_CLASS ID, "-" for none */
		sscanf(line, "%*s %*s %255s", b);
		zrn_xmb_manager_v1_focus_matching(zrn, strcmp(a, "-") ? a : "", strcmp(b, "-") ? b : "");
	} else if (!strcmp(c, "sync")) { /* prints the token when all is processed */
		wl_display_roundtrip(dpy);
		wl_display_roundtrip(dpy);
		printf("synced %s\n", a);
	} else {
		fprintf(stderr, "client: bad command '%s'\n", line);
		exit(3);
	}
}

int main(void) {
	setvbuf(stdout, NULL, _IOLBF, 0);
	dpy = wl_display_connect(NULL);
	if (!dpy) {
		fprintf(stderr, "client: cannot connect\n");
		return 2;
	}
	registry = wl_display_get_registry(dpy);
	wl_registry_add_listener(registry, &reg_l, NULL);
	wl_display_roundtrip(dpy);
	xdg_wm_base_add_listener(wm, &wm_l, NULL);
	wl_seat_add_listener(seat, &seat_l, NULL);
	zrn_xmb_manager_v1_add_listener(zrn, &zrn_l, NULL);
	wl_display_roundtrip(dpy);

	static char buf[65536];
	size_t len = 0;
	struct pollfd fds[2] = {{wl_display_get_fd(dpy), POLLIN, 0}, {0, POLLIN, 0}};
	for (;;) {
		while (wl_display_prepare_read(dpy) != 0) {
			wl_display_dispatch_pending(dpy);
		}
		wl_display_flush(dpy);
		poll(fds, 2, -1);
		if (fds[0].revents) {
			if (wl_display_read_events(dpy) < 0) {
				printf("disconnected %d\n", wl_display_get_error(dpy));
				return wl_display_get_error(dpy) == EPROTO ? 6 : 0;
			}
			wl_display_dispatch_pending(dpy);
		} else {
			wl_display_cancel_read(dpy);
		}
		if (fds[1].revents) {
			ssize_t n = read(0, buf + len, sizeof(buf) - len - 1);
			if (n <= 0) {
				return 0; /* leaves everything for the compositor to clean up */
			}
			len += n;
			buf[len] = '\0';
			char *p = buf, *nl;
			while ((nl = strchr(p, '\n'))) {
				*nl = '\0';
				run(p);
				p = nl + 1;
			}
			len -= p - buf;
			memmove(buf, p, len + 1);
		}
	}
}
