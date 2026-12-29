# zrn-xmb-comp

The compositor of the zrn-xmb session: wlroots 0.20, C11, `src/comp/`.

    zrn-xmb-comp [-d] [-c CONFIG] [-s SHELL_COMMAND]

`-d` debug log, `-c` other config file, `-s` shell (default `zrn-xmb-shell`;
`-s ''` for none). Start it from a login on a local VT. The log is on stderr.

## Source files
| File | What |
|---|---|
| main.c | start-up, renderer (and GPU reset), protocols that need no code, shutdown |
| output.c | hotplug, modes, repaint, output management and power |
| outpolicy.c | which display and which mode; pure functions, unit-tested |
| app.c, xwayland.c | app windows: shared logic and xdg-shell, X11 |
| layer.c, popup.c | layer-shell surfaces, xdg popups |
| focus.c | the one place that decides keyboard focus; Super+Tab |
| input.c, pointer.c | keyboards and bindings, idle; cursor, constraints, drags |
| gamepad.c | Guide button |
| shell.c | shell supervision and `protocol/zrn-xmb-v1.xml` |
| lease.c | leases the internal panel to `zrn-xmb-log` (docs/logscreen.md) |
| config.c, util.c, testhooks.c | config file, processes, hooks for the tests |

## Keys
| Key | Action |
|---|---|
| Super alone (under 1 s), gamepad Guide | `menu_toggle` to the shell |
| Alt+F4 | ask the active window to close |
| Super+Tab | next app, most recent first; order changes when Super is released |
| Ctrl+Alt+F1..F12 | switch VT |
| Ctrl+Alt+Backspace | quit |
| volume, mute, brightness, media keys | commands from the config file |

These work without a shell. Apps never see the Super key itself.

## comp.conf
`$XDG_CONFIG_HOME/zrn-xmb/comp.conf`, else `/etc/zrn-xmb/comp.conf`.
`key = value`, `#` starts a comment line. Defaults:

    volume_up = wpctl set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ 5%+
    volume_down = wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%-
    mute = wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle
    mic_mute = wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle
    guide = on            # off: leave BTN_MODE to Steam's overlay
    brightness_up = brightnessctl set 5%+
    brightness_down = brightnessctl --min-value=1 set 5%-
    media_play =
    media_next =
    media_prev =
    window_state = fullscreen
    tap = true
    natural_scroll = true
    log_screen = no           # never use the internal panel for the log
    repeat_rate = 25
    repeat_delay = 600
    cursor_hide_ms = 3000

A media key with an empty command goes to the app. `window_state = maximized`
still fills the screen, but does not tell apps that they are fullscreen: with
`fullscreen`, browsers hide their tabs and address bar as after F11. The
volume/mute defaults above are only when `wpctl` is installed; without it
the compositor uses the `pactl` equivalents, and Sound Settings uses
`pactl` too. The session script starts PipeWire + WirePlumber (or
PulseAudio, if PipeWire is absent) when no audio server is running, so
menu tones work from a greetd / text-console login.
Keyboard layout: `XKB_DEFAULT_LAYOUT`, `_VARIANT`, `_OPTIONS`, `_MODEL`,
`_RULES`. Cursor: `XCURSOR_THEME`, `XCURSOR_SIZE`.

## Displays
- With an external display connected, only external ones are used. The internal
  panel (eDP, LVDS, DSI) is not switched on at all, not even at start: the
  decision is made after the backend has announced every output.
- The last external one goes: the panel comes on and all windows move there. It
  comes back: they move back. The new display is lit before the old one goes
  dark.
- If a display refuses one mode the next one is tried. If it refuses all of
  them it counts as absent, so the panel is used. If nothing works, it tries
  again every 2 s.
- Without a table entry: the EDID's preferred size at its highest refresh rate.
- Tools such as `wlr-randr` cannot break these rules: they cannot switch on
  the panel next to a working external display, or switch off the last display.
- While an external display is used, the panel is leased to `zrn-xmb-log`; clients
  do not see it. The lease ends before any output is switched on, before a VT
  switch by key and at the end of the session, and is renewed afterwards.
  `wlr-randr` cannot switch on a second external display during a lease.
- `Unknown-*` connectors (firmware framebuffer) are the last resort.

### outputs.conf
`/etc/zrn-xmb/outputs.conf`, then `$XDG_CONFIG_HOME/zrn-xmb/outputs.conf`. One
display per line; the last line that matches wins, before the built-in entries.

    make="MEI|Matsushita|Panasonic" model="Panasonic-TV|0xa296" mode=1366x768@59.79 scale=1 fallback=1280x720@60

