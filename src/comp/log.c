/* Persistent diagnostic log. See log.h. */

#include "log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static void make_dirs(const char *dir) {
	char path[4096];
	snprintf(path, sizeof(path), "%s", dir);
	for (char *p = path + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(path, 0775);
			*p = '/';
		}
	}
	mkdir(path, 0775);
}

void log_line(const char *fmt, ...) {
	const char *state = getenv("XDG_STATE_HOME");
	const char *home = getenv("HOME");
	char dir[4096], path[4096];
	if (state && *state)
		snprintf(dir, sizeof(dir), "%s/zrn-xmb", state);
	else if (home && *home)
		snprintf(dir, sizeof(dir), "%s/.local/state/zrn-xmb", home);
	else
		return;
	snprintf(path, sizeof(path), "%s/zrn-xmb.log", dir);

	struct timeval tv;
	gettimeofday(&tv, NULL);
	struct tm tmv;
	localtime_r(&tv.tv_sec, &tmv);
	char stamp[32];
	snprintf(stamp, sizeof(stamp), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
		tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
		tmv.tm_hour, tmv.tm_min, tmv.tm_sec, (int)(tv.tv_usec / 1000));

	make_dirs(dir);
	FILE *f = fopen(path, "a");
	if (!f)
		return;
	fprintf(f, "%s ", stamp);
	va_list ap;
	va_start(ap, fmt);
	vfprintf(f, fmt, ap);
	va_end(ap);
	fputc('\n', f);
	fclose(f);
}
