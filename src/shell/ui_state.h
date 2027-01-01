/* Shared by ui.c (state, input) and ui_draw.c (drawing). */
#ifndef ZRN_XMB_UI_STATE_H
#define ZRN_XMB_UI_STATE_H
#include "anim.h"
#include "metrics.h"
#include "ui.h"

typedef struct {
    char *label, *arg;
    bool checked, swatch;
    float r, g, b;
    PanelFn fn;
    int num;
} PanelEntry;

typedef struct {
    char *title;
    GPtrArray *entries;
    int sel;
    bool open, options;  /* options: opened with triangle */
    float fade;          /* 0..1, runs evenly in MS_PANEL */
    Spring show, pos;
    bool slider;
    const char *icon;
    int value, min, step;
    Spring bar;
    PanelFn fn;
} Panel;

typedef enum { DLG_MESSAGE, DLG_CONFIRM, DLG_INFO, DLG_BUSY } DialogKind;

typedef struct {
    DialogKind kind;
    char *title, *body, *yes, *arg;
    const char *icon;
    GPtrArray *lines;  /* key, value, key, value ... */
    int sel;           /* confirm: 0 = yes, 1 = no */
    int scroll;
    bool open;
    double opened, moved;
    Spring show;
    PanelFn fn;
    int num;
} Dialog;

typedef enum { HIT_CATEGORY, HIT_ITEM, HIT_CRUMB, HIT_PANEL, HIT_SLIDER, HIT_DIALOG,
               HIT_ROW, HIT_BUTTON, HIT_KEY /* pages */ } HitKind;
typedef struct { HitKind kind; int index; float x, y, w, h; } Hit;

typedef struct {
    GPtrArray *cats;       /* Level* */
    int cat;
    Spring cat_pos;
    GPtrArray *stack;      /* Level* opened above the category column */
    int depth;             /* open levels; stack may hold one more, leaving */
    Spring depth_pos;
    Spring visible;
    Panel panel;
    Dialog dlg;
    char *launching;
    double launched_at, launch_until;
    double moved_at;       /* last cursor move, restarts the glow pulse */
    Hit hits[96];
    int n_hits;
} UI;

extern UI ui;
Level *ui_level(void);     /* the column that has the focus */
Item *ui_selected(void);
int panel_rows(void);
bool dialog_capturing(void);
#endif
