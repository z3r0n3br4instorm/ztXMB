/* Installed applications from .desktop files, and starting programs. */
#ifndef ZRN_XMB_APPS_H
#define ZRN_XMB_APPS_H
#include "ui.h"

typedef enum { COL_PHOTO, COL_MUSIC, COL_VIDEO, COL_GAME, COL_NETWORK, COL_SETTINGS, COL_COUNT } Column;

typedef struct {
    char *id, *name, *comment, *icon, *exec, *path, *file, *categories;
    bool terminal, browser;
    bool picture;                /* icon is a file, wide as those of games */
    Column column;
} DesktopApp;

void apps_scan(void);                         /* on a worker; then rebuilds */
const GPtrArray *apps_all(void);              /* DesktopApp*, by name */
int apps_count(Column c, bool browsers);
void apps_add_browsers(Level *l);
void apps_add_folder(Level *l, Column c);     /* "Applications", when not empty */
void apps_populate(Level *l);                 /* arg = column number */

/* Splits an Exec= value as the Desktop Entry Specification says and expands
 * its field codes; file may be NULL. No shell is involved. g_strfreev. */
char **desktop_exec_argv(const DesktopApp *a, const char *file);

/* Starts a program in its own session, detached from the shell. Shows a
 * message and returns false when it cannot be started. */
bool launch_argv(const char *const *argv, const char *cwd, const char *name);
/* Launches a desktop application (including wrapping Terminal=true apps). */
void apps_launch(const DesktopApp *a);
/* argv of a configurable opener ("mpv --foo") with file appended. */
void open_with(const char *config_key, const char *def, const char *file, const char *name);
#endif
