/*
 * Application windows. An app covers its output, or is centred when it is a
 * dialog or has a fixed size. The parts shared with X11 windows come first,
 * then xdg-shell. xwayland.c does the X11 side.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wlr/types/wlr_xdg_activation_v1.h>

#include "log.h"
#include "server.h"

struct wlr_surface *app_surface(struct app *a) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		return a->xs->surface;
	}
#endif
	return a->xdg->base->surface;
}

const char *app_id(struct app *a) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		return a->xs->class;
	}
#endif
	return a->xdg->app_id;
}

const char *app_title(struct app *a) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		return a->xs->title;
	}
#endif
	return a->xdg->title;
}

/* The window that this one is a dialog of, if that is on screen. */
struct app *app_parent(struct app *a) {
	struct app *p = NULL;
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		p = a->xs->parent ? a->xs->parent->data : NULL;
	} else
#endif
	if (a->xdg->parent) {
		p = a->xdg->parent->base->data;
	}
	return p && p != a && p->mapped && !p->unmanaged ? p : NULL;
}

struct app *app_root(struct app *a) {
	struct app *p;
	for (int i = 0; i < 16 && (p = app_parent(a)); i++) {
		a = p;
	}
	return a;
}

void app_close(struct app *a) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		wlr_xwayland_surface_close(a->xs);
		return;
	}
#endif
	wlr_xdg_toplevel_send_close(a->xdg);
}

void app_set_activated(struct app *a, bool activated) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		if (activated) {
			wlr_xwayland_surface_set_minimized(a->xs, false);
		}
		wlr_xwayland_surface_activate(a->xs, activated);
		if (activated && wlr_xwayland_surface_icccm_input_model(a->xs) ==
				WLR_ICCCM_INPUT_MODEL_GLOBAL) {
			wlr_xwayland_surface_offer_focus(a->xs);
		}
		return;
	}
#endif
	if (a->xdg->base->initialized) {
		wlr_xdg_toplevel_set_activated(a->xdg, activated);
	}
}

bool app_create_tree(struct app *a, struct wlr_scene_tree *parent) {
	static const float black[4] = {0, 0, 0, 1};
	a->tree = wlr_scene_tree_create(parent);
	if (!a->tree) {
		return false;
	}
	a->tree->node.data = a;
	a->backdrop = wlr_scene_rect_create(a->tree, 0, 0, black);
	a->content = a->type == APP_XDG ?
		wlr_scene_xdg_surface_create(a->tree, a->xdg->base) :
		wlr_scene_subsurface_tree_create(a->tree, app_surface(a));
	a->popups = wlr_scene_tree_create(a->tree);
	if (!a->backdrop || !a->content || !a->popups) {
		wlr_scene_node_destroy(&a->tree->node);
		a->tree = NULL;
		return false;
	}
	wlr_scene_node_set_enabled(&a->backdrop->node, false);
	return true;
}

static struct wlr_box app_area(struct app *a) {
	return a->fullscreen && !a->floating ? a->output->box : a->output->usable;
}

static bool wants_float(struct app *a) {
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		return xwin_wants_float(a);
	}
#endif
	/* Dialogs/popups float. Fixed-size main windows (Lutris,
	 * EasyEffects, ...) tile like everything else; forcing them
	 * to float left them stranded at primary coordinates when
	 * moved to a secondary display. */
	(void)a;
	return a->xdg->parent;
}

/* Tiling is for secondary displays by default. The primary only
 * tiles when the user explicitly put the app there (tile_explicit,
 * set by Move to primary); ordinary launches stay one-at-a-time.
 * A dialog or a fixed-size window (wants_float) and a fullscreen app
 * keep their own placement. */
static bool tile_candidate(struct app *a) {
	return a->output && (!output_is_primary(a->s, a->output) ||
			a->tile_explicit) &&
		!a->unmanaged && !a->fullscreen && !wants_float(a);
}

/* Re-box every candidate on one display, in the order the apps were
 * created, so the first app on a secondary display fills it and the
 * second one sits beside it. Does not call app_layout, so app_layout
 * can call it without looping. */
/* One tile per app, not per window: extra windows of an app with
 * the same app id share its representative's box, so a browser's
 * second window no longer squeezes the main one. */
static bool same_app(struct app *a, struct app *b) {
	const char *x = app_id(a), *y = app_id(b);
	return x && *x && y && *y && !strcmp(x, y);
}

