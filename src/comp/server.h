/* zrn-xmb-comp: shared types. One global compositor, passed around as `s`. */
#ifndef ZRN_XMB_COMP_SERVER_H
#define ZRN_XMB_COMP_SERVER_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <wayland-server-core.h>
#include <wlr/backend.h>
#include <wlr/backend/session.h>
#include <wlr/config.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_layer_shell_v1.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_decoration_v1.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/box.h>
#include <wlr/util/log.h>
#if ZRN_XWAYLAND
#include <wlr/xwayland.h>
#endif

#include "display.h"
#include "outpolicy.h"
#include "tile.h"

#define SHELL_NAMESPACE "zrn-xmb"
#define MAX_KEYS 32

/* What a scene node belongs to. Always the first member of the owner. */
enum owner_kind { OWNER_APP = 1, OWNER_LAYER };

enum media_cmd {
	CMD_VOLUME_UP, CMD_VOLUME_DOWN, CMD_MUTE, CMD_MIC_MUTE,
	CMD_BRIGHTNESS_UP, CMD_BRIGHTNESS_DOWN,
	CMD_PLAY, CMD_NEXT, CMD_PREV,
	CMD_SCREENSHOT_FULL, CMD_SCREENSHOT_REGION,
	CMD_COUNT,
};

struct config {
	char *cmd[CMD_COUNT];
	bool tap, natural_scroll, guide; /* guide = off: Steam users own BTN_MODE */
	bool no_log_screen; /* never lease the internal panel */
	bool start_maximized; /* window_state = maximized */
	int repeat_rate, repeat_delay;
	int cursor_hide_ms;
};

enum cursor_kind { CURSOR_DEFAULT, CURSOR_NAMED, CURSOR_SURFACE, CURSOR_NONE };

struct server {
	struct config conf;
	struct wl_display *display;
	struct wl_event_loop *loop;
	struct wlr_backend *backend;
	struct wlr_session *session; /* NULL when headless or nested */
	struct wlr_renderer *renderer;
	struct wlr_allocator *allocator;
	struct wlr_compositor *compositor;
	bool quitting, test_mode;

	struct wl_listener renderer_lost;
	struct wl_event_source *renderer_timer;
	struct wl_listener session_active;
	struct wl_event_source *sig[3];

		int64_t guide_last_sec; /* last BTN_MODE toggle, CLOCK_MONOTONIC */
	int guide_last_nsec;
	/* Scene, bottom to top. */
	struct wlr_scene *scene;
	struct wlr_scene_rect *alarm; /* shown when the shell keeps dying */
	struct wlr_scene_tree *layers[4]; /* by zwlr_layer_shell_v1_layer */
	struct wlr_scene_tree *apps_tree, *unmanaged_tree;
	struct wlr_scene_tree *drag_tree;

	/* output.c */
	struct wlr_output_layout *layout;
	struct wl_list outputs; /* output.link */
	struct output *focused_output;
	struct out_rules out_rules;
	struct wl_event_source *plan_idle, *plan_timer;
	struct wlr_output_manager_v1 *output_mgr;
	struct wl_listener new_output, layout_change;
	struct wl_listener output_mgr_apply, output_mgr_test, output_power_mode;

	/* app.c */
	struct wl_list apps; /* app.link; mapped apps, most recent first */
	struct wl_list all_apps; /* app.all_link; also those not mapped yet */
	struct app *active, *activated;
	uint32_t next_serial; /* unique per app, for protocol identification */
	struct app *x11_focus; /* override-redirect window that wants keys */
	struct wl_listener new_toplevel, new_decoration, xdg_activate;

	/* layer.c */
	struct layer *focused_layer; /* clicked on-demand layer surface */
	struct wl_listener new_layer;

	/* input.c */
	struct wlr_seat *seat;
	struct wl_list keyboards; /* keyboard.link */
	int pointer_count;
	bool super_tap;      /* Super went down and nothing else happened */
	uint32_t super_time;
	bool cycling;        /* Super+Tab in progress */
	uint32_t eaten[MAX_KEYS]; /* pressed keys that clients must not see */
	int eaten_count;
	struct wl_event_source *repeat_timer;
	int repeat_cmd;
	uint32_t repeat_key;
	struct wl_listener new_input, new_virtual_keyboard, new_virtual_pointer;
	struct wl_listener set_selection, set_primary;
	struct wlr_idle_notifier_v1 *idle_notifier;
	struct wlr_idle_inhibit_manager_v1 *idle_inhibit;
	struct wl_listener new_inhibitor;