| Key | Meaning |
|---|---|
| `make`, `model`, `name` | case-insensitive part of the EDID maker, the EDID model or the connector (`HDMI-A-1`); `\|` separates alternatives; leave out to match all |
| `mode` | `WIDTHxHEIGHT` or `WIDTHxHEIGHT@HZ` |
| `fallback` | mode to try after that |
| `scale` | 0.5 to 8, default 1 |

The log shows make and model of each output (`found, make ..., model ...`).

### display.conf
`$XDG_CONFIG_HOME/zrn-xmb/display.conf`, written only from the menu's
Display Settings > Displays submenu. It never touches another desktop
environment's configuration. An output with no entry inherits the
`outputs.conf` rule above, else the EDID-preferred mode at its highest
rate.

    primary = HDMI-A-1
    HDMI-A-1.mode = 1920x1080@60
    DP-1.rotation = 90

`mode` is `WxH@HZ` (HZ 0 or missing = any rate); deleting the line, or
Reset All Displays, goes back to automatic. The primary display carries
the menu and all apps; the other displays tile their apps instead of
showing only the wallpaper (see `tiles.conf` below).

### tiles.conf
`$XDG_CONFIG_HOME/zrn-xmb/tiles.conf`, written only from the menu.
Tiling is secondary by default: the primary keeps one app at a
time, and on any other display normal apps tile by default -- one
fills the display, two sit side by side, three is one across the top
and two below, four are quarters, then rows of ceil(sqrt(n)) apps
(each row fills the width, so no space is left unused). Fullscreen
apps and dialogs never tile. The primary only tiles for an app the
user explicitly moved there. The menu's Triangle (options) panel on
an app or game offers "Start on <display>" (the next app to map goes
there, once, nothing stored) and, on the running app, "Move to
<display>", "Move to primary", the "Size:" choices for a lone tiled
app, and "Close". A move to a secondary pins the app by app id:

    HDMI-A-1.assign = firefox

Pinned apps come back on that display. The protocol is v4; see
`protocol/zrn-xmb-v1.xml` (`get_secondaries`, `get_primary`,
`tile_next`, `tile_assign`, `tile_move_active`, `tile_resize_active`).

Placement decisions are logged to
`$XDG_STATE_HOME/zrn-xmb/zrn-xmb.log` (falling back to
`~/.local/state/zrn-xmb/zrn-xmb.log`): first commits, tile boxes,
moves and resizes.
The built-in entry's order: that size within 1 Hz;
a listed mode within 8 pixels (drivers write 1366 as 1360 or 1368); a custom
mode, if there was none of these; that size at another rate; `fallback`; the
preferred mode; everything else, largest first.

## What the shell can rely on
- `app_state` arrives on bind and on each change, `running` counts all mapped
  toplevels including dialogs, titles are cut to 1024 bytes.
- An open app gets the keyboard even if the menu's BACKGROUND surface still asks
  for EXCLUSIVE. An OVERLAY or TOP surface with EXCLUSIVE beats the app.
- With several outputs, the EXCLUSIVE surface on the output with focus (the one
  the pointer or the focused app is on) gets the keyboard.
- **A `zrn-xmb` surface is closed when its output goes away. That includes VT
  switches**, where wlroots drops all outputs. Create one again for each
  `wl_output` that appears, and expect moments with no output. Layer surfaces
  with another namespace move to the remaining output.
- The cursor is hidden while a `zrn-xmb` surface has the keyboard.
- The shell runs as the leader of its own session and gets SIGTERM, for its
  whole process group, when the session ends.
- If it exits it comes back after 0.25 s, 0.5 s, ... up to 10 s; 30 s of life
  reset this. After 5 failures the background turns dark red until a client
  binds `zrn_xmb_manager_v1`.

## Tests
From the top-level build directory, on Linux with python3:

    ninja src/comp/zrn-xmb-comp-testclient && meson test outpolicy
    python3 ../src/comp/test/run_tests.py . testrun

Headless, in its own `XDG_RUNTIME_DIR`, safe next to a running session. `ONLY=1,2`
picks tests by number, `SEED=n` changes the stress test. `wlr-randr` is needed,
Xwayland, xterm and xeyes are optional. Use `-Db_sanitize=address,undefined`.

## Known gaps
No touch or tablet input, no input methods (IME), no session lock, no VRR or
tearing, no HDR, no per-client restrictions for sandboxed apps. X11 apps are
not scaled up on an output with a scale above 1.
