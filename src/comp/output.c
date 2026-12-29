/* Outputs: choice, modes, hotplug, repaint, output management. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wlr/render/swapchain.h>
#include <wlr/types/wlr_output_management_v1.h>
#include <wlr/types/wlr_output_power_management_v1.h>

#include "display.h"
#include "server.h"

/* Where new windows go by default: the primary, not the display
 * the pointer or focus happens to be on. Apps that belong elsewhere
 * are sent there by tile_output_for / next_output before this is
 * consulted, so launching from the menu always opens on the main
 * display unless the app is pinned or was started there on purpose. */
struct output *output_target(struct server *s) {
	struct output *o;
	if (display_primary()) {
		wl_list_for_each(o, &s->outputs, link)
			if (o->in_layout && !strcmp(o->wlr->name, display_primary()))
				return o;
	}
	wl_list_for_each(o, &s->outputs, link)
		if (o->in_layout)
			return o;
	return NULL;
}

struct output *output_by_name(struct server *s, const char *name) {
	struct output *o;
	wl_list_for_each(o, &s->outputs, link)
		if (!strcmp(o->wlr->name, name)) return o;
	return NULL;
}

/* The primary is the one named in display.conf, else the first in
 * the layout. Tiling applies to every other display. */
bool output_is_primary(struct server *s, struct output *o) {
	if (!o) return false;
	if (display_primary())
		return !strcmp(o->wlr->name, display_primary());
	struct output *first = NULL;
	wl_list_for_each(first, &s->outputs, link)
		if (first->in_layout) return first == o;
	return false;
}

struct output *output_at(struct server *s, double x, double y) {
	struct wlr_output *w = wlr_output_layout_output_at(s->layout, x, y);
	return w ? w->data : NULL;
}

static void send_config(struct server *s) {
	struct wlr_output_configuration_v1 *c = wlr_output_configuration_v1_create();
	if (!c) {
		return;
	}
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		struct wlr_output_configuration_head_v1 *h =
			wlr_output_configuration_head_v1_create(c, o->wlr);
		if (!h) {
			wlr_output_configuration_v1_destroy(c);
			return;
		}
		h->state.enabled = o->in_layout;
		h->state.x = o->box.x;
		h->state.y = o->box.y;
	}
	wlr_output_manager_v1_set_configuration(s->output_mgr, c);
}

static void on_layout_change(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, layout_change);
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		if (!o->in_layout) {
			continue;
		}
		wlr_output_layout_get_box(s->layout, o->wlr, &o->box);
		wlr_scene_output_set_position(o->scene_output, o->box.x, o->box.y);
		layer_arrange(o);
		struct app *a;
		wl_list_for_each(a, &s->all_apps, all_link) {
			if (a->output == o) {
				app_layout(a);
			}
		}
	}
	struct wlr_box all;
	wlr_output_layout_get_box(s->layout, NULL, &all);
	wlr_scene_node_set_position(&s->alarm->node, all.x, all.y);
	wlr_scene_rect_set_size(s->alarm, all.width, all.height);
	send_config(s);
	focus_update(s);
}

/* --- repaint ---------------------------------------------------------- */

static void repaint(struct output *o) {
	if (!o->wlr->enabled || !o->scene_output) {
		return;
	}
	if (wlr_scene_output_needs_frame(o->scene_output)) {
		pointer_refresh(o->s);
	}
	if (!wlr_scene_output_commit(o->scene_output, NULL)) {
		o->refused++;
		/* No page flip means no further frame event: ask again. */
		wl_event_source_timer_update(o->retry, 50);
	}
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	wlr_scene_output_send_frame_done(o->scene_output, &now);
}

static void on_frame(struct wl_listener *l, void *data) {
	struct output *o = wl_container_of(l, o, frame);
	repaint(o);
}

static void on_present(struct wl_listener *l, void *data) {
	struct output *o = wl_container_of(l, o, present);
	const struct wlr_output_event_present *e = data;
	o->shown += e->presented;
}

/* An app's own buffer went to the screen, not one we drew into. */
static void on_commit(struct wl_listener *l, void *data) {
	struct output *o = wl_container_of(l, o, commit);
	const struct wlr_output_event_commit *e = data;
	o->direct += (e->state->committed & WLR_OUTPUT_STATE_BUFFER) &&
		e->state->buffer && o->wlr->swapchain &&
		!wlr_swapchain_has_buffer(o->wlr->swapchain, e->state->buffer);
}

