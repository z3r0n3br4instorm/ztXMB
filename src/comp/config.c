/* "key = value" file. See docs/compositor.md for the keys. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "server.h"

static const struct { const char *key, *def; } commands[CMD_COUNT] = {
	[CMD_VOLUME_UP] = {"volume_up",
		"wpctl set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ 5%+ 2>/dev/null || pactl set-sink-volume @DEFAULT_SINK@ +5%"},
	[CMD_VOLUME_DOWN] = {"volume_down",
		"wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%- 2>/dev/null || pactl set-sink-volume @DEFAULT_SINK@ -5%"},
	[CMD_MUTE] = {"mute",
		"wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle 2>/dev/null || pactl set-sink-mute @DEFAULT_SINK@ toggle"},
	[CMD_MIC_MUTE] = {"mic_mute",
		"wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle 2>/dev/null || pactl set-source-mute @DEFAULT_SOURCE@ toggle"},
	[CMD_BRIGHTNESS_UP] = {"brightness_up", "brightnessctl set 5%+"},
	[CMD_BRIGHTNESS_DOWN] = {"brightness_down",
		"brightnessctl --min-value=1 set 5%-"},
	[CMD_PLAY] = {"media_play", ""},
	[CMD_NEXT] = {"media_next", ""},
	[CMD_PREV] = {"media_prev", ""},
	[CMD_SCREENSHOT_FULL] = {"screenshot_full",
		"mkdir -p ~/Pictures && f=~/Pictures/screenshot-$(date +%Y%m%d-%H%M%S).png && grim \"$f\" && (command -v wl-copy >/dev/null && wl-copy < \"$f\" || true)"},
	[CMD_SCREENSHOT_REGION] = {"screenshot_region",
		"mkdir -p ~/Pictures && f=~/Pictures/screenshot-$(date +%Y%m%d-%H%M%S).png && g=$(slurp -b '#00000066' -c '#ffffffcc' -s '#ffffff22' -w 2) && [ -n \"$g\" ] && grim -g \"$g\" \"$f\" && (command -v wl-copy >/dev/null && wl-copy < \"$f\" || true)"},
};

static char *trim(char *p) {
	while (isspace((unsigned char)*p)) {
		p++;
	}
	char *end = p + strlen(p);
	while (end > p && isspace((unsigned char)end[-1])) {
		*--end = '\0';
	}
	return p;
}

static bool parse_bool(const char *v) {
	return !strcmp(v, "true") || !strcmp(v, "yes") || !strcmp(v, "1") ||
		!strcmp(v, "on");
}

static int parse_int(const char *v, int lo, int hi) {
	long n = strtol(v, NULL, 10);
	return n < lo ? lo : n > hi ? hi : (int)n;
}

static void set(struct config *c, const char *key, const char *v) {
	for (int i = 0; i < CMD_COUNT; i++) {
		if (!strcmp(key, commands[i].key)) {
			free(c->cmd[i]);
			c->cmd[i] = strdup(v);
			return;
		}
	}
	if (!strcmp(key, "tap")) {
		c->tap = parse_bool(v);
	} else if (!strcmp(key, "natural_scroll")) {
		c->natural_scroll = parse_bool(v);
	} else if (!strcmp(key, "log_screen")) {
		c->no_log_screen = !parse_bool(v);
	} else if (!strcmp(key, "window_state")) {
		c->start_maximized = !strcmp(v, "maximized");
	} else if (!strcmp(key, "repeat_rate")) {
		c->repeat_rate = parse_int(v, 0, 1000);
	} else if (!strcmp(key, "repeat_delay")) {
		c->repeat_delay = parse_int(v, 1, 10000);
	} else if (!strcmp(key, "cursor_hide_ms")) {
		c->cursor_hide_ms = parse_int(v, 0, 3600000);
	} else {
		wlr_log(WLR_ERROR, "config: unknown key '%s'", key);
	}
}

static bool load_file(struct config *c, const char *path) {
	FILE *f = fopen(path, "re");
	if (!f) {
		return false;
	}
	wlr_log(WLR_INFO, "config: %s", path);
	char *line = NULL;
	size_t cap = 0;
	while (getline(&line, &cap, f) >= 0) {
		char *p = trim(line);
		char *eq = strchr(p, '=');
		if (*p == '#' || !eq) {
			continue;
		}
		*eq = '\0';
		set(c, trim(p), trim(eq + 1));
	}
	free(line);
	fclose(f);
	return true;
}

static bool is_standalone_pulse(void) {
	FILE *fp = popen("LC_ALL=C pactl info 2>/dev/null", "r");
	if (!fp) {
		return false;
	}
	char line[256];
	bool pa = false;
	while (fgets(line, sizeof(line), fp)) {
		if (strncmp(line, "Server Name:", 12) == 0) {
			pa = strcasecmp(trim(line + 12), "pulseaudio") == 0;
			break;
		}
	}
	pclose(fp);
	return pa;
}

static bool have_cmd(const char *name) {
	const char *path = getenv("PATH");
	if (!path) {
		return false;
	}
	char *copy = strdup(path);
	if (!copy) {
		return false;
	}
	bool found = false;
	for (char *dir = strtok(copy, ":"); dir; dir = strtok(NULL, ":")) {
		char buf[4096];
		snprintf(buf, sizeof(buf), "%s/%s", dir, name);
		if (access(buf, X_OK) == 0) {
			found = true;
			break;
		}
	}
	free(copy);
	return found;
}

void config_load(struct config *c, const char *path) {
	*c = (struct config){
		.tap = true, .natural_scroll = true,
		.repeat_rate = 25, .repeat_delay = 600, .cursor_hide_ms = 3000,
	};
	bool use_pa = is_standalone_pulse() || (!have_cmd("wpctl") && have_cmd("pactl"));
	for (int i = 0; i < CMD_COUNT; i++) {
		c->cmd[i] = strdup(commands[i].def);
	}
	if (use_pa) {
		free(c->cmd[CMD_VOLUME_UP]);
		free(c->cmd[CMD_VOLUME_DOWN]);
		free(c->cmd[CMD_MUTE]);
		free(c->cmd[CMD_MIC_MUTE]);
		c->cmd[CMD_VOLUME_UP] = strdup("pactl set-sink-volume @DEFAULT_SINK@ +5%");
		c->cmd[CMD_VOLUME_DOWN] = strdup("pactl set-sink-volume @DEFAULT_SINK@ -5%");
		c->cmd[CMD_MUTE] = strdup("pactl set-sink-mute @DEFAULT_SINK@ toggle");
		c->cmd[CMD_MIC_MUTE] = strdup("pactl set-source-mute @DEFAULT_SOURCE@ toggle");
	}
	if (path) {
		if (!load_file(c, path)) {
			wlr_log_errno(WLR_ERROR, "config: cannot open %s", path);
		}
		return;
	}
	char buf[4096];
	const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	snprintf(buf, sizeof(buf), "%s%s/zrn-xmb/comp.conf",
		xdg && *xdg ? xdg : home ? home : "",
		xdg && *xdg ? "" : "/.config");
	if (!load_file(c, buf)) {
		load_file(c, "/etc/zrn-xmb/comp.conf");
	}
}

void config_free(struct config *c) {
	for (int i = 0; i < CMD_COUNT; i++) {
		free(c->cmd[i]);
	}
}