static void tile_assign_boxes(struct output *o) {
	struct app *list[32]; /* one representative per app */
	int n = 0;
	struct app *a;
	wl_list_for_each(a, &o->s->all_apps, all_link) {
		if (a->output != o) continue;
		if (!tile_candidate(a)) {
			a->tiled = false;
			continue;
		}
		a->tiled = true;
		bool seen = false;
		for (int i = 0; i < n; i++)
			if (a == list[i] || same_app(a, list[i])) { seen = true; break; }
		if (!seen && n < 32)
			list[n++] = a;
	}
	/* Reading order: explicit tile_pos first, then creation order. */
	for (int i = 1; i < n; i++) {
		struct app *k = list[i];
		int j = i - 1;
		while (j >= 0 && (list[j]->tile_pos < 0 ||
					(k->tile_pos >= 0 && list[j]->tile_pos > k->tile_pos))) {
			list[j + 1] = list[j];
			j--;
		}
		list[j + 1] = k;
	}
	for (int i = 0; i < n; i++)
		list[i]->tile_pos = i;
	if (n == 1 && list[0]->solo_frac < 1.0) {
		/* A lone tiled app may be sized by hand from the menu; the
		 * fraction only applies while it is alone on the display. */
		int gap = TILE_GAP;
		int w = o->usable.width - 2 * gap, h = o->usable.height - 2 * gap;
		if (w > 0 && h > 0)
			list[0]->tile_box = (struct wlr_box){o->usable.x + gap,
				o->usable.y + gap, (int)(w * list[0]->solo_frac), h};
	} else if (n) {
		struct wlr_box boxes[32];
		tile_compute(&o->usable, n, boxes);
		for (int i = 0; i < n; i++)
			list[i]->tile_box = boxes[i];
	}
	/* Every window of a tiled app gets its group's box. */
	wl_list_for_each(a, &o->s->all_apps, all_link) {
		if (a->output != o || !a->tiled) continue;
		for (int i = 0; i < n; i++)
			if (a == list[i] || same_app(a, list[i])) {
				a->tile_box = list[i]->tile_box;
				break;
			}
	}
	if (n) {
		log_line("tile %s: %d app(s)", o->wlr->name, n);
		for (int i = 0; i < n; i++) {
			const char *id = app_id(list[i]);
			const char *tt = app_title(list[i]);
			log_line("  #%u %s (%s) -> %dx%d at %d,%d solo=%.3f",
				list[i]->serial, id && *id ? id : "(no app id)",
				tt && *tt ? tt : "?", list[i]->tile_box.width,
				list[i]->tile_box.height, list[i]->tile_box.x,
				list[i]->tile_box.y, list[i]->solo_frac);
		}
	}
}

/* Swap a tiled app with its nearest neighbour up/down/left/right.
 * dir: 0 up, 1 down, 2 left, 3 right. No neighbour = no-op. */
void tile_shift_app(struct server *s, struct app *a, uint32_t dir) {
	if (!a || !a->output || !a->mapped || !tile_candidate(a))
		return;
	struct output *o = a->output;
	struct app *reps[32];
	int n = 0;
	struct app *b;
	wl_list_for_each(b, &s->all_apps, all_link) {
		if (b->output != o || !tile_candidate(b) || n >= 32) continue;
		bool seen = false;
		for (int i = 0; i < n; i++)
			if (same_app(b, reps[i])) { seen = true; break; }
		if (!seen)
			reps[n++] = b;
	}
	int me = -1;
	for (int i = 0; i < n; i++)
		if (same_app(a, reps[i])) { me = i; break; }
	if (me < 0 || n < 2) return;
	/* Neighbour geometry from the boxes tiling actually gave each
	 * rep, not a recomputed layout: the two orders can disagree. */
	struct wlr_box boxes[32];
	for (int i = 0; i < n; i++)
		boxes[i] = reps[i]->tile_box;
	int best = -1;
	for (int i = 0; i < n; i++) {
		if (i == me) continue;
		int dx = boxes[i].x + boxes[i].width / 2 - (boxes[me].x + boxes[me].width / 2);
		int dy = boxes[i].y + boxes[i].height / 2 - (boxes[me].y + boxes[me].height / 2);
		int along = dir == 0 ? -dy : dir == 1 ? dy : dir == 2 ? -dx : dx;
		int across = dir <= 1 ? dx : dy;
		if (along <= 0 || abs(across) > along) continue;
		if (best < 0 || abs(across) < abs(boxes[best].x + boxes[best].width / 2 - (boxes[me].x + boxes[me].width / 2)) ||
				(dir <= 1 && abs(across) < abs(boxes[best].y + boxes[best].height / 2 - (boxes[me].y + boxes[me].height / 2))))
			best = i;
	}
	if (best < 0) {
		log_line("shift %s dir=%u: no neighbour", app_id(a) ? app_id(a) : "?", dir);
		return;
	}
	int tmp = reps[me]->tile_pos;
	reps[me]->tile_pos = reps[best]->tile_pos;
	reps[best]->tile_pos = tmp;
	log_line("shift %s dir=%u: swap with %s", app_id(a) ? app_id(a) : "?",
		dir, app_id(reps[best]) ? app_id(reps[best]) : "?");
	tile_relayout(s);
}