	/* pointer.c */
	struct wlr_cursor *cursor;
	struct wlr_xcursor_manager *xcursor;
	enum cursor_kind cursor_kind;
	const char *cursor_name;
	struct wlr_surface *cursor_surface;
	int cursor_hx, cursor_hy;
	bool cursor_idle, menu_shown;
	struct wl_event_source *cursor_timer, *refresh_idle;
	double grab_x, grab_y; /* layout origin of the surface a button is held on */
	struct wlr_relative_pointer_manager_v1 *relative_mgr;
	struct wlr_pointer_constraints_v1 *constraints;
	struct wlr_pointer_constraint_v1 *constraint;
	struct wl_listener constraint_destroy, new_constraint;
	struct wl_listener cursor_motion, cursor_motion_abs, cursor_button;
	struct wl_listener cursor_axis, cursor_frame, cursor_surface_destroy;
	struct wl_listener request_cursor, request_shape;
	struct wl_listener request_drag, start_drag, drag_destroy;

	/* gamepad.c */
	struct udev *udev;
	struct udev_monitor *udev_mon;
	struct wl_event_source *udev_source;
	struct wl_list gamepads; /* gamepad.link */

	/* shell.c */
	const char *shell_cmd;
	pid_t shell_pid;
	int shell_fails;
	int64_t shell_started;
	struct wl_event_source *shell_timer;
	struct wl_global *shell_global;
	char next_output[64]; /* "Start on" from the menu: next mapped app goes here, once */
	struct wl_list shell_resources;
	uint32_t sent_running;
	char *sent_app_id, *sent_title, *sent_output;

	/* xwayland.c */
#if ZRN_XWAYLAND
	struct wlr_xwayland *xwayland;
	struct wl_listener new_xsurface, xwayland_ready;
#endif
};

struct output {
	struct wl_list link;
	struct server *s;
	struct wlr_output *wlr;
	struct wlr_scene_output *scene_output;
	struct wlr_box box, usable; /* layout coordinates */
	bool in_layout; /* in use, though perhaps asleep */
	bool failed;    /* no mode worked */
	bool test_fail; /* test hook: refuse every mode */
	bool wake;      /* switch on once the log screen's lease has ended */
	struct wl_list layers[4]; /* layer.link, newest first */
	struct wl_event_source *retry; /* repaint after a failed commit */
	struct wl_event_source *report; /* what reached the screen, for the log */
	int reports, shown, direct, refused;
	struct wl_listener frame, present, commit, request_state, destroy;
};

enum app_type { APP_XDG, APP_X11 };

struct app {
	enum owner_kind kind; /* OWNER_APP */
	struct server *s;
	enum app_type type;
	struct wl_list link, all_link;
	struct wlr_xdg_toplevel *xdg;
#if ZRN_XWAYLAND
	struct wlr_xwayland_surface *xs;
#endif
	/* tree { backdrop, content, popups } */
	struct wlr_scene_tree *tree, *content, *popups;
	struct wlr_scene_rect *backdrop;
	struct output *output;
	char output_name[64]; /* where it belongs, kept while the output is gone */
	bool mapped;
	uint32_t serial;    /* unique per app, assigned at creation */
	bool unmanaged;     /* override-redirect X11 window; never in s->apps */
	bool fullscreen;    /* else it fills the usable area */
	bool asked_fullscreen;
	bool floating;      /* dialog or fixed-size window: centred */
	bool tiled;         /* gets tile_box from its output's tiling */
	struct wlr_box tile_box; /* layout coords, valid when tiled */
	bool laid_out;      /* app_layout has run at least once */
	bool layout_tiled;  /* tiled state as of the last app_layout */
	struct wlr_box layout_box; /* tile_box as of the last app_layout */
	bool output_is_pinned; /* output was chosen by next_output or a pin */
	bool tile_explicit;  /* user explicitly put it on the primary: tile there */
	double solo_frac;    /* lone tiled app: width share (1 = full) */
	int tile_pos;        /* reading-order slot on its display, -1 = unset */
	struct wlr_xdg_toplevel_decoration_v1 *deco;

	struct wl_listener map, unmap, commit, destroy, new_popup;
	struct wl_listener request_fullscreen, request_maximize, request_minimize;
	struct wl_listener set_title, set_app_id, set_parent;
	struct wl_listener deco_mode, deco_destroy;
	struct wl_listener associate, dissociate, request_configure;
	struct wl_listener request_activate, set_override, set_geometry;
};

struct layer {
	enum owner_kind kind; /* OWNER_LAYER */
	struct server *s;
	struct wl_list link;
	struct output *output;
	struct wlr_layer_surface_v1 *wlr;
	struct wlr_scene_layer_surface_v1 *scene;
	struct wl_listener map, unmap, commit, destroy, new_popup;
};

