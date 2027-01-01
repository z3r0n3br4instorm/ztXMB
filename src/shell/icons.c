#include "icons.h"
#include <glib.h>
#include <stddef.h>
#include <string.h>

/* Everything is white. "S" opens a group of round strokes of width 5. */
#define S "<g fill='none' stroke='#fff' stroke-width='5' stroke-linecap='round' stroke-linejoin='round'>"
#define E "</g>"
#define PAGE "<path fill-rule='evenodd' d='M14 6h25l13 13v35a4 4 0 0 1-4 4H14a4 4 0 0 1-4-4V10a4 4 0 0 1 4-4zm1.500 5.500v41h31V23H35V11.500z'/>"

static const struct { const char *name, *svg; } icons[] = {
    /* ---- categories ---- */
    {"users", "<circle cx='32' cy='20' r='13'/><path d='M8 58c0-14 9-22 24-22s24 8 24 22z'/>"},
    {"settings", "<path fill-rule='evenodd' d='M27 4h10l1.800 7.600 5 2.100 6.700-4.100 7 7-4.100 6.700 2.100 5L63 30v10l-7.600 1.800-2.100 5 4.100 6.700-7 7-6.700-4.100-5 2.100L37 63H27l-1.800-7.600-5-2.100-6.700 4.100-7-7 4.100-6.700-2.100-5L1 37V27l7.600-1.800 2.100-5-4.100-6.700 7-7 6.700 4.100 5-2.100zM32 21.500a11.500 11.500 0 1 0 0 23 11.500 11.500 0 0 0 0-23z' transform='translate(3 1.500) scale(.91)'/>"},
    {"photo", "<path fill-rule='evenodd' d='M24 11h16l4 7h11a5 5 0 0 1 5 5v27a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5V23a5 5 0 0 1 5-5h11zm8 11a14 14 0 1 0 0 28 14 14 0 0 0 0-28z'/><circle cx='32' cy='36' r='9'/>"},
    {"music", "<path d='M24 10l32-6v39.500a9.500 8 0 1 1-6-7.400V17l-20 3.800v29.700a9.500 8 0 1 1-6-7.400z'/>"},
    {"video", "<path fill-rule='evenodd' d='M9 8h46a4 4 0 0 1 4 4v40a4 4 0 0 1-4 4H9a4 4 0 0 1-4-4V12a4 4 0 0 1 4-4zm1 5v6h6v-6zm0 11v6h6v-6zm0 11v6h6v-6zm0 11v6h6v-6zm38-33v6h6v-6zm0 11v6h6v-6zm0 11v6h6v-6zm0 11v6h6v-6zM21 13v17h22V13zm0 21v17h22V34z'/>"},
    {"game", "<path fill-rule='evenodd' d='M18 16h28c9 0 13 8 15 19 2 10 0 16-5 16-6 0-8-10-14-10H22c-6 0-8 10-14 10-5 0-7-6-5-16 2-11 6-19 15-19zm-1 7v4.500h-4.500v5H17V37h5v-4.500h4.500v-5H22V23zm27-.5a3 3 0 1 0 0 6 3 3 0 0 0 0-6zm5.500 5.500a3 3 0 1 0 0 6 3 3 0 0 0 0-6zm-11 0a3 3 0 1 0 0 6 3 3 0 0 0 0-6zm5.500 5.500a3 3 0 1 0 0 6 3 3 0 0 0 0-6z'/>"},
    {"network", "<g fill='none' stroke='#fff' stroke-width='4.500'><circle cx='32' cy='32' r='26'/><ellipse cx='32' cy='32' rx='11.500' ry='26'/><path d='M6 32h52M10.500 18.500h43M10.500 45.500h43'/></g>"},
    {"dial", "<path fill-rule='evenodd' d='M32 2a30 30 0 1 0 .01 0zM32 8a24 24 0 1 1 -.01 0z'/>"},
    {"apps", "<rect x='6' y='6' width='23' height='23' rx='5'/><rect x='35' y='6' width='23' height='23' rx='5'/><rect x='6' y='35' width='23' height='23' rx='5'/><rect x='35' y='35' width='23' height='23' rx='5'/>"},
    /* ---- session ---- */
    {"power", "<g fill='none' stroke='#fff' stroke-width='6.500' stroke-linecap='round'><path d='M32 6v24M18.500 14.500a23 23 0 1 0 27 0'/></g>"},
    {"restart", "<g fill='none' stroke='#fff' stroke-width='6.500' stroke-linecap='round'><path d='M52 24a22 22 0 1 0 2 11'/></g><path d='M58 8v20H38z'/>"},
    {"suspend", "<path d='M38 5a27 27 0 1 0 21 38A24 24 0 0 1 38 5z'/>"},
    {"logout", "<path fill-rule='evenodd' d='M8 6h28a4 4 0 0 1 4 4v10h-6v-8H12v40h22v-8h6v10a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4V10a4 4 0 0 1 4-4z'/><path d='M22 28h22V17l17 15-17 15V36H22z'/>"},
    {"user", "<path fill-rule='evenodd' d='M32 3a29 29 0 1 1 0 58 29 29 0 0 1 0-58zm0 10a10.500 10.500 0 1 0 0 21 10.500 10.500 0 0 0 0-21zm0 24c-10 0-16 4.500-18 11a24 24 0 0 0 36 0c-2-6.500-8-11-18-11z'/>"},
    /* ---- settings ---- */
    {"sound", "<path d='M5 23h12L33 9v46L17 41H5z'/>" S "<path d='M41 23a13 13 0 0 1 0 18M48.500 15a24 24 0 0 1 0 34'/>" E},
    {"mute", "<path d='M5 23h12L33 9v46L17 41H5z'/>" S "<path d='M42 24l16 16M58 24L42 40'/>" E},
    {"output", "<path fill-rule='evenodd' d='M16 4h32a5 5 0 0 1 5 5v46a5 5 0 0 1-5 5H16a5 5 0 0 1-5-5V9a5 5 0 0 1 5-5zm16 5.500a6 6 0 1 0 0 12 6 6 0 0 0 0-12zM32 26a14 14 0 1 0 0 28 14 14 0 0 0 0-28z'/><circle cx='32' cy='40' r='7'/>"},
    {"display", "<path fill-rule='evenodd' d='M7 9h50a4 4 0 0 1 4 4v31a4 4 0 0 1-4 4H7a4 4 0 0 1-4-4V13a4 4 0 0 1 4-4zm2 6v27h46V15z'/><path d='M25 48h14l3 9H22z'/>"},
    {"brightness", "<circle cx='32' cy='32' r='13'/>" S "<path d='M32 5v6M32 53v6M5 32h6M53 32h6M13 13l4.200 4.200M46.800 46.800L51 51M13 51l4.200-4.200M46.800 17.200L51 13'/>" E},
    {"theme", "<path fill-rule='evenodd' d='M33 5C16 5 4 17 4 32s12 27 27 27c6 0 7-4 5-8-2-5 1-9 7-9h7c6 0 10-4 10-11C60 16 49 5 33 5zM18 29a5 5 0 1 1 0 .1zm8-12a5 5 0 1 1 0 .1zm14 0a5 5 0 1 1 0 .1zM16 42a5 5 0 1 1 0 .1z' transform='translate(0 0)'/>"},
    {"wave", "<g fill='none' stroke='#fff' stroke-width='6' stroke-linecap='round'><path d='M4 24c10-12 18-12 28 0s18 12 28 0M4 42c10-12 18-12 28 0s18 12 28 0'/></g>"},
    {"clock", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zm0 6.500a21.500 21.500 0 1 0 0 43 21.500 21.500 0 0 0 0-43z'/>" S "<path d='M32 18v15l10 6'/>" E},
    {"info", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zm0 9a4.500 4.500 0 1 0 0 9 4.500 4.500 0 0 0 0-9zm-7 13v5h3v14h-3v5h14v-5h-3V26z'/>"},
    {"bluetooth", S "<path d='M18 20l28 24-14 14V6l14 14-28 24'/>" E},
    {"wifi", "<g fill='none' stroke='#fff' stroke-width='6' stroke-linecap='round'><path d='M6 25a37 37 0 0 1 52 0M15 35.500a24 24 0 0 1 34 0'/></g><circle cx='32' cy='49' r='6.500'/>"},
    {"ethernet", "<path fill-rule='evenodd' d='M9 6h46a4 4 0 0 1 4 4v44a4 4 0 0 1-4 4H9a4 4 0 0 1-4-4V10a4 4 0 0 1 4-4zm10 12v7h-7v24h7v-9h4v9h4v-9h4v9h4v-9h4v9h4v-9h4v9h4V25h-7v-7z'/>"},
    {"offline", "<g fill='none' stroke='#fff' stroke-width='5'><circle cx='32' cy='32' r='25'/><path d='M14.500 14.500l35 35' stroke-linecap='round'/></g>"},
    {"search", "<g fill='none' stroke='#fff' stroke-width='6.500' stroke-linecap='round'><circle cx='27' cy='27' r='19'/><path d='M41.500 41.500L57 57'/></g>"},
    {"device", "<rect x='16' y='4' width='32' height='56' rx='7'/>"},
    {"headphones", "<g fill='none' stroke='#fff' stroke-width='6'><path d='M9 40V32a23 23 0 0 1 46 0v8'/></g><rect x='5' y='35' width='14' height='22' rx='5'/><rect x='45' y='35' width='14' height='22' rx='5'/>"},
    {"keyboard", "<path fill-rule='evenodd' d='M7 15h50a4 4 0 0 1 4 4v26a4 4 0 0 1-4 4H7a4 4 0 0 1-4-4V19a4 4 0 0 1 4-4zm3 6v6h6v-6zm10 0v6h6v-6zm10 0v6h6v-6zm10 0v6h6v-6zm10 0v6h5v-6zM10 31v5h6v-5zm10 0v5h6v-5zm10 0v5h6v-5zm10 0v5h6v-5zm10 0v5h5v-5zM17 39.500V44h30v-4.500z'/>"},
    /* ---- content ---- */
    {"folder", "<path d='M8 11h17l6 7h25a4 4 0 0 1 4 4v3H4V15a4 4 0 0 1 4-4z'/><path d='M4 28h56v21a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4z'/>"},
    {"game-file", PAGE "<path d='M17 30h30v16H17z'/>"},
    {"usb", "<path fill-rule='evenodd' d='M6 20h37v24H6a3 3 0 0 1-3-3V23a3 3 0 0 1 3-3zm41 4h11a3 3 0 0 1 3 3v10a3 3 0 0 1-3 3H47z'/>"},
    {"file", PAGE},
    {"file-photo", PAGE "<path d='M18 48l8-13 6 8 4-5 8 10z'/><circle cx='24' cy='29' r='3.500'/>"},
    {"file-music", "<path fill-rule='evenodd' d='M32 3a29 29 0 1 1 0 58 29 29 0 0 1 0-58zm0 20a9 9 0 1 0 0 18 9 9 0 0 0 0-18z'/><circle cx='32' cy='32' r='3.500'/>"},
    {"file-video", "<path fill-rule='evenodd' d='M8 9h48a4 4 0 0 1 4 4v38a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4V13a4 4 0 0 1 4-4zm17 12v22l19-11z'/>"},
    {"app", "<path fill-rule='evenodd' d='M12 5h40a7 7 0 0 1 7 7v40a7 7 0 0 1-7 7H12a7 7 0 0 1-7-7V12a7 7 0 0 1 7-7zm-1 15v30a3 3 0 0 0 3 3h36a3 3 0 0 0 3-3V20z'/>"},
    {"browser", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zm14 14L27 27l-9 19 19-9zM32 28a4 4 0 1 1 0 8 4 4 0 0 1 0-8z'/>"},
    {"windows-game", "<path fill-rule='evenodd' d='M32 3a29 29 0 1 1 0 58 29 29 0 0 1 0-58zm0 19a10 10 0 1 0 0 20 10 10 0 0 0 0-20z'/><path d='M27.500 25.500L40 32l-12.500 6.500z'/>"},
    {"add", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zm-4 14v10H18v8h10v10h8V36h10v-8H36V18z'/>"},
    {"return", "<path d='M4 28L26 9v12h12c14 0 22 9 22 20 0 6-2 10-4 13-2-10-8-15-18-15H26v9z'/>"},
    {"close", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zM22 17l-5 5 10 10-10 10 5 5 10-10 10 10 5-5-10-10 10-10-5-5-10 10z'/>"},
    {"setting", "<path d='M19 4a15 15 0 0 1 14 20l25 25a6 6 0 0 1-9 9L24 33A15 15 0 0 1 5 14l9 9 8-2 2-8-9-9z'/>"},
    {"accessory", "<path d='M24 4h16v12H24zM14 18h36v26a18 18 0 0 1-36 0z'/>"},
    {"caution", "<path fill-rule='evenodd' d='M32 4a28 28 0 1 1 0 56 28 28 0 0 1 0-56zm-4 11l1.500 22h5L36 15zm4 26a4 4 0 1 0 0 8 4 4 0 0 0 0-8z'/>"},
    /* ---- small marks ---- */
    {"check", "<g fill='none' stroke='#fff' stroke-width='8' stroke-linecap='round' stroke-linejoin='round'><path d='M10 34l15 15 29-33'/></g>"},
    {"arrow-left", "<path d='M44 8v48L16 32z'/>"},
    {"arrow-right", "<path d='M20 8v48l28-24z'/>"},
    {"dot", "<circle cx='32' cy='32' r='22'/>"},
    {"btn-cross", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M21 21l22 22M43 21L21 43' stroke-width='5'/></g>"},
    {"btn-circle", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><circle cx='32' cy='32' r='13' stroke-width='5'/></g>"},
    {"btn-triangle", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M32 17l14 24H18z' stroke-width='5'/></g>"},
    {"btn-square", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M21 21h22v22H21z' stroke-width='5'/></g>"},
    {"btn-x", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M23 19l18 26M41 19L23 45' stroke-width='5'/></g>"},
    {"btn-a", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M21 45l11-27 11 27M25 37h14' stroke-width='5'/></g>"},
    {"btn-b", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M24 19v26h10a7 7 0 0 0 0-14h-10h8a6 6 0 0 0 0-12z' stroke-width='5'/></g>"},
    {"btn-y", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><path d='M21 18l11 14 11-14M32 32v14' stroke-width='5'/></g>"},
    {"btn-start", "<g fill='none' stroke='#fff' stroke-width='4'><path d='M4 17h40l16 15-16 15H4z' stroke-linejoin='round'/><text x='26' y='36' fill='#fff' stroke='none' font-family='sans-serif' font-size='11' font-weight='bold' text-anchor='middle'>START</text></g>"},
    {"btn-rs", "<g fill='none' stroke='#fff' stroke-width='4'><circle cx='32' cy='32' r='28'/><text x='32' y='40' fill='#fff' stroke='none' font-family='sans-serif' font-size='24' font-weight='bold' text-anchor='middle'>RS</text></g>"},
    {"busy0", "<circle cx='32' cy='8' r='6'/><circle cx='49' cy='15' r='6' opacity='.85'/><circle cx='56' cy='32' r='6' opacity='.7'/><circle cx='49' cy='49' r='6' opacity='.55'/><circle cx='32' cy='56' r='6' opacity='.42'/><circle cx='15' cy='49' r='6' opacity='.3'/><circle cx='8' cy='32' r='6' opacity='.2'/><circle cx='15' cy='15' r='6' opacity='.12'/>"},
};

/* Names that differ only when assets are there. */
static const char *const alias[][2] = {
    {"power-save", "power"}, {"set-network", "network"}, {"set-game", "game"}, {"set-system", "info"},
    {"folder-photo", "folder"}, {"folder-music", "folder"}, {"folder-video", "folder"},
    {"game-folder", "folder"}, {"file-manager", "folder"}, {"store", "folder"},
};

bool icon_is_mark(const char *name)
{
    return g_str_has_prefix(name, "btn-") || g_str_has_prefix(name, "arrow-") ||
           !strcmp(name, "check") || !strcmp(name, "dot") || !strcmp(name, "busy0");
}

const char *icon_svg(const char *name)
{
    for (size_t i = 0; i < sizeof alias / sizeof *alias; i++)
        if (!strcmp(alias[i][0], name))
            name = alias[i][1];
    for (size_t i = 0; i < sizeof icons / sizeof *icons; i++)
        if (!strcmp(icons[i].name, name))
            return icons[i].svg;
    return NULL;
}

/* The roles in the asset directory's manifest.json that replace them. */
static const char *const roles[][2] = {
    {"users", "category.users"},
    {"settings", "category.settings"},
    {"photo", "category.photo"},
    {"music", "category.music"},
    {"video", "category.video"},
    {"game", "category.game"},
    {"network", "category.network"},
    {"power", "item.power_off"},
    {"user", "item.user"},
    {"sound", "settings.sound"},
    {"display", "settings.display"},
    {"theme", "settings.theme"},
    {"clock", "settings.date_time"},
    {"set-network", "settings.network"},
    {"set-game", "settings.game"},
    {"set-system", "settings.system"},
    {"accessory", "settings.accessory"},
    {"folder", "item.folder"},
    {"folder-photo", "item.photo_album"},
    {"folder-music", "item.album"},
    {"folder-video", "item.video_album"},
    {"game-folder", "item.game_folder"},
    {"file-manager", "item.folder"},
    {"store", "item.store"},
    {"file-photo", "item.photo"},
    {"file-music", "item.music"},
    {"file-video", "item.video"},
    {"setting", "icons/explore_category_sysconf.tex_sett.png"},
    {"power-save", "settings.power"},
    {"browser", "item.browser"},
    {"search", "item.search"},
    {"close", "item.quit"},
    {"info", "notification.info"},
    {"caution", "notification.caution"},
    {"btn-cross", "button.cross"},
    {"btn-circle", "button.circle"},
    {"btn-triangle", "button.triangle"},
    {"btn-square", "button.square"},
    {"usb", "item.usb"},
    {"arrow-left", "arrow.left"},
    {"arrow-right", "arrow.right"},
};

const char *icon_role(const char *name)
{
    for (size_t i = 0; i < sizeof roles / sizeof *roles; i++)
        if (!strcmp(roles[i][0], name))
            return roles[i][1];
    return NULL;
}