void tile_relayout(struct server *s) {
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		if (!o->in_layout)
			continue;
		/* Re-box first, then lay out only apps whose tile state
		 * actually changed. Re-configuring an unchanged app (e.g. a
		 * fullscreen app on the primary) clears its surface, and
		 * unfocused apps get no frame_done to redraw it. */
		tile_assign_boxes(o);
		struct app *a;
		wl_list_for_each(a, &s->all_apps, all_link) {
			if (a->output != o || !a->mapped || a->unmanaged)
				continue;
			if (!a->laid_out || a->tiled != a->layout_tiled ||
				(a->tiled && (a->tile_box.x != a->layout_box.x ||
					a->tile_box.y != a->layout_box.y ||
					a->tile_box.width != a->layout_box.width ||
					a->tile_box.height != a->layout_box.height)))
				app_layout(a);
		}
	}
}

void tile_move_app(struct server *s, struct app *a, struct output *o) {
	if (!a->mapped || !o || !o->in_layout || a->output == o)
		return;
	const char *id = app_id(a);
	if (id && *id) {
		if (a->output_name[0] && strcmp(a->output_name, o->wlr->name))
			tile_assign(a->output_name, id, false);
		/* Moving back to the primary unpins; pinning to the primary
		 * would send every future launch there by accident. */
		if (!output_is_primary(s, o))
			tile_assign(o->wlr->name, id, true);
	}
	/* Explicit input: this app was put here on purpose, so it tiles
	 * even on the primary. Moving it to a secondary clears that. */
	a->tile_explicit = output_is_primary(s, o);
	log_line("move %s -> %s (primary=%d explicit=%d)",
		id && *id ? id : "(no app id)", o->wlr->name,
		output_is_primary(s, o), a->tile_explicit);
	a->output = o;
	if (id && *id)
		snprintf(a->output_name, sizeof(a->output_name), "%s", o->wlr->name);
	app_layout(a);
	tile_relayout(s);
}

/* Tell the app what size and state it should have. */
static bool fixed_size(struct app *a)
{
	if (a->type != APP_XDG)
		return false;
	struct wlr_xdg_toplevel_state *st = &a->xdg->current;
	return st->min_width > 0 && st->min_width == st->max_width &&
		st->min_height > 0 && st->min_height == st->max_height;
}

void app_layout(struct app *a) {
	if (a->unmanaged || !a->tree) {
		return;
	}
	a->floating = !a->asked_fullscreen && wants_float(a);
	if (tile_candidate(a))
		tile_assign_boxes(a->output);
	if (a->type == APP_XDG && !a->xdg->base->initialized) {
		return;
	}
	struct wlr_box area = {0};
	if (a->output) {
		if (a->tiled)
			area = a->tile_box;
		else
			area = app_area(a);
		wlr_scene_node_set_position(&a->tree->node, area.x, area.y);
		wlr_scene_rect_set_size(a->backdrop, area.width, area.height);
	}
	wlr_scene_node_set_enabled(&a->backdrop->node,
		a->fullscreen && !a->floating && !fixed_size(a));

	if (a->type == APP_XDG) {
		bool fill = !a->floating && !a->tiled && !fixed_size(a);
		wlr_xdg_toplevel_set_fullscreen(a->xdg, fill && a->fullscreen);
		wlr_xdg_toplevel_set_maximized(a->xdg, fill && !a->fullscreen);
		if (a->output) {
				wlr_xdg_toplevel_set_bounds(a->xdg, area.width, area.height);
			wlr_xdg_toplevel_set_size(a->xdg, fill || a->tiled ? area.width : 0,
				fill || a->tiled ? area.height : 0);
		}
	}
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		wlr_xwayland_surface_set_fullscreen(a->xs, !a->floating && a->fullscreen);
		wlr_xwayland_surface_set_maximized(a->xs,
			!a->floating && !a->fullscreen && !a->tiled,
			!a->floating && !a->fullscreen && !a->tiled);
	}