/* Every 10 s in the first two minutes: a black screen explains itself. */
static int on_report(void *data) {
	struct output *o = data;
	if (o->in_layout) {
		wlr_log(WLR_INFO, "%s: %d pictures shown in 10 s (%d straight from an app), "
			"%d refused", o->wlr->name, o->shown, o->direct, o->refused);
	}
	o->shown = o->direct = o->refused = 0;
	if (++o->reports < 12) {
		wl_event_source_timer_update(o->report, 10000);
	}
	return 0;
}

static int on_retry(void *data) {
	repaint(data);
	return 0;
}

/* The renderer was replaced: new swapchains, and draw everything again. */
void output_reset_render(struct server *s) {
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		o->failed = false;
		if (!wlr_output_init_render(o->wlr, s->allocator, s->renderer)) {
			wlr_log(WLR_ERROR, "%s: cannot use the new renderer", o->wlr->name);
		}
	}
	wlr_scene_node_set_enabled(&s->scene->tree.node, false);
	wlr_scene_node_set_enabled(&s->scene->tree.node, true);
	wl_list_for_each(o, &s->outputs, link) {
		wlr_output_schedule_frame(o->wlr);
	}
	output_plan_soon(s);
}

/* --- switching outputs on and off -------------------------------------- */

static bool try_mode(struct output *o, const struct out_try *t,
		struct wlr_output_mode *mode, float scale) {
	struct wlr_output_state st;
	wlr_output_state_init(&st);
	wlr_output_state_set_enabled(&st, true);
	wlr_output_state_set_scale(&st, scale);
	/* Rotation is stored per output in display.conf (XMB only). */
	const struct display_pref *pref = display_find(o->wlr->name);
	wlr_output_state_set_transform(&st, pref && pref->rotation >= 0 ?
		(enum wl_output_transform)(pref->rotation / 90) : WL_OUTPUT_TRANSFORM_NORMAL);
	if (mode) {
		wlr_output_state_set_mode(&st, mode);
	} else if (t->index == OUT_CUSTOM) {
		wlr_output_state_set_custom_mode(&st, t->width, t->height, t->refresh);
	}
	bool ok = !o->test_fail && wlr_output_commit_state(o->wlr, &st);
	wlr_output_state_finish(&st);
	wlr_log(ok ? WLR_INFO : WLR_ERROR, "%s: %dx%d@%d mHz%s: %s", o->wlr->name,
		t->width, t->height, t->refresh,
		t->index == OUT_CUSTOM ? " (custom)" : "", ok ? "in use" : "refused");
	return ok;
}

static bool light_up(struct output *o) {
	int n = wl_list_length(&o->wlr->modes);
	struct wlr_output_mode **ptr = calloc(n + 1, sizeof(*ptr)), *m;
	struct out_mode *modes = calloc(n + 1, sizeof(*modes));
	struct out_try *tries = calloc(n + 4, sizeof(*tries));
	bool ok = false;
	if (ptr && modes && tries) {
		int i = 0;
		wl_list_for_each(m, &o->wlr->modes, link) {
			ptr[i] = m;
			modes[i++] = (struct out_mode){m->width, m->height, m->refresh,
				m->preferred};
		}
		const struct out_rule *rule = out_rules_find(&o->s->out_rules,
			o->wlr->make, o->wlr->model, o->wlr->name);
		float scale = rule && rule->scale ? rule->scale : 1;
		int count = 0;
		/* A mode chosen in the XMB menu beats the rule; "auto" (no entry)
		 * falls through to the rule, then the EDID preferred mode. */
		const struct display_pref *pref = display_find(o->wlr->name);
		if (pref && pref->mode) {
			struct out_rule want = {0};
			double hz = 0;
			if (sscanf(pref->mode, "%dx%d@%lf", &want.mode.width,
					&want.mode.height, &hz) >= 2 &&
				want.mode.width > 0 && want.mode.height > 0) {
				want.mode.refresh = (int)(hz * 1000 + 0.5);
				count = out_candidates(&want, modes, n, tries);
			}
		}
		if (!count) {
			count = out_candidates(rule, modes, n, tries);
		}
		for (i = 0; i < count && !ok; i++) {
			ok = try_mode(o, &tries[i], tries[i].index >= 0 ?
				ptr[tries[i].index] : NULL, scale);
		}
	}
	free(ptr);
	free(modes);
	free(tries);
	return ok;
}

