/* Tiling assignments, see tile.h. Plain "<display>.assign = <app id>"
 * lines, like display.conf. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <wlr/util/log.h>

#include "tile.h"

static struct tile_pref *prefs;
static int n_prefs, cap_prefs;

static char *conf_path(void) {
	const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	char *p = malloc(4096);
	if (!p) return NULL;
	if (xdg && *xdg) {
		snprintf(p, 4096, "%s/zrn-xmb/tiles.conf", xdg);
	} else if (home && *home) {
		snprintf(p, 4096, "%s/.config/zrn-xmb/tiles.conf", home);
	} else {
		free(p);
		return NULL;
	}
	return p;
}

static struct tile_pref *entry(const char *name, bool create) {
	for (int i = 0; i < n_prefs; i++)
		if (!strcmp(prefs[i].name, name)) return &prefs[i];
	if (!create) return NULL;
	if (n_prefs == cap_prefs) {
		cap_prefs = cap_prefs ? cap_prefs * 2 : 8;
		prefs = realloc(prefs, cap_prefs * sizeof(*prefs));
	}
	memset(&prefs[n_prefs], 0, sizeof(*prefs));
	prefs[n_prefs].name = strdup(name);
	return &prefs[n_prefs++];
}

static char *trim(char *p) {
	while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
	char *end = p + strlen(p);
	while (end > p && (end[-1] == ' ' || end[-1] == '\t' ||
			end[-1] == '\r' || end[-1] == '\n')) *--end = '\0';
	return p;
}

static bool has_assign(const struct tile_pref *p, const char *id) {
	for (int i = 0; i < p->n_assign; i++)
		if (!strcmp(p->assign[i], id)) return true;
	return false;
}

static void add_assign(struct tile_pref *e, const char *id) {
	if (has_assign(e, id)) return;
	if (e->n_assign == e->cap_assign) {
		e->cap_assign = e->cap_assign ? e->cap_assign * 2 : 8;
		e->assign = realloc(e->assign, e->cap_assign * sizeof(*e->assign));
	}
	e->assign[e->n_assign++] = strdup(id);
}

void tile_init(void) {
	char *path = conf_path();
	FILE *f = path ? fopen(path, "re") : NULL;
	free(path);
	if (!f) return;
	char *line = NULL; size_t cap = 0;
	while (getline(&line, &cap, f) >= 0) {
		char *p = trim(line), *eq = strchr(p, '=');
		if (*p == '#' || *p == '\0' || !eq) continue;
		*eq = '\0';
		char *key = trim(p), *val = trim(eq + 1), *dot = strrchr(key, '.');
		if (!dot || strcmp(dot + 1, "assign") || !*val) continue;
		*dot = '\0';
		struct tile_pref *e = entry(key, true);
		if (e) add_assign(e, val);
	}
	free(line); fclose(f);
}

static void tile_save(void) {
	char *path = conf_path();
	if (!path) return;
	char *dir = strrchr(path, '/');
	if (dir) {
		*dir = '\0';
		/* mkdir -p: $XDG_CONFIG_HOME itself may not exist yet. */
		for (char *q = path; *q; q++)
			if (*q == '/' && q != path) {
				*q = '\0';
				mkdir(path, 0700);
				*q = '/';
			}
		mkdir(path, 0700);
		*dir = '/';
	}
	FILE *f = fopen(path, "we");
	if (!f) {
		wlr_log_errno(WLR_ERROR, "tile: cannot write %s", path);
		free(path);
		return;
	}
	fprintf(f, "# XMB tiling only: apps pinned to a secondary display.\n"
		"# Changed from the menu. Other desktop environments keep\n"
		"# their own settings.\n");
	for (int i = 0; i < n_prefs; i++)
		for (int j = 0; j < prefs[i].n_assign; j++)
			fprintf(f, "%s.assign = %s\n", prefs[i].name, prefs[i].assign[j]);
	fclose(f); free(path);
}

void tile_finish(void) {
	for (int i = 0; i < n_prefs; i++) {
		free(prefs[i].name);
		for (int j = 0; j < prefs[i].n_assign; j++) free(prefs[i].assign[j]);
		free(prefs[i].assign);
	}
	free(prefs);
	prefs = NULL; n_prefs = cap_prefs = 0;
}

bool tile_assigned(const char *name, const char *app_id) {
	struct tile_pref *p = NULL;
	for (int i = 0; i < n_prefs; i++)
		if (!strcmp(prefs[i].name, name)) p = &prefs[i];
	return p && app_id && has_assign(p, app_id);
}

bool tile_assign(const char *name, const char *app_id, bool assign) {
	if (!name || !app_id || !*app_id) return false;
	struct tile_pref *e = entry(name, true);
	if (!e || assign == has_assign(e, app_id)) return false;
	if (!assign) {
		for (int i = 0; i < e->n_assign; i++) {
			if (!strcmp(e->assign[i], app_id)) {
				free(e->assign[i]);
				memmove(&e->assign[i], &e->assign[i + 1],
					(e->n_assign - i - 1) * sizeof(*e->assign));
				e->n_assign--;
				break;
			}
		}
	} else {
		add_assign(e, app_id);
	}
	tile_save();
	return true;
}

const char *tile_output_for(const char *app_id) {
	if (!app_id || !*app_id) return NULL;
	for (int i = 0; i < n_prefs; i++)
		if (has_assign(&prefs[i], app_id)) return prefs[i].name;
	return NULL;
}

/* Split area into n boxes, in reading order, filling the whole area:
 * 1 fills it, 2 sit side by side, 3 is one across the top and two
 * below, 4 are quarters, then rows of ceil(sqrt(n)) apps each (the
 * extra apps go in the last rows, so no row is ever short). Each
 * row is divided equally across the full width and each row gets an
 * equal share of the height, so no space is left unused. TILE_GAP
 * at the edges and between boxes. */
int tile_compute(const struct wlr_box *area, int n, struct wlr_box *out) {
	if (!area || !out || n <= 0 || area->width <= 0 || area->height <= 0)
		return 0;
	int gap = TILE_GAP;
	int max_gap = (area->width < area->height ? area->width : area->height) / 4;
	if (gap > max_gap) gap = max_gap;
	int x0 = area->x + gap, y0 = area->y + gap;
	int w = area->width - 2 * gap, h = area->height - 2 * gap;
	if (w <= 0 || h <= 0) return 0;
	int cols = 1;
	while (cols * cols < n) cols++;
	int rows = (n + cols - 1) / cols;
	int rh = (h - gap * (rows - 1)) / rows;
	int rem_h = h - gap * (rows - 1) - rh * rows;
	int idx = 0;
	for (int row = 0; row < rows; row++) {
		/* Last rows take the extra apps, so 3 is 1 over 2. */
		int in_row = n / rows + (row >= rows - (n % rows) && n % rows ? 1 : 0);
		int cw = (w - gap * (in_row - 1)) / in_row;
		int rem_w = w - gap * (in_row - 1) - cw * in_row;
		for (int col = 0; col < in_row; col++) {
			out[idx++] = (struct wlr_box){
				x0 + col * (cw + gap),
				y0 + row * (rh + gap),
				cw + (col == in_row - 1 ? rem_w : 0),
				rh + (row == rows - 1 ? rem_h : 0)};
		}
	}
	return idx;
}