#endif
	app_place(a);
	a->laid_out = true;
	a->layout_tiled = a->tiled;
	a->layout_box = a->tile_box;
}

/* Put the content where it belongs, given the size that the app chose. */
void app_place(struct app *a) {
	if (a->unmanaged || !a->output || !a->mapped) {
		return;
	}
	struct wlr_box area = app_area(a), geo = {0};
	if (a->type == APP_XDG) {
		geo = a->xdg->base->geometry;
	}
	if (a->tiled) {
		/* The tree already sits on the tile; the content keeps its
		 * geometry offset inside it. */
		int x = geo.x < 0 ? 0 : geo.x, y = geo.y < 0 ? 0 : geo.y;
		if (a->type == APP_XDG) {
			if (x > a->tile_box.width - geo.width) x = a->tile_box.width - geo.width;
			if (y > a->tile_box.height - geo.height) y = a->tile_box.height - geo.height;
		}
		wlr_scene_node_set_position(&a->content->node, x, y);
		wlr_scene_node_set_position(&a->popups->node, x, y);
		struct wlr_box clip = {geo.x, geo.y,
			geo.width < a->tile_box.width ? geo.width : a->tile_box.width,
			geo.height < a->tile_box.height ? geo.height : a->tile_box.height};
		wlr_scene_subsurface_tree_set_clip(&a->content->node, &clip);
#if ZRN_XWAYLAND
		if (a->type == APP_X11)
			xwin_configure(a, a->tile_box.x + x, a->tile_box.y + y,
				a->tile_box.width, a->tile_box.height);
#endif
		return;
	}
	if (0) {
		geo = a->xdg->base->geometry;
	}
#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		geo.width = a->floating ? a->xs->width : area.width;
		geo.height = a->floating ? a->xs->height : area.height;
	}
#endif
	/* Dialogs sit in the middle of their parent, but always on the output. */
	struct wlr_box in = {0, 0, area.width, area.height};
	struct app *p = a->floating ? app_parent(a) : NULL;
	if (p && p->output == a->output) {
		int lx, ly;
		wlr_scene_node_coords(&p->content->node, &lx, &ly);
		struct wlr_surface_state *st = &app_surface(p)->current;
		struct wlr_box pb = {lx - area.x, ly - area.y, st->width, st->height};
		if (p->type == APP_XDG) {
			pb.width = p->xdg->base->geometry.width;
			pb.height = p->xdg->base->geometry.height;
		}
		if (!wlr_box_empty(&pb)) {
			in = pb;
		}
	}
	int x = in.x + (in.width - geo.width) / 2;
	int y = in.y + (in.height - geo.height) / 2;
	x = x > area.width - geo.width ? area.width - geo.width : x;
	y = y > area.height - geo.height ? area.height - geo.height : y;
	x = x < 0 ? 0 : x;
	y = y < 0 ? 0 : y;
	wlr_scene_node_set_position(&a->content->node, x, y);
	wlr_scene_node_set_position(&a->popups->node, x, y);

	/* Never spill over to the next output; this also cuts off shadows. */
	struct wlr_box clip = {geo.x, geo.y,
		geo.width < area.width ? geo.width : area.width,
		geo.height < area.height ? geo.height : area.height};
	wlr_scene_subsurface_tree_set_clip(&a->content->node,
		a->floating ? NULL : &clip);

#if ZRN_XWAYLAND
	if (a->type == APP_X11) {
		xwin_configure(a, area.x + x, area.y + y, geo.width, geo.height);
	}
#endif
}

void app_set_output(struct app *a, struct output *o) {
	a->output = o;
	app_layout(a);
}

static void remember_output(struct app *a) {
	if (a->output) {
		snprintf(a->output_name, sizeof(a->output_name), "%s",
			a->output->wlr->name);
	}
}

