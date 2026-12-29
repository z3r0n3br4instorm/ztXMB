/* X11 windows through Xwayland, which starts when the first X client does. */
#include <stdlib.h>

#include "server.h"

#if ZRN_XWAYLAND
#include <wlr/xcursor.h>
#include <xcb/xcb_icccm.h>

bool xwin_wants_float(struct app *a) {
	static const enum wlr_xwayland_net_wm_window_type types[] = {
		WLR_XWAYLAND_NET_WM_WINDOW_TYPE_DIALOG,
		WLR_XWAYLAND_NET_WM_WINDOW_TYPE_SPLASH,
		WLR_XWAYLAND_NET_WM_WINDOW_TYPE_UTILITY,
		WLR_XWAYLAND_NET_WM_WINDOW_TYPE_TOOLBAR,
	};
	struct wlr_xwayland_surface *xs = a->xs;
	if (xs->parent || xs->modal) {
		return true;
	}
	for (size_t i = 0; i < sizeof(types) / sizeof(*types); i++) {
		if (wlr_xwayland_surface_has_window_type(xs, types[i])) {
			return true;
		}
	}
	const xcb_size_hints_t *h = xs->size_hints;
	return h && (h->flags & XCB_ICCCM_SIZE_HINT_P_MIN_SIZE) &&
		(h->flags & XCB_ICCCM_SIZE_HINT_P_MAX_SIZE) && h->min_width > 0 &&
		h->min_height > 0 && h->min_width == h->max_width &&
		h->min_height == h->max_height;
}

void xwin_configure(struct app *a, int x, int y, int w, int h) {
	struct wlr_xwayland_surface *xs = a->xs;
	if (w > 0 && h > 0 && (xs->x != x || xs->y != y || xs->width != w ||
			xs->height != h)) {
		wlr_xwayland_surface_configure(xs, x, y, w, h);
	}
}

/* --- while the window has a surface -------------------------------------- */

static void unmanaged_map(struct app *a) {
	struct server *s = a->s;
	a->mapped = true;
	wlr_scene_node_set_position(&a->tree->node, a->xs->x, a->xs->y);
	wlr_scene_node_raise_to_top(&a->tree->node);
	if (wlr_xwayland_surface_override_redirect_wants_focus(a->xs) &&
			wlr_xwayland_surface_icccm_input_model(a->xs) !=
			WLR_ICCCM_INPUT_MODEL_NONE) {
		s->x11_focus = a;
	}
	focus_update(s);
}

static void on_map(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, map);
	struct server *s = a->s;
	a->unmanaged = a->xs->override_redirect;
	if (!app_create_tree(a, a->unmanaged ? s->unmanaged_tree : s->apps_tree)) {
		return;
	}
	if (a->unmanaged) {
		unmanaged_map(a);
		return;
	}
	a->output = NULL; /* choose now */
	a->asked_fullscreen = a->xs->fullscreen;
	a->fullscreen = a->asked_fullscreen || !s->conf.start_maximized;
	app_mapped(a);
}

static void on_unmap(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, unmap);
	struct server *s = a->s;
	if (!a->mapped) {
		return;
	}
	if (s->x11_focus == a) {
		s->x11_focus = NULL;
	}
	if (a->unmanaged) {
		a->mapped = false;
		focus_update(s);
	} else {
		app_unmapped(a);
	}
	a->output = NULL;
	wlr_scene_node_destroy(&a->tree->node);
	a->tree = NULL;
}

static void on_commit(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, commit);
	if (a->mapped) {
		app_place(a);
	}
}

static void on_associate(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, associate);
	listen(&a->xs->surface->events.map, &a->map, on_map);
	listen(&a->xs->surface->events.unmap, &a->unmap, on_unmap);
	listen(&a->xs->surface->events.commit, &a->commit, on_commit);
}

static void on_dissociate(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, dissociate);
	unlisten(&a->map);
	unlisten(&a->unmap);
	unlisten(&a->commit);
}

/* --- requests ------------------------------------------------------------- */

static void on_request_configure(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_configure);
	struct wlr_xwayland_surface_configure_event *e = data;
	if (!a->mapped || a->unmanaged) {
		wlr_xwayland_surface_configure(a->xs, e->x, e->y, e->width, e->height);
	} else if (a->floating) {
		/* Its size, our position. */
		wlr_xwayland_surface_configure(a->xs, a->xs->x, a->xs->y, e->width,
			e->height);
		app_place(a);
	} else {
		/* No change, but ICCCM wants an answer. */
		wlr_xwayland_surface_configure(a->xs, a->xs->x, a->xs->y,
			a->xs->width, a->xs->height);
	}
}

