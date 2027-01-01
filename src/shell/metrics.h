/* Every layout, timing and colour value of the shell lives here.
 *
 * Lengths are in pixels of a 1920x1080 reference screen and are multiplied by
 * the output scale (min(w/1920, h/1080)). FX_ values are fractions of
 * the output width. The comments say where a value comes from: [measured] is
 * system software 4.92, see docs/xmb-spec.md, and decides; [video] is a
 * 1080p60 capture of system software 2.50, for looks and for checking: with
 * the values of test/metrics-2.50.json the menu has to lie on its pictures.
 *
 * These are defaults: they are read through the global M, and an asset
 * directory may override any of them by name in layout/shell-metrics.json. */
#ifndef ZRN_XMB_METRICS_H
#define ZRN_XMB_METRICS_H

#define SPARKLES 150

#define METRICS(X) \
    /* ---- cross ---- [measured: spec 2.1 to 2.3] */ \
    X(FX_CROSS,       0.29427f) /* 565 px: selected category and its items */ \
    X(CAT_Y,             280.0f) /* centre of the selected category icon */ \
    X(CAT_Y_REST,        290.0f) /* centre of the others */ \
    X(CAT_STEP,          200.0f) /* distance between categories */ \
    X(CAT_PUSH,           10.0f) /* extra beside the selected one */ \
    X(CAT_ICON,          112.0f) /* unselected category icon */ \
    X(CAT_ICON_SEL,      159.0f) /* selected category icon */ \
    X(CAT_LABEL_Y,       359.0f) /* baseline of the category name */ \
    X(CAT_ALPHA,          0.70f) /* unselected category opacity */ \
    X(ITEM_Y,            505.0f) /* centre of the selected row */ \
    X(ITEM_STEP,          80.0f) /* between unselected rows */ \
    X(ITEM_GAP,          175.0f) /* selected row to the next one */ \
    X(ITEM_ABOVE,        385.0f) /* to the row above the category icons */ \
    X(ITEM_ICON_SEL,     194.0f) /* 128 px textures fill the width of the box 194x128 [2.50 video, film of 4.92] */ \
    X(ITEM_SMALL,         0.42f) /* unselected icons */ \
    X(ITEM_SMALL_WIDE,    0.42f) \
    X(ITEM_ICON_SET,      81.0f) /* rows inside a settings category [measured] */ \
    X(ITEM_PHOTO_W,      194.0f) /* box of all others [measured] */ \
    X(ITEM_PHOTO_H,      194.0f) \
    X(ITEM_ICON_APP,     128.0f) /* app logos: they have no empty margin [our choice] */ \
    X(ITEM_LOADING,       90.0f) /* sign for a loading picture [measured] */ \
    X(ITEM_AWAY_ALPHA,     0.4f) /* icon of a game whose drive is missing */ \
    X(ITEM_WIDE_W,       320.0f) /* games, videos [measured] */ \
    X(ITEM_WIDE_H,       176.0f) \
    X(PICTURE_FADE_S,     0.40f) /* new pictures fade in [measured] */ \
    /* Icon centre to the start of the title [measured: spec 2.3] */ \
    X(ITEM_TEXT_DX,      116.0f) \
    X(ITEM_TEXT_DX_SET,   80.0f) \
    X(ITEM_TEXT_DX_PHOTO, 142.0f) \
    X(ITEM_TEXT_DX_WIDE, 196.0f) \
    X(ITEM_ALPHA,         0.45f) /* text of unselected rows */ \
    /* Baselines below the row centre: line boxes 5 above, 18 below and at the \
     * centre, with the line height of the font [measured: spec 2.3, 2.5]. */ \
    X(ITEM_BASE,           6.0f) /* title */ \
    X(ITEM_SUB_BASE,      35.0f) /* second line */ \
    X(ITEM_VALUE_BASE,     7.0f) \
    X(ITEM_TITLE_W,      964.0f) \
    X(ITEM_SUB_W,        900.0f) \
    X(ITEM_SET_W,       1189.0f) /* both lines of a settings row */ \
    X(VALUE_DX,          735.0f) /* value column from the icon centre [measured] */ \
    X(FX_TEXT_END,      0.9500f) /* 1824 px: the 1728x972 safe area */ \
    /* ---- sub-menus ---- */ \
    /* The menu moves left per level, half a step more beyond the first \
     * [measured: spec 2a]. */ \
    X(LEVEL_SHIFT,       262.0f) \
    X(LEVEL_SHIFT_PHOTO, 278.0f) \
    X(LEVEL_SHIFT_WIDE,  360.0f) /* video, game, network */ \
    X(LEVEL_BEYOND,       0.50f) \
    X(LEVEL_LIST_DX,      60.0f) /* columns stand this much further right ... */ \
    X(LEVEL_HOME_DX,       0.0f) /* ... but not the four of home_column() */ \
    X(LEVEL_BACK,         0.60f) /* rows beside a parent go back by this part of the shift */ \
    X(SIDE_DX,            0.47f) /* ... and to the right by this */ \
    X(SIDE_GAP,          175.0f) /* parent to the first row below it */ \
    X(PARENT_FADE,        0.15f) /* parents and the rows beside them, per level */ \
    X(SIDE_ALPHA,         0.30f) /* the latter are dim [film of 4.92, +- 0.1] */ \
    X(SIDE_ALPHA_WIDE,    0.10f) /* ... in video, game, network */ \
    X(CAT_BACK_DX,         0.0f) /* the other categories leave with the menu ... */ \
    X(CAT_BACK_UP,         0.0f) \
    X(CAT_BACK_ALPHA,     0.00f) /* ... and vanish */ \
    X(ARROW_AT,           0.76f) /* the way back: arrow left of the column, part of the shift ... */ \
    X(ARROW_AT_HOME,      0.64f) /* ... of those four */ \
    /* System Settings have a layout of their own [film of 4.92, video]. */ \
    X(ARROW_DX_SYSTEM,   121.0f) \
    X(ITEM_TEXT_DX_SYSTEM, 60.0f) \
    X(ARROW,              30.0f) \
    X(PANEL_SHIFT,        0.60f) /* ... and by this part of it for the side panel */ \
    X(PANEL_MENU,         0.40f) /* opacity of the menu beside the panel [measured] */ \
    /* ---- text sizes: Sony's sizes 0..5 [measured: grid entries 18..23] ---- */ \
    X(SHADOW_X,            4.0f) /* of all text [measured, video] */ \
    X(SHADOW_Y,            5.0f) \
    X(SHADOW_SOFT,         1.8f) /* [video] */ \
    X(SHADOW_ALPHA,       0.43f) /* [video] */ \
    /* Light around the selected title: blurred text, times GLOW_GAIN, at a \
     * level that goes up and down [measured; the video shows the same]. */ \
    X(GLOW_SOFT,           5.4f) \
    X(GLOW_GAIN,           4.0f) \
    X(PX_CATEGORY,        21.0f) \
    X(PX_VALUE,           19.0f) /* [measured: third text] */ \
    X(PX_ITEM,            32.0f) \
    X(PX_SUB,             18.0f) \
    X(PX_CLOCK,           26.0f) /* [measured: indicator/clock] */ \
    X(PX_PANEL,           23.0f) /* [measured], times PANEL_NEAR */ \
    X(PX_TITLE,           23.0f) /* [measured: page_infobar/infotext1] */ \
    X(PX_DIALOG,          23.0f) /* [measured: spec 7.2] */ \
    X(PX_HINT,            21.0f) /* [measured: page_btnnavi labels] */ \
    /* ---- status plate [measured: page_xmb_indicator] ---- */ \
    X(STATUS_W,          592.0f) /* [measured] */ \
    X(STATUS_H,           60.0f) \
    X(STATUS_CORNER,       8.0f) \
    X(STATUS_Y,           74.0f) /* top edge */ \
    X(CLOCK_X,          1764.0f) /* right end of the text */ \
    X(CLOCK_Y,           116.0f) /* its baseline */ \
    X(STATUS_ICON,        32.0f) \
    X(STATUS_ICON_X1,   1388.0f) /* network, in the avatar's place [our choice] */ \
    X(STATUS_ICON_X2,   1422.0f) /* battery, in the place of the friends online */ \
    X(STATUS_ICON_Y,     104.0f) /* centre of icons and dial [measured] */ \
    X(DIAL_X,           1790.0f) \
    X(DIAL,               36.0f) \
    X(DIAL_SHADOW,        46.0f) \
    X(DIAL_HAND_W,         8.0f) \
    /* ---- side panel (options, settings values) ---- */ \
    /* [measured: spec 7.1]; the panel stands nearer to the camera, all its \
     * lengths are enlarged by PANEL_NEAR around the screen centre */ \
    X(PANEL_NEAR,        1.1658f) /* 2700 / (2700 - 384) */ \
    X(PANEL_VALUES_X,    300.0f) /* left edge from the centre: settings */ \
    X(PANEL_OPTIONS_X,   360.0f) /* ... options, at most */ \
    X(PANEL_END,          96.0f) /* room right of the longest option */ \
    X(PANEL_TEXT_DX,      15.0f) \
    X(PANEL_ROW,          40.0f) \
    X(PANEL_VALUES_Y,      7.0f) /* settings lists sit this far below the centre */ \
    X(PANEL_VALUES_N,     21.0f) /* rows at once: settings */ \
    X(PANEL_OPTIONS_N,     7.0f) /* rows at once: options */ \
    X(PANEL_BASE,         0.00f) /* opacity of a black base: none [video] */ \
    X(PANEL_FOCUS,        0.00f) /* bar behind the selected row: none [video] */ \
    X(PANEL_LIGHT,        0.30f) /* the light on it [video] */ \
    X(PANEL_PAD,          56.0f) /* slider [estimate] */ \
    /* ---- dialog and wizard [measured: page_infobar, page_btnnavi, \
     * plane_wizard_separation_*] ---- */ \
    X(LINE_TOP,          200.0f) \
    X(LINE_BOTTOM,       880.0f) \
    X(LINE_ALPHA,         0.50f) \
    X(BAR_ICON_X,        130.0f) \
    X(BAR_ICON_Y,        172.0f) \
    X(BAR_ICON,           46.0f) \
    X(BAR_TEXT_X,        163.0f) \
    X(BAR_TEXT_Y,        187.0f) /* baseline */ \
    X(HINT_X1,           735.0f) /* cross */ \
    X(HINT_X2,          1165.0f) /* circle */ \
    X(HINT_Y,            907.0f) /* icon centre */ \
    X(HINT_ICON,          30.0f) \
    X(HINT_TEXT_DX,       25.0f) \
    X(HINT_TEXT_Y,       915.0f) /* baseline */ \
    X(DIALOG_W,         1280.0f) \
    X(DIALOG_GAP,         50.0f) /* text to the buttons */ \
    X(DIALOG_APART,      120.0f) /* between two buttons */ \
    X(DIALOG_TEXT_AT_S,   0.25f) /* the text comes after the lines */ \
    /* ---- on-screen message [measured: page_notification] ---- */ \
    X(NOTE_X,           1280.0f) \
    X(NOTE_Y,             81.0f) \
    X(NOTE_W,            540.0f) \
    X(NOTE_H,            166.0f) /* the form with one text [measured] */ \
    X(NOTE_TEXT_Y,        55.0f) \
    X(NOTE_ICON,          80.0f) \
    X(NOTE_TEXT_W,       410.0f) \
    X(NOTE_S,             5.0f) /* seconds on the screen */ \
    /* ---- list with check marks: "Copy Multiple" ---- \
     * [measured: expage_fcopy_dialog, grid 452, 454]; the columns are ours */ \
    X(SELECT_X,          200.0f) /* centre of the check marks */ \
    X(SELECT_Y,          262.0f) /* centre of the first row */ \
    X(SELECT_ROW,         43.0f) /* [measured] */ \
    X(SELECT_ROWS,        13.0f) /* at once */ \
    X(SELECT_NAME_X,     240.0f) \
    X(SELECT_INFO_X,     690.0f) \
    X(SELECT_INFO_ALONE, 1130.0f) /* when there are no remarks */ \
    X(SELECT_NOTE_X,     850.0f) /* 480 wide: about 55 characters; all of it is below the list */ \
    X(SELECT_END,       1370.0f) \
    X(SELECT_NOTE_Y,     842.0f) /* the whole remark of the row with the cursor */ \
    X(CHOICE_W,          800.0f) \
    X(CHOICE_ROWS,         9.0f) /* at once */ \
    X(SELECT_BUTTON_X,  1500.0f) /* [measured: 1460, for shorter rows] */ \
    X(SELECT_BUTTON_Y,   690.0f) \
    X(SELECT_BUTTON_ROW,  50.0f) \
    X(CHECK_W,            44.0f) /* [measured: picture] */ \
    X(CHECK_H,            36.0f) \
    X(CHECK_S,            0.20f) \
    /* ---- progress [measured: spec 7.4] ---- */ \
    X(BAR_W,             800.0f) \
    X(BAR_H,              20.0f) \
    X(BAR_GAP,            60.0f) /* text to the bar */ \
    X(BAR_LABEL_GAP,      15.0f) \
    X(PX_BAR_LABEL,       21.0f) \
    /* ---- text entry [measured: osk_plugin, grid 2952-2990 and the pictures] ---- */ \
    X(OSK_W,             948.0f) \
    X(OSK_TOP,           284.0f) /* 512 high, in the middle */ \
    X(OSK_HEAD_H,         46.0f) \
    X(OSK_INPUT_H,        59.0f) \
    X(OSK_KEYS_H,        340.0f) \
    X(OSK_SPACE_H,        42.0f) \
    X(OSK_FOOT_H,         24.0f) \
    X(OSK_LEFT,           10.0f) \
    X(OSK_RIGHT,          20.0f) \
    X(OSK_SIDE_W,        200.0f) /* the column of keys */ \
    X(OSK_VEIL,           0.70f) \
    /* ---- motion: durations for ease_rate() ---- */ \
    X(MS_CATEGORY,       200.0f) /* [measured] */ \
    X(MS_ITEM,           200.0f) /* [measured] */ \
    X(MS_DEPTH,          200.0f) /* [measured] */ \
    X(MS_PANEL,          300.0f) /* [measured] */ \
    X(MS_DIALOG,         350.0f) /* [measured]; closing takes 200 */ \
    X(MS_VISIBLE,        300.0f) /* [measured: 200 ms * 1.5] */ \
    X(INTRO_BG_S,          1.2f) /* background fade at start */ \
    X(INTRO_MENU_AT_S,     0.7f) /* menu starts to appear */ \
    X(INTRO_MENU_S,        0.8f) \
    X(BOOT_BG_KEEP,       0.99f) /* black background: what is left of it after 1/60 s ... */ \
    X(BOOT_HOUR_AT_S,      4.0f) /* ... until here, then to the look of the hour ... */ \
    X(BOOT_HOUR_S,         7.5f) /* ... in this time */ \
    X(BOOT_MENU_S,         5.5f) /* menu appears, input unlocked */ \
    X(BOOT_SHORT_S,        2.4f) /* the same without logo assets */ \
    X(GLOW_LOW,           0.30f) \
    X(GLOW_HIGH,          0.68f) \
    X(GLOW_PERIOD_S,       1.2f) /* up and down */ \
    X(KEY_DELAY_MS,         320) /* pad auto-repeat */ \
    X(LAUNCH_FADE_S,      0.24f) /* the menu leaves [measured] */ \
    X(BUSY_X,            830.0f) /* from the centre [measured: page_busy] */ \
    X(BUSY_Y,            436.0f) \
    X(BUSY_SIZE,          36.0f) \
    X(LAUNCH_WAIT_S,      20.0f) /* longest wait for an app window */ \
    /* ---- background ------------------------------------------------------- */ \
    X(WAVE_CENTRE,       -0.10f) /* clip space, + is up */ \
    X(WAVE_DAY,        0.701917f) /* [measured: LINE1 BRIGHTNESS, preset day] */ \
    X(WAVE_NIGHT,          0.90f) /* [measured: the same, preset night] */ \
    X(WAVE_DAWN,        1.12108f) /* [measured: yoake] */ \
    X(WAVE_DUSK,           1.06f) /* [measured: higure] */ \
    X(WAVE_ALPHA,         0.62f) \
    /* 1: larger, fainter particles below 1080 lines, as the firmware does. The
     * pictures night.png and noon.png were made without it. */ \
    X(PARTICLE_HEIGHT_RULE, 1.0f) \
    X(OVERLAY_ALPHA,      0.74f) /* background opacity over a running app */ \
    /* [measured: override/day/BACKGROUND.mnu] hours */ \
    X(NIGHT2DAY_BEGIN,     0.0f) \
    X(NIGHT2DAY_END,   5.16611f) \
    X(DAY2NIGHT_BEGIN,  18.498f) \
    X(DAY2NIGHT_END,  20.3312f) \
    X(NIGHT_LEVEL,        0.42f) /* background brightness at 0:00 ... */ \
    X(NOON_LEVEL,         1.00f) /* ... and at 12:00 */

typedef struct {
#define X(name, def) float name;
    METRICS(X)
#undef X
} Metrics;

extern Metrics M;
void metrics_load(void); /* defaults, then the asset directory's overrides */

/* Month colours, January first. */
#define MONTH_COLOURS { \
    {0.72f, 0.74f, 0.78f}, /* silver     */ \
    {0.86f, 0.68f, 0.16f}, /* gold       */ \
    {0.52f, 0.72f, 0.18f}, /* lime       */ \
    {0.88f, 0.46f, 0.58f}, /* pink       */ \
    {0.14f, 0.56f, 0.22f}, /* green      */ \
    {0.58f, 0.44f, 0.80f}, /* lavender   */ \
    {0.10f, 0.66f, 0.70f}, /* turquoise  */ \
    {0.08f, 0.32f, 0.78f}, /* blue       */ \
    {0.40f, 0.16f, 0.62f}, /* purple     */ \
    {0.84f, 0.52f, 0.10f}, /* amber      */ \
    {0.50f, 0.32f, 0.18f}, /* brown      */ \
    {0.74f, 0.12f, 0.12f}  /* red        */ }

#endif