void app_mapped(struct app *a) {
	struct server *s = a->s;
	a->mapped = true;
	wl_list_insert(&s->apps, &a->link);
	struct app *p = app_parent(a);
	if (!a->output || !a->output->in_layout) {
		struct output *want = NULL;
		if (s->next_output[0]) {
			want = output_by_name(s, s->next_output);
			s->next_output[0] = '\0'; /* one launch only */
		}
		if (!want) {
			const char *name = tile_output_for(app_id(a));
			want = name ? output_by_name(s, name) : NULL;
		}
		if (want && want->in_layout)
			a->output_is_pinned = true;
		a->output = want && want->in_layout ? want : output_target(s);
	}
	if (p && p->output) {
		a->output = p->output;
	}
	remember_output(a);
	app_layout(a);
	tile_relayout(s);
	focus_app(s, a);
}

void app_unmapped(struct app *a) {
	struct server *s = a->s;
	struct app *next = app_parent(a);
	a->mapped = false;
	wl_list_remove(&a->link);
	tile_relayout(s);
	if (s->activated == a) {
		s->activated = NULL;
	}
	if (s->active != a) {
		focus_update(s);
		return;
	}
	s->active = NULL;
	if (!next && !wl_list_empty(&s->apps)) {
		next = wl_container_of(s->apps.next, next, link);
	}
	if (next) {
		focus_app(s, next);
	} else {
		focus_update(s);
	}
}

/* --- xdg-shell ---------------------------------------------------------- */

static void on_commit(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, commit);
	if (a->xdg->base->initial_commit) {
		a->fullscreen = a->asked_fullscreen || !a->s->conf.start_maximized;
		wlr_xdg_toplevel_set_wm_capabilities(a->xdg,
			WLR_XDG_TOPLEVEL_WM_CAPABILITIES_FULLSCREEN);
		if (a->deco) {
			wlr_xdg_toplevel_decoration_v1_set_mode(a->deco,
				WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
		}
		struct app *p = app_parent(a);
		if (!a->output) {
			a->output = p && p->output ? p->output : output_target(a->s);
		}
		/* "Start on ..." from the menu: the first app to commit takes
		 * that display, before app_mapped would have picked a default.
		 * A pinned app (tiles.conf) goes to its display the same way;
		 * output_target() is only the fallback. */
		if (a->s->next_output[0]) {
			struct output *want = output_by_name(a->s, a->s->next_output);
			a->s->next_output[0] = '\0';
			if (want && want->in_layout && !p) {
				a->output = want;
				a->output_is_pinned = true;
			}
		} else if (!p && a->output) {
			const char *name = tile_output_for(app_id(a));
			struct output *want = name ? output_by_name(a->s, name) : NULL;
			if (want && want->in_layout) {
				a->output = want;
				a->output_is_pinned = true;
				a->tile_explicit = output_is_primary(a->s, want);
			}
		}
		log_line("first commit %s -> %s (pinned=%d explicit=%d fullscreen=%d)",
			app_id(a) && *app_id(a) ? app_id(a) : "(no app id)",
			a->output ? a->output->wlr->name : "(none)",
			a->output_is_pinned, a->tile_explicit, a->fullscreen);
		app_layout(a);
	} else if (a->mapped) {
		app_place(a);
	}
}

static void on_map(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, map);
	app_mapped(a);
}

static void on_unmap(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, unmap);
	app_unmapped(a);
	/* It may map again later, as a new window. */
	a->asked_fullscreen = false;
	a->output = NULL;
}

static void on_request_fullscreen(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_fullscreen);
	struct wlr_xdg_toplevel_requested *r = &a->xdg->requested;
	a->fullscreen = a->asked_fullscreen = r->fullscreen;
	struct output *o = r->fullscreen && r->fullscreen_output ?
		r->fullscreen_output->data : NULL;
	if (o && o->in_layout) {
		a->output = o;
		remember_output(a);
	}
	app_layout(a);
}

/* These have no effect here, but the protocol wants an answer. */
static void on_request_maximize(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_maximize);
	if (a->xdg->base->initialized) {
		wlr_xdg_surface_schedule_configure(a->xdg->base);
	}
}

static void on_request_minimize(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, request_minimize);
	if (a->xdg->base->initialized) {
		wlr_xdg_surface_schedule_configure(a->xdg->base);
	}
}

static void on_set_title(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_title);
	shell_send_state(a->s);
}

static void on_set_app_id(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_app_id);
	shell_send_state(a->s);
}

static void on_set_parent(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, set_parent);
	if (a->mapped) {
		app_layout(a);
	}
}

static void on_new_popup(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, new_popup);
	popup_create(data, a->popups, a);
}

