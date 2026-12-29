/* Tiling. Secondary displays tile by default -- one app fills the
 * display, two sit side by side, three is one over two, four are
 * quarters, then rows of ceil(sqrt(n)) apps. The primary keeps its
 * one-app-at-a-time behaviour unless an app is explicitly put
 * there (Move to primary). Fullscreen apps and dialogs never tile.
 *
 * Which app belongs on which display is stored XMB-only in
 * ~/.config/zrn-xmb/tiles.conf, like display.conf. */
#ifndef ZRN_XMB_COMP_TILE_H
#define ZRN_XMB_COMP_TILE_H

#include <stdbool.h>
#include <wlr/util/box.h>

#define TILE_GAP 8 /* px between tiles, and at the edges */

struct tile_pref {
	char *name;
	char **assign; /* app ids that belong on this display */
	int n_assign, cap_assign;
};

void tile_init(void);
void tile_finish(void);
bool tile_assigned(const char *name, const char *app_id);
bool tile_assign(const char *name, const char *app_id, bool assign);
const char *tile_output_for(const char *app_id); /* NULL = no assignment */
/* Split `area` into `n` boxes in reading order, filling it: one
 * fills, two side by side, three is one over two, four are quarters,
 * then rows of ceil(sqrt(n)) apps. Pure: unit-tested without a
 * backend. */
int tile_compute(const struct wlr_box *area, int n, struct wlr_box *out);

#endif
