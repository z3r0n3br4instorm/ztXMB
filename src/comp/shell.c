/* The menu shell: process supervision and the zrn-xmb-v1 protocol. */
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "display.h"
#include "log.h"
#include "server.h"
#include "tile.h"
#include "zrn-xmb-v1-protocol.h"

#define BACKOFF_MIN_MS 250
#define BACKOFF_MAX_MS 10000
#define STABLE_MS 30000   /* running this long clears the failure count */
#define ALARM_FAILS 5     /* then the background turns dark red */

/* --- supervision -------------------------------------------------------------- */

void shell_start(struct server *s) {
	if (s->shell_pid > 0 || !s->shell_cmd || !*s->shell_cmd || s->quitting) {
		return;
	}
	s->shell_started = now_ms();
	s->shell_pid = spawn_child(s->shell_cmd);
	wlr_log(WLR_INFO, "shell: '%s', pid %d", s->shell_cmd, (int)s->shell_pid);
	if (s->shell_pid < 0) {
		wl_event_source_timer_update(s->shell_timer, BACKOFF_MAX_MS);
	}
}

static int on_restart(void *data) {
	shell_start(data);
	return 0;
}

/* SIGCHLD. Only ever waits for our own child: wlroots waits for Xwayland. */
void shell_reap(struct server *s) {
	int status;
	if (s->shell_pid <= 0 ||
			waitpid(s->shell_pid, &status, WNOHANG) != s->shell_pid) {
		return;
	}
	s->shell_pid = 0;
	if (now_ms() - s->shell_started >= STABLE_MS) {
		s->shell_fails = 0;
	}
	int delay = BACKOFF_MIN_MS;
	for (int i = 0; i < s->shell_fails && delay < BACKOFF_MAX_MS; i++) {
		delay *= 2;
	}
	delay = delay > BACKOFF_MAX_MS ? BACKOFF_MAX_MS : delay;
	s->shell_fails++;
	wlr_log(WLR_ERROR, "shell: %s %d (failure %d), again in %d ms",
		WIFSIGNALED(status) ? "killed by signal" : "exit status",
		WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status),
		s->shell_fails, delay);
	if (s->shell_fails >= ALARM_FAILS) {
		wlr_scene_node_set_enabled(&s->alarm->node, true);
	}
	wl_event_source_timer_update(s->shell_timer, delay);
}

/* --- protocol ------------------------------------------------------------------- */

static void handle_destroy(struct wl_client *c, struct wl_resource *r) {
	wl_resource_destroy(r);
}

static void handle_close_active(struct wl_client *c, struct wl_resource *r) {
	struct server *s = wl_resource_get_user_data(r);
	if (s->active) {
		app_close(s->active);
	}
}

static void handle_focus_app(struct wl_client *c, struct wl_resource *r) {
	struct server *s = wl_resource_get_user_data(r);
	if (s->active) {
		focus_app(s, s->active);
	}
}

static void handle_quit(struct wl_client *c, struct wl_resource *r) {
	struct server *s = wl_resource_get_user_data(r);
	wlr_log(WLR_INFO, "shell: quit_session");
	wl_display_terminate(s->display);
}

static void handle_get_outputs(struct wl_client *c, struct wl_resource *r) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		struct wlr_output *w = o->wlr;
		char modes[2048];
		int used = 0;
		struct wlr_output_mode *m;
		wl_list_for_each(m, &w->modes, link) {
			used += snprintf(modes + used, sizeof(modes) - used, "%s%dx%d@%d%s",
				used ? "," : "", m->width, m->height, m->refresh,
				m->preferred ? "*" : "");
			if (used >= (int)sizeof(modes)) break;
		}
		zrn_xmb_manager_v1_send_output_info(r, w->name, w->make ? w->make : "",
			w->model ? w->model : "", w->current_mode ? w->current_mode->width : 0,
			w->current_mode ? w->current_mode->height : 0,
			w->current_mode ? w->current_mode->refresh : 0,
			(uint32_t)(w->transform * 90), modes,
			!display_primary() ? 0 : !strcmp(w->name, display_primary()));
	}
	zrn_xmb_manager_v1_send_outputs_done(r);
}

static void handle_set_display(struct wl_client *c, struct wl_resource *r,
				const char *name, const char *mode, uint32_t rotation, uint32_t primary) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	bool known = false;
	struct output *o;
	wl_list_for_each(o, &s->outputs, link) {
		known = !strcmp(o->wlr->name, name);
		if (known) break;
	}
	if (!known) {
		return;
	}
	bool only_primary = !strcmp(mode, "keep") && rotation == 360;
	display_set(name, mode, rotation == 360 ? -1 : (int)rotation, (int)primary);
	if (only_primary) {
		output_plan_soon(s); /* plan() moves the apps to the new primary */
	} else {
		output_reapply(s, name);
	}
	struct wl_resource *res;
	wl_resource_for_each(res, &s->shell_resources) {
		zrn_xmb_manager_v1_send_display_changed(res);
	}
}