static void on_destroy(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, destroy);
	struct wl_listener *all[] = {&a->map, &a->unmap, &a->commit, &a->destroy,
		&a->new_popup, &a->request_fullscreen, &a->request_maximize,
		&a->request_minimize, &a->set_title, &a->set_app_id, &a->set_parent,
		&a->deco_mode, &a->deco_destroy};
	for (size_t i = 0; i < sizeof(all) / sizeof(*all); i++) {
		unlisten(all[i]);
	}
	a->xdg->base->data = NULL;
	wl_list_remove(&a->all_link);
	wlr_scene_node_destroy(&a->tree->node);
	free(a);
}

static void on_new_toplevel(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, new_toplevel);
	struct wlr_xdg_toplevel *t = data;
	struct app *a = calloc(1, sizeof(*a));
	if (a) {
		a->kind = OWNER_APP;
		a->s = s;
		a->type = APP_XDG;
		a->xdg = t;
		a->solo_frac = 1.0;
		a->tile_pos = -1;
		a->serial = ++s->next_serial;
	}
	if (!a || !app_create_tree(a, s->apps_tree)) {
		free(a);
		wl_resource_post_no_memory(t->resource);
		return;
	}
	t->base->data = a;
	wl_list_insert(&s->all_apps, &a->all_link);

	listen(&t->base->surface->events.map, &a->map, on_map);
	listen(&t->base->surface->events.unmap, &a->unmap, on_unmap);
	listen(&t->base->surface->events.commit, &a->commit, on_commit);
	listen(&t->base->events.new_popup, &a->new_popup, on_new_popup);
	listen(&t->events.destroy, &a->destroy, on_destroy);
	listen(&t->events.request_fullscreen, &a->request_fullscreen,
		on_request_fullscreen);
	listen(&t->events.request_maximize, &a->request_maximize,
		on_request_maximize);
	listen(&t->events.request_minimize, &a->request_minimize,
		on_request_minimize);
	listen(&t->events.set_title, &a->set_title, on_set_title);
	listen(&t->events.set_app_id, &a->set_app_id, on_set_app_id);
	listen(&t->events.set_parent, &a->set_parent, on_set_parent);
}

/* --- decorations: always "server side", and the server draws none ------- */

static void on_deco_mode(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, deco_mode);
	if (a->xdg->base->initialized) {
		wlr_xdg_toplevel_decoration_v1_set_mode(a->deco,
			WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
	}
}

static void on_deco_destroy(struct wl_listener *l, void *data) {
	struct app *a = wl_container_of(l, a, deco_destroy);
	unlisten(&a->deco_mode);
	unlisten(&a->deco_destroy);
	a->deco = NULL;
}

static void on_new_decoration(struct wl_listener *l, void *data) {
	struct wlr_xdg_toplevel_decoration_v1 *d = data;
	struct app *a = d->toplevel->base->data;
	if (!a || a->deco) {
		return;
	}
	a->deco = d;
	listen(&d->events.request_mode, &a->deco_mode, on_deco_mode);
	listen(&d->events.destroy, &a->deco_destroy, on_deco_destroy);
	on_deco_mode(&a->deco_mode, NULL);
}

/* An app hands over focus to another one, e.g. a link opens the browser. */
static void on_activate(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, xdg_activate);
	struct wlr_xdg_activation_v1_request_activate_event *e = data;
	struct wlr_xdg_toplevel *t =
		wlr_xdg_toplevel_try_from_wlr_surface(e->surface);
	struct app *a = t ? t->base->data : NULL;
	if (a && a->mapped && e->token->seat) {
		focus_app(s, a);
	}
}

void app_init(struct server *s) {
	wl_list_init(&s->apps);
	wl_list_init(&s->all_apps);
	struct wlr_xdg_shell *shell = wlr_xdg_shell_create(s->display, 6);
	listen(&shell->events.new_toplevel, &s->new_toplevel, on_new_toplevel);
	listen(&wlr_xdg_decoration_manager_v1_create(s->display)
		->events.new_toplevel_decoration, &s->new_decoration, on_new_decoration);
	listen(&wlr_xdg_activation_v1_create(s->display)->events.request_activate,
		&s->xdg_activate, on_activate);
}

void app_finish(struct server *s) {
	unlisten(&s->new_toplevel);
	unlisten(&s->new_decoration);
	unlisten(&s->xdg_activate);
}