static inline void listen(struct wl_signal *signal, struct wl_listener *l,
		wl_notify_func_t fn) {
	l->notify = fn;
	wl_signal_add(signal, l);
}

/* Safe on a zeroed, removed or active listener. */
static inline void unlisten(struct wl_listener *l) {
	if (l->link.next) {
		wl_list_remove(&l->link);
		l->link.next = l->link.prev = NULL;
	}
}

struct wlr_idle_inhibitor_v1;

/* input.c, idle */
void server_activity(struct server *s);
void idle_update(struct server *s, struct wlr_idle_inhibitor_v1 *skip);

/* config.c */
void config_load(struct config *c, const char *path);
void config_free(struct config *c);

/* util.c */
int64_t now_ms(void);
pid_t spawn_child(const char *cmd);
void spawn_detached(const char *cmd);
void raise_fd_limit(void);
void child_prepare(void); /* after fork() */

/* output.c */
void output_init(struct server *s);
void output_finish(struct server *s);
struct output *output_target(struct server *s);
struct output *output_at(struct server *s, double x, double y);
void output_reset_render(struct server *s);
void output_plan_soon(struct server *s);
void output_reapply(struct server *s, const char *name);
struct output *output_by_name(struct server *s, const char *name);
bool output_is_primary(struct server *s, struct output *o);

/* app.c */
void app_init(struct server *s);
void app_finish(struct server *s);
struct wlr_surface *app_surface(struct app *a);
const char *app_id(struct app *a);
const char *app_title(struct app *a);
struct app *app_parent(struct app *a);
struct app *app_root(struct app *a);
bool app_create_tree(struct app *a, struct wlr_scene_tree *parent);
void app_mapped(struct app *a);
void app_unmapped(struct app *a);
void app_set_output(struct app *a, struct output *o);
void app_layout(struct app *a);
void app_place(struct app *a);
void app_close(struct app *a);
void app_set_activated(struct app *a, bool activated);

/* tile placement (in app.c, which owns app_layout) */
void tile_relayout(struct server *s);
void tile_shift_app(struct server *s, struct app *a, uint32_t dir);
void tile_move_app(struct server *s, struct app *a, struct output *o);

/* popup.c */
void popup_create(struct wlr_xdg_popup *popup, struct wlr_scene_tree *parent,
	void *owner);

/* layer.c */
void layer_init(struct server *s);
void layer_finish(struct server *s);
void layer_arrange(struct output *o);
void layer_evacuate(struct output *from, struct output *to);

/* focus.c */
void focus_app(struct server *s, struct app *a);
void focus_update(struct server *s);
void focus_cycle(struct server *s);
void focus_cycle_prev(struct server *s);
void focus_cycle_end(struct server *s);

/* input.c */
void input_init(struct server *s);
void input_finish(struct server *s);
void input_enter(struct server *s, struct wlr_surface *surface);
void input_eat_super(struct server *s);

/* pointer.c */
void pointer_init(struct server *s);
void pointer_finish(struct server *s);
void pointer_add(struct server *s, struct wlr_input_device *dev);
void pointer_refresh(struct server *s);
void pointer_update_constraint(struct server *s);
void cursor_apply(struct server *s);

/* gamepad.c */
void gamepad_init(struct server *s);
void gamepad_finish(struct server *s);
void gamepad_scan(struct server *s);
void gamepad_add_fd(struct server *s, int fd, const char *node);

/* shell.c */
void shell_init(struct server *s);
void shell_start(struct server *s);
void shell_reap(struct server *s);
void shell_finish(struct server *s);
void shell_menu_toggle(struct server *s);
void shell_send_state(struct server *s);

/* lease.c */
void lease_init(struct server *s);
void lease_finish(struct server *s);
bool lease_before_plan(struct server *s);
void lease_after_plan(struct server *s);
bool lease_blocks(struct output *o);
void lease_change_vt(struct server *s, unsigned vt);
void lease_session(struct server *s);
void lease_reap(struct server *s);

/* xwayland.c */
void xwayland_init(struct server *s);
void xwayland_finish(struct server *s);
#if ZRN_XWAYLAND
bool xwin_wants_float(struct app *a);
void xwin_configure(struct app *a, int x, int y, int w, int h);
#endif

/* testhooks.c */
void testhooks_init(struct server *s);
void testhooks_finish(struct server *s);
int testhooks_lease(struct output *o);
void testhooks_unlease(void);

#endif
