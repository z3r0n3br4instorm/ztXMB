/* Shared by pages.c (state, input) and pages_draw.c (drawing). */
#ifndef ZRN_XMB_PAGES_STATE_H
#define ZRN_XMB_PAGES_STATE_H
#include "anim.h"
#include "pages.h"

typedef enum { PAGE_SELECT, PAGE_CHOICE, PAGE_PROGRESS, PAGE_TEXT, PAGE_CLOCK } PageKind;
enum { SELECT_ALL, SELECT_NONE, SELECT_OK, SELECT_BUTTONS };

/* The keyboard: rows of ten characters, a column of keys, the space bar. */
#define KEY_COLS 10
#define KEY_ROWS 4
enum { KEY_DELETE, KEY_SHIFT, KEY_SET, KEY_OK };          /* in column KEY_COLS */
#define KEY_INDEX(row, col) ((row) * (KEY_COLS + 1) + (col)) /* row KEY_ROWS: space */

typedef struct {
    PageKind kind;
    bool open;
    Spring show;
    char *title, *arg;
    double opened, moved;   /* moved: restarts the glow */
    double deaf_until;
    /* list */
    GPtrArray *rows;
    int sel, button;        /* button: -1 while the cursor is in the list */
    Spring pos;
    bool need_one, notes;   /* notes: some row has a remark */
    SelectDone select_done;
    /* choice */
    char *question;
    ChoiceDone choice_done;
    void (*back)(void);     /* choice and text entry: circle */
    /* progress */
    float part;
    char *status;
    void (*cancel)(void);
    /* text entry */
    GString *text;
    size_t at;              /* cursor, in bytes */
    int row, col, set;      /* set: letters, signs, accents */
    int shift;              /* 1: for one letter, 2: until it is pressed again */
    bool address;           /* a web address: its signs are among the letters */
    bool secret;
    bool search;            /* app search bar with live filtered results */
    GPtrArray *search_hits; /* DesktopApp* pointers (borrowed from apps_all()) */
    int search_sel;
    TextDone text_done;
    /* clock picker */
    int clk_year, clk_month, clk_day, clk_hour, clk_min; /* hour in 0..23 */
    int clk_field;
    ClockDone clock_done;
} Page;

extern Page page;
int select_marked(void);
void key_label(int row, int col, char out[8]);     /* a character of the keyboard */
const char *key_name(int key);                     /* a key of the last column */
#endif
