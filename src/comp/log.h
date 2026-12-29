/* Persistent diagnostic log for the compositor's placement and
 * tiling decisions. One line per event, appended to
 * $XDG_STATE_HOME/zrn-xmb/zrn-xmb.log (falling back to
 * ~/.local/state/zrn-xmb/zrn-xmb.log), so what the compositor did
 * can be read after the fact instead of only in a live terminal.
 * Best effort: a failure to open or write never blocks placement. */
#ifndef ZRN_XMB_COMP_LOG_H
#define ZRN_XMB_COMP_LOG_H

#include <stdarg.h>

void log_line(const char *fmt, ...);

#endif