static void send_tiles_changed(struct server *s) {
	struct wl_resource *res;
	wl_resource_for_each(res, &s->shell_resources)
		zrn_xmb_manager_v1_send_tiles_changed(res);
}

static void handle_get_secondaries(struct wl_client *c, struct wl_resource *r) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct output *o;
	wl_list_for_each(o, &s->outputs, link)
		if (o->in_layout && !output_is_primary(s, o))
			zrn_xmb_manager_v1_send_secondary_info(r, o->wlr->name);
	zrn_xmb_manager_v1_send_secondaries_done(r);
}

static void handle_tile_next(struct wl_client *c, struct wl_resource *r,
		const char *name) {
	(void)c, (void)r;
	struct server *s = wl_resource_get_user_data(r);
	struct output *o = output_by_name(s, name);
	if (o && o->in_layout)
		snprintf(s->next_output, sizeof(s->next_output), "%s", name);
}

static void handle_tile_assign(struct wl_client *c, struct wl_resource *r,
		const char *name, const char *aid, uint32_t assign) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	if (!output_by_name(s, name) || !aid || !*aid)
		return;
	if (assign == 1 || assign == 2)
		tile_assign(name, aid, assign == 1);
	if (assign == 1) {
		struct app *a;
		wl_list_for_each(a, &s->all_apps, all_link)
			if (a->mapped && !a->unmanaged && !strcmp(app_id(a), aid) &&
					(!a->output || strcmp(a->output->wlr->name, name))) {
				struct output *o = output_by_name(s, name);
				if (o)
					tile_move_app(s, a, o);
				break;
			}
	}
	send_tiles_changed(s);
}

static void handle_get_primary(struct wl_client *c, struct wl_resource *r) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct output *o;
	wl_list_for_each(o, &s->outputs, link)
		if (o->in_layout && output_is_primary(s, o)) {
			zrn_xmb_manager_v1_send_primary_info(r, o->wlr->name);
			break;
		}
}

static struct app *app_by_serial(struct server *s, uint32_t serial) {
	struct app *a;
	wl_list_for_each(a, &s->all_apps, all_link)
		if (a->serial == serial)
			return a;
	return NULL;
}

static void tile_resize_app(struct server *s, struct app *a, uint32_t mode) {
	if (!a || !a->output || a->unmanaged || a->fullscreen ||
			(output_is_primary(s, a->output) && !a->tile_explicit))
		return;
	double frac = mode == 1 ? 0.5 : mode == 2 ? 2.0 / 3.0 :
		mode == 3 ? 1.0 / 3.0 : 1.0;
	log_line("resize %s mode=%u (was solo=%.3f)", app_id(a) && *app_id(a) ? app_id(a) : "(no app id)", mode, a->solo_frac);
	/* Every window of this app shares one tile, so resize the group. */
	struct app *b;
	wl_list_for_each(b, &s->all_apps, all_link)
		if (b->output == a->output && !strcmp(app_id(b) ? app_id(b) : "", app_id(a) ? app_id(a) : ""))
			b->solo_frac = frac;
	app_layout(a);
}

static void handle_tile_resize_active(struct wl_client *c, struct wl_resource *r,
		uint32_t mode) {
	(void)c, (void)r;
	struct server *s = wl_resource_get_user_data(r);
	tile_resize_app(s, s->active, mode);
}

static void handle_get_apps(struct wl_client *c, struct wl_resource *r) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct app *a;
	wl_list_for_each(a, &s->apps, link) {
		const char *id = app_id(a), *title = app_title(a);
		zrn_xmb_manager_v1_send_app_info(r, a->serial,
			id && *id ? id : "", title && *title ? title : "",
			a->output ? a->output->wlr->name : "");
	}
	zrn_xmb_manager_v1_send_apps_done(r);
}

static void handle_close_app(struct wl_client *c, struct wl_resource *r,
		uint32_t serial) {
	(void)c, (void)r;
	struct server *s = wl_resource_get_user_data(r);
	struct app *a = app_by_serial(s, serial);
	if (a && a->mapped)
		app_close(a);
}

static void handle_tile_move_serial(struct wl_client *c, struct wl_resource *r,
		uint32_t serial, const char *name) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct app *a = app_by_serial(s, serial);
	struct output *o = output_by_name(s, name);
	if (!a || !a->mapped || !o || !o->in_layout)
		return;
	tile_move_app(s, a, o);
	send_tiles_changed(s);
}

static void handle_tile_resize_serial(struct wl_client *c, struct wl_resource *r,
		uint32_t serial, uint32_t mode) {
	(void)c, (void)r;
	struct server *s = wl_resource_get_user_data(r);
	tile_resize_app(s, app_by_serial(s, serial), mode);
}

static void handle_tile_shift_serial(struct wl_client *c, struct wl_resource *r,
		uint32_t serial, uint32_t dir) {
	(void)c, (void)r;
	struct server *s = wl_resource_get_user_data(r);
	tile_shift_app(s, app_by_serial(s, serial), dir);
}

