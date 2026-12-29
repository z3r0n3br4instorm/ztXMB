/* Unit test for tile.c: no backend, no display. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wlr/util/box.h>

#include "../tile.h"

static int failures;
#define CHECK(c) do { if (!(c)) { failures++; \
	printf("FAIL %s:%d: %s\n", __func__, __LINE__, #c); } } while (0)

static void test_compute(void) {
	struct wlr_box area = {0, 0, 1920, 1080}, out[9];
	int n = tile_compute(&area, 1, out);
	CHECK(n == 1 && out[0].x == TILE_GAP && out[0].y == TILE_GAP &&
		out[0].width == 1920 - 2 * TILE_GAP &&
		out[0].height == 1080 - 2 * TILE_GAP);
	/* Two apps: side by side, full height, one gap between them. */
	n = tile_compute(&area, 2, out);
	CHECK(n == 2 && out[0].height == out[1].height &&
		out[0].x + out[0].width + TILE_GAP == out[1].x &&
		out[0].width == out[1].width);
	/* Three: one across the top, two below. Four: quarters. */
	CHECK(tile_compute(&area, 3, out) == 3);
	CHECK(out[0].x == TILE_GAP && out[0].y == TILE_GAP);
	CHECK(out[0].width == 1920 - 2 * TILE_GAP);
	CHECK(out[0].y + out[0].height + TILE_GAP == out[1].y);
	CHECK(out[1].x == TILE_GAP && out[1].width == out[2].width &&
	      out[1].y == out[2].y && out[1].height == out[2].height);
	CHECK(out[1].x + out[1].width + TILE_GAP == out[2].x);
	CHECK(tile_compute(&area, 4, out) == 4);
	CHECK(out[0].width == out[1].width && out[0].height == out[2].height &&
	      out[0].x + out[0].width + TILE_GAP == out[1].x &&
	      out[0].y + out[0].height + TILE_GAP == out[2].y);
	/* No overlaps and inside the area for 3-9, and every row spans
	 * the full width, so no space is left unused. */
	for (n = 3; n <= 9; n++) {
		CHECK(tile_compute(&area, n, out) == n);
		for (int i = 0; i < n; i++) {
			CHECK(out[i].x >= TILE_GAP && out[i].y >= TILE_GAP);
			CHECK(out[i].x + out[i].width <= 1920 - TILE_GAP);
			CHECK(out[i].y + out[i].height <= 1080 - TILE_GAP);
			for (int j = i + 1; j < n; j++)
				CHECK(out[i].x + out[i].width <= out[j].x ||
					out[j].x + out[j].width <= out[i].x ||
					out[i].y + out[i].height <= out[j].y ||
					out[j].y + out[j].height <= out[i].y);
		}
	}
	/* Nine: 3x3, cells equal to within the remainder pixels. */
	CHECK(tile_compute(&area, 9, out) == 9);
	for (int i = 1; i < 9; i++) {
		CHECK(abs(out[i].width - out[0].width) <= 1);
		CHECK(abs(out[i].height - out[0].height) <= 1);
	}
	CHECK(tile_compute(&area, 0, out) == 0);
	CHECK(tile_compute(&area, -1, out) == 0);
	struct wlr_box empty = {0, 0, 0, 1080};
	CHECK(tile_compute(&empty, 2, out) == 0);
}

static void test_assign(void) {
	tile_init();
	CHECK(!tile_assigned("HDMI-A-1", "firefox"));
	CHECK(tile_assign("HDMI-A-1", "firefox", true));
	CHECK(tile_assigned("HDMI-A-1", "firefox"));
	CHECK(!tile_assign("HDMI-A-1", "firefox", true));
	CHECK(tile_output_for("firefox") && !strcmp(tile_output_for("firefox"), "HDMI-A-1"));
	CHECK(tile_assign("DP-1", "firefox", true));
	CHECK(tile_assigned("DP-1", "firefox"));
	CHECK(tile_assign("DP-1", "firefox", false));
	CHECK(!tile_assigned("DP-1", "firefox"));
	CHECK(!tile_assign("DP-1", "firefox", false));
	CHECK(!tile_assign("DP-1", "", true));
	tile_finish();
}

int main(void) {
	test_compute();
	test_assign();
	if (failures) {
		printf("%d failures\n", failures);
		return 1;
	}
	printf("tile: all ok\n");
	return 0;
}