/* Give an enabled output a place in the layout and hand it its windows. */
static bool put_in_use(struct output *o, bool at, int x, int y) {
	struct server *s = o->s;
	if (!o->scene_output) {
		o->scene_output = wlr_scene_output_create(s->scene, o->wlr);
		if (!o->scene_output) {
			return false;
		}
	}
	o->in_layout = true;
	struct wlr_output_layout_output *lo = at ?
		wlr_output_layout_add(s->layout, o->wlr, x, y) :
		wlr_output_layout_add_auto(s->layout, o->wlr);
	if (!lo) {
		o->in_layout = false;
		return false;
	}
	struct app *a;
	wl_list_for_each(a, &s->all_apps, all_link) {
		if (!a->unmanaged && (!a->output ||
				!strcmp(a->output_name, o->wlr->name))) {
			app_set_output(a, o);
		}
	}
	focus_update(s);
	return true;
}

/* Everything on it moves. Windows remember where they belong. */
static void take_out_of_use(struct output *o) {
	struct server *s = o->s;
	o->in_layout = false;
	/* First, or surfaces that move now could enter a dying output again and
	 * leave their listeners on it. */
	wlr_scene_output_destroy(o->scene_output);
	o->scene_output = NULL;
	if (s->focused_output == o) {
		s->focused_output = NULL;
	}
	struct output *to = output_target(s);
	layer_evacuate(o, to);
	struct app *a;
	wl_list_for_each(a, &s->all_apps, all_link) {
		if (a->output == o) {
			app_set_output(a, to);
		}
	}
	wlr_output_layout_remove(s->layout, o->wlr);
	focus_update(s);
}

static void switch_off(struct output *o) {
	take_out_of_use(o);
	struct wlr_output_state st;
	wlr_output_state_init(&st);
	wlr_output_state_set_enabled(&st, false);
	if (!wlr_output_commit_state(o->wlr, &st)) {
		wlr_log(WLR_ERROR, "%s: cannot switch off", o->wlr->name);
	}
	wlr_output_state_finish(&st);
	wlr_log(WLR_INFO, "%s: off", o->wlr->name);
}

/* Sleep and wake; the output keeps its place and its windows. */
static void set_power(struct output *o, bool on) {
	struct wlr_output_state st;
	wlr_output_state_init(&st);
	wlr_output_state_set_enabled(&st, on);
	if (!wlr_output_commit_state(o->wlr, &st)) {
		wlr_log(WLR_ERROR, "%s: cannot %s", o->wlr->name, on ? "wake" : "sleep");
	}
	wlr_output_state_finish(&st);
}

/* --- policy ------------------------------------------------------------ */

static bool plan_enable(void *ctx, int i) {
	struct output *o = ((struct output **)ctx)[i];
	return light_up(o) && put_in_use(o, false, 0, 0);
}

static void plan_disable(void *ctx, int i) {
	switch_off(((struct output **)ctx)[i]);
}

static void plan(struct server *s) {
	if (!lease_before_plan(s)) {
		return;
	}
	int n = wl_list_length(&s->outputs), i = 0;
	struct out_dev *devs = calloc(n + 1, sizeof(*devs));
	struct output **outs = calloc(n + 1, sizeof(*outs)), *o;
	if (devs && outs) {
		wl_list_for_each(o, &s->outputs, link) {
			outs[i] = o;
			devs[i++] = (struct out_dev){o->wlr->name, o->in_layout, o->failed};
		}
		static const struct out_ops ops = {plan_enable, plan_disable};
		bool ok = out_plan(devs, n, &ops, outs);
		for (i = 0; i < n; i++) {
			outs[i]->failed = ok && devs[i].failed;
		}
		/* The menu and the apps live on one display: the primary, if it
		 * is up, else the first one in the layout. The other display
		 * only shows the wallpaper (the shell's background). */
		struct output *primary = NULL;
		for (i = 0; i < n; i++) {
			if (outs[i]->in_layout &&
				(!display_primary() ||
				 !strcmp(outs[i]->wlr->name, display_primary()))) {
				primary = outs[i];
				break;
			}
		}
		if (primary) {
			struct app *a;
			wl_list_for_each(a, &s->all_apps, all_link) {
				/* An app pinned to a secondary display (tiles.conf)
				 * stays there; the rest come home to the primary. */
				if (!a->unmanaged && a->output != primary &&
						!tile_assigned(a->output_name[0] ? a->output_name : "", app_id(a))) {
					app_set_output(a, primary);
				}
			}
			s->focused_output = primary;
		}
		if (!ok && n > 0) {
			wlr_log(WLR_ERROR, "no output works, trying again in 2 s");
			wl_event_source_timer_update(s->plan_timer, 2000);
		}
		send_config(s);
	}
	free(devs);
	free(outs);
	wl_list_for_each(o, &s->outputs, link) {
		if (o->wake) {
			o->wake = false;
			set_power(o, true);
		}
	}
	lease_after_plan(s);
}