static void handle_tile_move_active(struct wl_client *c, struct wl_resource *r,
		const char *name) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct output *o = output_by_name(s, name);
	if (!o || !o->in_layout || !s->active)
		return;
	tile_move_app(s, s->active, o);
	send_tiles_changed(s);
}

static bool same_id(const char *a, const char *b) {
	return a && *a && b && !strcasecmp(a, b);
}

/* Only whole ids count: a title, or part of one, may name any other app. */
static void handle_focus_matching(struct wl_client *c, struct wl_resource *r,
		const char *wm_class, const char *id) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct app *match = NULL, *a;
	wl_list_for_each(a, &s->apps, link) {
		if (a->mapped && (same_id(app_id(a), wm_class) || same_id(app_id(a), id))) {
			match = a;
			break;
		}
	}
	if (match) {
		if (s->menu_shown)
			shell_menu_toggle(s);
		focus_app(s, match);
		zrn_xmb_manager_v1_send_focus_result(r, 1);
	} else {
		zrn_xmb_manager_v1_send_focus_result(r, 0);
	}
}

static const struct zrn_xmb_manager_v1_interface impl = {
	.destroy = handle_destroy,
	.close_active = handle_close_active,
	.focus_app = handle_focus_app,
	.quit_session = handle_quit,
	.get_outputs = handle_get_outputs,
	.set_display = handle_set_display,
	.get_secondaries = handle_get_secondaries,
	.get_primary = handle_get_primary,
	.tile_next = handle_tile_next,
	.tile_assign = handle_tile_assign,
	.tile_move_active = handle_tile_move_active,
	.tile_resize_active = handle_tile_resize_active,
	.get_apps = handle_get_apps,
	.close_app = handle_close_app,
	.tile_move_serial = handle_tile_move_serial,
	.tile_resize_serial = handle_tile_resize_serial,
	.tile_shift_serial = handle_tile_shift_serial,
	.focus_matching = handle_focus_matching,
};

static void on_resource_destroy(struct wl_resource *r) {
	wl_list_remove(wl_resource_get_link(r));
}

static void on_bind(struct wl_client *client, void *data, uint32_t version,
		uint32_t id) {
	struct server *s = data;
	struct wl_resource *r = wl_resource_create(client,
		&zrn_xmb_manager_v1_interface, version, id);
	if (!r) {
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(r, &impl, s, on_resource_destroy);
	wl_list_insert(&s->shell_resources, wl_resource_get_link(r));
	zrn_xmb_manager_v1_send_app_state(r, s->sent_running, s->sent_app_id,
		s->sent_title, s->sent_output);
	wlr_scene_node_set_enabled(&s->alarm->node, false);
}

void shell_menu_toggle(struct server *s) {
	struct wl_resource *r;
	wl_resource_for_each(r, &s->shell_resources) {
		zrn_xmb_manager_v1_send_menu_toggle(r);
	}
}

/* Copy, never NULL, cut to a length that fits a Wayland message and does not
 * end in the middle of a UTF-8 character. */
static char *copy(const char *str) {
	char *c = strndup(str ? str : "", 1024);
	size_t n = c ? strlen(c) : 0;
	if (n == 1024) {
		while (n > 0 && (str[n] & 0xc0) == 0x80) {
			n--;
		}
		c[n] = '\0';
	}
	return c;
}

void shell_send_state(struct server *s) {
	uint32_t running = wl_list_length(&s->apps);
	char *id = copy(s->active ? app_id(s->active) : NULL);
	char *title = copy(s->active ? app_title(s->active) : NULL);
	char *output = copy(s->active && s->active->output ? s->active->output->wlr->name : NULL);
	if (!id || !title || !output || (running == s->sent_running &&
			!strcmp(id, s->sent_app_id) && !strcmp(title, s->sent_title) &&
			!strcmp(output, s->sent_output))) {
		free(id);
		free(title);
		free(output);
		return;
	}
	free(s->sent_app_id);
	free(s->sent_title);
	free(s->sent_output);
	s->sent_running = running;
	s->sent_app_id = id;
	s->sent_title = title;
	s->sent_output = output;
	struct wl_resource *r;
	wl_resource_for_each(r, &s->shell_resources) {
		zrn_xmb_manager_v1_send_app_state(r, running, id, title, output);
	}
}

void shell_init(struct server *s) {
	wl_list_init(&s->shell_resources);
	s->sent_app_id = strdup("");
	s->sent_title = strdup("");
	s->sent_output = strdup("");
	s->shell_timer = wl_event_loop_add_timer(s->loop, on_restart, s);
	s->shell_global = wl_global_create(s->display,
		&zrn_xmb_manager_v1_interface, 6, s, on_bind);
}

void shell_finish(struct server *s) {
	wl_event_source_remove(s->shell_timer);
	if (s->shell_pid > 0) {
		kill(-s->shell_pid, SIGTERM); /* it leads its own process group */
	}
	free(s->sent_app_id);
	free(s->sent_title);
}
