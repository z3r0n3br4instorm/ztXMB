/* Full-screen pages between the two lines of a dialog: the list with check
 * marks ("Copy Multiple"), the progress of long work, and text entry. There is
 * one at a time; a dialog may stand in front of it. */
#ifndef ZRN_XMB_PAGES_H
#define ZRN_XMB_PAGES_H
#include "app.h"

bool page_open(void);
void page_close(void);          /* without calling anything */

/* ---- list with check marks ---- */
typedef struct {
    char *name, *info, *note;   /* title, second column, remark; the last two may be NULL */
    char *arg;                  /* for the caller */
    bool on;
    double changed;             /* when the mark was set or cleared */
} SelectRow;
/* Called for OK only, after the page has been closed. rows: SelectRow* */
typedef void (*SelectDone)(const GPtrArray *rows, const char *arg);
/* need_one: OK does nothing while no row is marked. */
void select_begin(const char *title, bool need_one, SelectDone done, const char *arg);
void select_add(const char *name, const char *info, const char *note, const char *arg, bool on);
/* cursor: arg of the row to begin with, or NULL. unasked: it opens by itself;
 * keys pressed at that moment are not meant for it. */
void select_show(const char *cursor, bool unasked);

/* That list is open, begun with these two. */
bool select_is(SelectDone done, const char *arg);

/* ---- one of several, or only a text (no rows) ---- */
/* The page stays until another one is opened. arg: of the row, NULL without rows. */
typedef void (*ChoiceDone)(const char *arg);
/* back: circle; NULL: there is no way back. */
void choice_begin(const char *title, const char *text, ChoiceDone done, void (*back)(void));
void choice_add(const char *name, const char *info, const char *note, const char *arg);
void choice_show(const char *cursor);   /* arg of the row to begin with, or NULL */

/* ---- progress ---- */
/* cancel is called for circle; NULL: it cannot be cancelled (any more). */
void progress_show(const char *text, void (*cancel)(void));
/* part 0..1, or less than 0 when the end is not known. */
void progress_update(float part, const char *status);

/* ---- text entry ---- */
typedef void (*TextDone)(const char *text, const char *arg);
void text_show(const char *title, const char *initial, TextDone done, const char *arg);
void address_show(const char *title, const char *initial, TextDone done, const char *arg); /* of a server */
/* Start-menu style app search with auto-toggling PS3 OSK. Does nothing while
 * anything else is open: a page there would be lost. */
void search_show(void);
void search_toggle(void);       /* Opens it, or closes it; other pages stay */
void search_apps_changed(void); /* apps_all() is another list now */
void search_move(int dir); /* Move selection in search results (dir = -1 up, +1 down) */
void search_launch(void); /* Launch the highlighted app in search results */
/* For the text page just opened: dots instead of letters; what circle does. */
void text_secret(void);
void text_back(void (*back)(void));
typedef enum {
    EDIT_TEXT, EDIT_OK, EDIT_CANCEL, EDIT_BACKSPACE, EDIT_DELETE, EDIT_LEFT, EDIT_RIGHT, EDIT_HOME, EDIT_END
} EditKey;
bool page_wants_text(void);     /* a keyboard types into it */
void page_type(EditKey k, const char *text);

/* ---- date and time picker (native PS3 Clock widget) ---- */
typedef void (*ClockDone)(int year, int month, int day, int hour, int minute);
void clock_show(const char *title, int year, int month, int day, int hour, int minute,
                ClockDone done);

/* ---- for ui.c ---- */
void page_button(Button b, bool repeat);
void page_click(int kind, int index);
void page_step(float dt);
void page_hidden(void);         /* a program is in front now */
/* How far the page hides the menu, 0..1. */
float page_covers(void);
void page_draw(float alpha);
#endif