static void on_set_geometry(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_geometry);
	if (a->mapped && a->unmanaged) {
		wlr_scene_node_set_position(&a->tree->node, a->xs->x, a->xs->y);
	}
}

static void on_request_fullscreen(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_fullscreen);
	a->fullscreen = a->asked_fullscreen = a->xs->fullscreen;
	if (a->mapped) {
		app_layout(a);
	}
}

static void on_request_minimize(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_minimize);
	wlr_xwayland_surface_set_minimized(a->xs, false);
}

static void on_request_activate(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_activate);
	if (a->mapped && !a->unmanaged) {
		focus_app(a->s, a);
	}
}

static void on_set_title(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_title);
	shell_send_state(a->s);
}

static void on_set_class(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_app_id);
	shell_send_state(a->s);
}

static void on_set_parent(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_parent);
	if (a->mapped) {
		app_layout(a);
	}
}

/* The window changes sides while it is on screen: take it down and up. */
static void on_set_override(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_override);
	if (a->mapped && a->unmanaged != a->xs->override_redirect) {
		on_unmap(&a->unmap, NULL);
		on_map(&a->map, NULL);
	}
}

static void on_destroy(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, destroy);
	struct wl_listener *all[] = {&a->map, &a->unmap, &a->commit, &a->destroy,
		&a->associate, &a->dissociate, &a->request_configure,
		&a->request_fullscreen, &a->request_minimize, &a->request_activate,
		&a->set_title, &a->set_app_id, &a->set_parent, &a->set_override,
		&a->set_geometry};
	for (size_t i = 0; i < sizeof(all) / sizeof(*all); i++) {
		unlisten(all[i]);
	}
	a->xs->data = NULL;
	wl_list_remove(&a->all_link);
	free(a);
}

static void on_new_xsurface(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, new_xsurface);
	struct wlr_xwayland_surface *xs = data;
	struct app *a = calloc(1, sizeof(*a));
	if (!a) {
		return;
	}
	a->kind = OWNER_APP;
	a->s = s;
	a->type = APP_X11;
	a->xs = xs;
	a->serial = ++s->next_serial;
	a->tile_pos = -1;
	xs->data = a;
	wl_list_insert(&s->all_apps, &a->all_link);
	listen(&xs->events.associate, &a->associate, on_associate);
	listen(&xs->events.dissociate, &a->dissociate, on_dissociate);
	listen(&xs->events.destroy, &a->destroy, on_destroy);
	listen(&xs->events.request_configure, &a->request_configure,
		on_request_configure);
	listen(&xs->events.request_fullscreen, &a->request_fullscreen,
		on_request_fullscreen);
	listen(&xs->events.request_minimize, &a->request_minimize,
		on_request_minimize);
	listen(&xs->events.request_activate, &a->request_activate,
		on_request_activate);
	listen(&xs->events.set_title, &a->set_title, on_set_title);
	listen(&xs->events.set_class, &a->set_app_id, on_set_class);
	listen(&xs->events.set_parent, &a->set_parent, on_set_parent);
	listen(&xs->events.set_override_redirect, &a->set_override, on_set_override);
	listen(&xs->events.set_geometry, &a->set_geometry, on_set_geometry);
}

static void on_ready(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, xwayland_ready);
	wlr_xwayland_set_seat(s->xwayland, s->seat);
	struct wlr_xcursor *c = wlr_xcursor_manager_get_xcursor(s->xcursor,
		"default", 1);
	if (c) {
		struct wlr_xcursor_image *img = c->images[0];
		struct wlr_buffer *buf = wlr_xcursor_image_get_buffer(img);
		if (buf) {
			wlr_xwayland_set_cursor(s->xwayland, buf, img->hotspot_x,
				img->hotspot_y);
		}
	}
}

void xwayland_init(struct server *s) {
	s->xwayland = wlr_xwayland_create(s->display, s->compositor, true);
	if (!s->xwayland) {
		wlr_log(WLR_ERROR, "no Xwayland: X11 apps will not run");
		unsetenv("DISPLAY");
		return;
	}
	listen(&s->xwayland->events.new_surface, &s->new_xsurface, on_new_xsurface);
	listen(&s->xwayland->events.ready, &s->xwayland_ready, on_ready);
	setenv("DISPLAY", s->xwayland->display_name, true);
	wlr_log(WLR_INFO, "Xwayland on %s, starts on demand",
		s->xwayland->display_name);
}

void xwayland_finish(struct server *s) {
	unlisten(&s->new_xsurface);
	unlisten(&s->xwayland_ready);
	if (s->xwayland) {
		wlr_xwayland_destroy(s->xwayland);
		s->xwayland = NULL;
	}
}

#else

void xwayland_init(struct server *s) {
	unsetenv("DISPLAY");
}

void xwayland_finish(struct server *s) {
}
#endif