static void on_plan_idle(void *data) {
	struct server *s = data;
	s->plan_idle = NULL;
	plan(s);
}

static int on_plan_timer(void *data) {
	plan(data);
	return 0;
}

/* Wait until the backend has announced all outputs of this round. */
void output_plan_soon(struct server *s) {
	if (!s->plan_idle && !s->quitting) {
		s->plan_idle = wl_event_loop_add_idle(s->loop, on_plan_idle, s);
	}
}

/* --- wlroots events ----------------------------------------------------- */

static void on_request_state(struct wl_listener *l, void *data) {
	struct output *o = wl_container_of(l, o, request_state);
	const struct wlr_output_event_request_state *e = data;
	wlr_output_commit_state(o->wlr, e->state);
}

static void on_destroy(struct wl_listener *l, void *data) {
	struct output *o = wl_container_of(l, o, destroy);
	struct server *s = o->s;
	wlr_log(WLR_INFO, "%s: gone", o->wlr->name);
	unlisten(&o->frame);
	unlisten(&o->request_state);
	unlisten(&o->destroy);
	unlisten(&o->present);
	unlisten(&o->commit);
	wl_event_source_remove(o->retry);
	wl_event_source_remove(o->report);
	wl_list_remove(&o->link);
	if (!s->quitting && o->in_layout) {
		take_out_of_use(o);
	}
	if (s->focused_output == o) {
		s->focused_output = NULL;
	}
	o->wlr->data = NULL;
	free(o);
	output_plan_soon(s);
}

static void on_new_output(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, new_output);
	struct wlr_output *w = data;
	if (w->non_desktop) {
		return; /* VR headset */
	}
	if (!wlr_output_init_render(w, s->allocator, s->renderer)) {
		wlr_log(WLR_ERROR, "%s: cannot render to it", w->name);
		return;
	}
	struct output *o = calloc(1, sizeof(*o));
	if (!o) {
		return;
	}
	o->s = s;
	o->wlr = w;
	w->data = o;
	for (int i = 0; i < 4; i++) {
		wl_list_init(&o->layers[i]);
	}
	o->retry = wl_event_loop_add_timer(s->loop, on_retry, o);
	o->report = wl_event_loop_add_timer(s->loop, on_report, o);
	wl_event_source_timer_update(o->report, 10000);
	wl_list_insert(s->outputs.prev, &o->link);
	listen(&w->events.frame, &o->frame, on_frame);
	listen(&w->events.present, &o->present, on_present);
	listen(&w->events.commit, &o->commit, on_commit);
	listen(&w->events.request_state, &o->request_state, on_request_state);
	listen(&w->events.destroy, &o->destroy, on_destroy);
	wlr_log(WLR_INFO, "%s: found, make '%s', model '%s'", w->name,
		w->make ? w->make : "", w->model ? w->model : "");
	output_plan_soon(s);
}

/* --- wlr-output-management, wlr-output-power-management ------------------ */

/* The display rules hold for tools too: something stays on, and the internal
 * panel stays off next to an external display. */
static bool config_allowed(struct server *s,
		struct wlr_output_configuration_v1 *c) {
	bool on[3] = {false};
	struct wlr_output_configuration_head_v1 *h;
	wl_list_for_each(h, &c->heads, link) {
		if (h->state.enabled) {
			on[out_rank(h->state.output->name)] = true;
		}
	}
	int lit = on[RANK_UNKNOWN] + on[RANK_INTERNAL] + on[RANK_EXTERNAL];
	if (lit != 1) {
		return false;
	}
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		if (!on[RANK_EXTERNAL] && !o->failed &&
				out_rank(o->wlr->name) == RANK_EXTERNAL) {
			return false;
		}
	}
	return true;
}

