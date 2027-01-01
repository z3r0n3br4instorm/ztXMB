/* The menu shell: process supervision and the zrn-xmb-v1 protocol. */
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "display.h"
#include "server.h"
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

static bool same_id(const char *a, const char *b) {
	return a && *a && b && *b && !strcasecmp(a, b);
}

static bool same_desktop_id(const char *aid, const char *id) {
	if (same_id(aid, id))
		return true;
	if (!aid || !*aid || !id || !*id)
		return false;
	const char *dot = strrchr(id, '.');
	if (!dot || strlen(dot + 1) < 2)
		return false;
	return !strcasecmp(aid, dot + 1);
}

/* Only whole ids count: a title, or part of one, may name any other app. */
static void handle_focus_matching(struct wl_client *c, struct wl_resource *r,
		const char *wm_class, const char *id) {
	(void)c;
	struct server *s = wl_resource_get_user_data(r);
	struct app *match = NULL, *a;
	wl_list_for_each(a, &s->apps, link) {
		if (a->mapped && (same_id(app_id(a), wm_class) || same_desktop_id(app_id(a), id))) {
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
		s->sent_title);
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
	if (!id || !title || (running == s->sent_running &&
			!strcmp(id, s->sent_app_id) && !strcmp(title, s->sent_title))) {
		free(id);
		free(title);
		return;
	}
	free(s->sent_app_id);
	free(s->sent_title);
	s->sent_running = running;
	s->sent_app_id = id;
	s->sent_title = title;
	struct wl_resource *r;
	wl_resource_for_each(r, &s->shell_resources) {
		zrn_xmb_manager_v1_send_app_state(r, running, id, title);
	}
}

void shell_init(struct server *s) {
	wl_list_init(&s->shell_resources);
	s->sent_app_id = strdup("");
	s->sent_title = strdup("");
	s->shell_timer = wl_event_loop_add_timer(s->loop, on_restart, s);
	s->shell_global = wl_global_create(s->display,
		&zrn_xmb_manager_v1_interface, 3, s, on_bind);
}

void shell_finish(struct server *s) {
	wl_event_source_remove(s->shell_timer);
	if (s->shell_pid > 0) {
		kill(-s->shell_pid, SIGTERM); /* it leads its own process group */
	}
	free(s->sent_app_id);
	free(s->sent_title);
}