static void configure(struct server *s, struct wlr_output_configuration_v1 *c,
		bool test) {
	bool ok = config_allowed(s, c);
	struct wlr_output_configuration_head_v1 *h;
	/* Enable before disabling, so that windows always have a place to go. */
	for (int on = 1; on >= 0; on--) {
		wl_list_for_each(h, &c->heads, link) {
			struct output *o = h->state.output->data;
			if (!ok || !o || h->state.enabled != on) {
				continue;
			}
			if (on && lease_blocks(o)) {
				wlr_log(WLR_ERROR, "%s: not now, because of the log screen",
					o->wlr->name);
				ok = false;
				continue;
			}
			struct wlr_output_state st;
			wlr_output_state_init(&st);
			wlr_output_head_v1_state_apply(&h->state, &st);
			if (test) {
				ok = wlr_output_test_state(o->wlr, &st);
			} else if (on) {
				ok = wlr_output_commit_state(o->wlr, &st) &&
					put_in_use(o, true, h->state.x, h->state.y);
			} else if (o->in_layout) {
				switch_off(o);
			}
			wlr_output_state_finish(&st);
		}
	}
	if (ok) {
		wlr_output_configuration_v1_send_succeeded(c);
	} else {
		wlr_output_configuration_v1_send_failed(c);
	}
	wlr_output_configuration_v1_destroy(c);
	if (!test) {
		send_config(s);
	}
}

static void on_mgr_apply(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, output_mgr_apply);
	configure(s, data, false);
}

static void on_mgr_test(struct wl_listener *l, void *data) {
	struct server *s = wl_container_of(l, s, output_mgr_test);
	configure(s, data, true);
}

static void on_power_mode(struct wl_listener *l, void *data) {
	struct wlr_output_power_v1_set_mode_event *e = data;
	struct output *o = e->output->data;
	bool on = e->mode == ZWLR_OUTPUT_POWER_V1_MODE_ON;
	if (!o) {
		return;
	}
	o->wake = false;
	if (!o->in_layout || e->output->enabled == on) {
		return;
	}
	if (on && lease_blocks(o)) {
		o->wake = true;
		output_plan_soon(o->s);
		return;
	}
	set_power(o, on);
}

/* --- set-up --------------------------------------------------------------- */

void output_init(struct server *s) {
	wl_list_init(&s->outputs);
	out_set_internal(getenv("ZRN_XMB_TEST_INTERNAL"));

	display_init();
	tile_init();
	out_rules_init(&s->out_rules);
	out_rules_load(&s->out_rules, "/etc/zrn-xmb/outputs.conf");
	char path[4096];
	const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	bool have = xdg && *xdg;
	snprintf(path, sizeof(path), "%s%s/zrn-xmb/outputs.conf",
		have ? xdg : home ? home : "", have ? "" : "/.config");
	out_rules_load(&s->out_rules, path);

	s->plan_timer = wl_event_loop_add_timer(s->loop, on_plan_timer, s);
	s->layout = wlr_output_layout_create(s->display);
	listen(&s->layout->events.change, &s->layout_change, on_layout_change);
	s->output_mgr = wlr_output_manager_v1_create(s->display);
	listen(&s->output_mgr->events.apply, &s->output_mgr_apply, on_mgr_apply);
	listen(&s->output_mgr->events.test, &s->output_mgr_test, on_mgr_test);
	listen(&wlr_output_power_manager_v1_create(s->display)->events.set_mode,
		&s->output_power_mode, on_power_mode);
	listen(&s->backend->events.new_output, &s->new_output, on_new_output);
}

/* Re-light one output with its current display.conf preference. */
void output_reapply(struct server *s, const char *name) {
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		if (!strcmp(o->wlr->name, name)) {
			if (o->in_layout) {
				take_out_of_use(o);
				switch_off(o);
			}
			break;
		}
	}
	output_plan_soon(s);
}

void output_finish(struct server *s) {
	tile_finish();
	display_finish();
	unlisten(&s->new_output);
	unlisten(&s->layout_change);
	unlisten(&s->output_mgr_apply);
	unlisten(&s->output_mgr_test);
	unlisten(&s->output_power_mode);
	if (s->plan_idle) {
		wl_event_source_remove(s->plan_idle);
		s->plan_idle = NULL;
	}
	wl_event_source_remove(s->plan_timer);
	out_rules_free(&s->out_rules);
}
