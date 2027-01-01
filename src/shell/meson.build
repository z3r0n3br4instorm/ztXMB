# zrn-xmb-shell: the menu. Reached from the top level by subdir().
# On macOS SDL takes the place of Wayland, EGL, evdev and PipeWire; mac/ has the
# few headers that are missing there.
shell_mac = host_machine.system() == 'darwin'
if shell_mac
  shell_gl = dependency('OpenGL')
  shell_platform = [shell_gl, dependency('sdl3'),
    dependency('appleframeworks', modules: ['IOKit', 'CoreFoundation', 'SystemConfiguration',
      'AppKit', 'CoreAudio', 'AudioToolbox'])]
  add_languages('objc', native: false)
  foreach tool : ['zrn-games', 'zrn_media.py', 'zrn-files'] # found beside the program, see util.c
    configure_file(input: meson.project_source_root() / 'games' / tool, output: tool, copy: true)
  endforeach
  shell_inc = include_directories('mac')
  shell_scene_deps = [shell_gl, declare_dependency(compile_args: '-DGL_SILENCE_DEPRECATION')]
  if host_machine.cpu_family() == 'aarch64'
    shell_brew = run_command('brew', '--prefix', 'sse2neon', check: true).stdout().strip()
    shell_scene_deps += declare_dependency(compile_args: '-I' + shell_brew / 'include')
  endif
else
  shell_platform = [
    dependency('wayland-client'), dependency('wayland-cursor'), dependency('wayland-egl'),
    dependency('egl'), dependency('glesv2'), dependency('xkbcommon'), dependency('libpipewire-0.3')]
  shell_inc = []
  shell_scene_deps = [dependency('egl')]
endif
shell_deps = shell_platform + [
  dependency('glib-2.0', version: '>=2.74'), dependency('pangocairo'), dependency('cairo'),
  dependency('fontconfig'), dependency('freetype2'), dependency('librsvg-2.0'), dependency('libjpeg'),
  meson.get_compiler('c').find_library('m', required: false),
]

# The original's background, from ps3-xmb (GPL-2.0-or-later, see wave-original/ORIGIN).
add_languages('cpp', native: false)
shell_scene = static_library('zrn-xmb-scene', 'wave_scene.cpp', 'wave_programs.cpp',
  'wave-original/RopeSolver.cpp', 'wave-original/ParticleLoop.cpp', 'wave-original/SurfaceEvaluator.cpp',
  'wave-original/GlProgram.cpp', 'wave-original/Renderer.cpp', 'wave-original/OriginalScene.cpp',
  'wave-original/OriginalSimulation.cpp',
  include_directories: [shell_inc, include_directories('.', 'wave-original', 'wave-original/gui')],
  override_options: ['cpp_std=c++20', 'optimization=2'],
  # The arithmetic has to come out as on the console.
  cpp_args: ['-ffp-contract=off', '-fno-fast-math', '-fwrapv', '-fno-strict-aliasing',
    '-Wno-unused-parameter'] +
    # Qt's libraries refuse copy relocations, which a PIE would make otherwise.
    meson.get_compiler('cpp').get_supported_arguments('-fPIC', '-mno-direct-extern-access'),
  dependencies: shell_scene_deps + [dependency('Qt6Core', method: 'pkg-config'), dependency('threads')])

# PS3 "canyon" and "earth" (Gaia) music visualizers (MIT, ported from ps3-visualiser).
shell_canyon = static_library('zrn-xmb-canyon', 'vis_bridge.cpp',
  'vis/canyon.cpp', 'vis/earth.cpp', 'vis/cg.cpp', 'vis/firmware.cpp', 'vis/dither.cpp',
  'vis/albumart.cpp', 'vis/gl.cpp',
  include_directories: [shell_inc, include_directories('.', 'vis')],
  override_options: ['cpp_std=c++20', 'optimization=2'],
  cpp_args: ['-Wno-unused-parameter', '-Wno-missing-field-initializers'],
  pic: true,
  dependencies: shell_scene_deps + [meson.get_compiler('cpp').find_library('dl', required: false)])

shell_generated = []
shell_args = ['-D_GNU_SOURCE', '-DXMB_VERSION="' + meson.project_version() + '"']
if shell_mac
  shell_args += ['-DGL_SILENCE_DEPRECATION', '-DXMB_BUNDLE_ID="org.ztxmb.xmb"',
    '-DXMB_SOURCE_ASSETS="' + meson.project_source_root() / 'assets-extracted' + '"']
endif
systemd = dependency('libsystemd', required: false) # own names in the journal for started programs
if systemd.found()
  shell_deps += systemd
  shell_args += '-DHAVE_SYSTEMD'
endif
if not shell_mac
  pulse = dependency('libpulse-simple', required: false)
  if pulse.found()
    shell_deps += pulse
    shell_args += '-DHAVE_PULSE'
  endif
endif

if not shell_mac
shell_scanner = find_program(dependency('wayland-scanner', native: true).get_variable('wayland_scanner'))
shell_protocols = [
  meson.project_source_root() / 'protocol/wlr-layer-shell-unstable-v1.xml',
  meson.project_source_root() / 'protocol/zrn-xmb-v1.xml',
  # wlr-layer-shell refers to xdg_popup.
  dependency('wayland-protocols').get_variable('pkgdatadir') / 'stable/xdg-shell/xdg-shell.xml',
]
foreach xml : shell_protocols
  shell_generated += custom_target(input: xml, output: 'shell-@BASENAME@-client.h',
    command: [shell_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])
  shell_generated += custom_target(input: xml, output: 'shell-@BASENAME@.c',
    command: [shell_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])
endforeach
endif

executable('zrn-xmb-shell',
  shell_mac ? ['sdl.c', 'gamepad_sdl.c', 'gfx_mac.c', 'status_mac.c', 'apps_mac.m', 'running_mac.m', 'sound_mac.c'] : ['wl.c', 'gamepad.c'],
  'main.c', 'offscreen.c', 'scene.c', 'boot.c', 'gameboot.c', 'wave.c', 'ribbon.c', 'vis_audio.c', 'gfx.c', 'text.c',
  'images.c', 'icons.c', 'icontheme.c', 'ui.c', 'ui_draw.c', 'audio.c',
  'status.c', 'util.c', 'apps.c', 'media.c', 'notify.c', 'nowplaying.c', 'games.c', 'stream.c', 'drives.c', 'gamescan.c', 'store.c', 'update.c', 'setup.c', 'files.c', 'pages.c', 'pages_draw.c', 'padmap.c', 'running.c', 'users.c',
  'settings.c', 'set_sound.c', 'set_display.c', 'set_datetime.c', 'set_theme.c',
  'set_system.c', 'set_network.c', 'set_bluetooth.c', 'set_power.c',
  shell_generated,
  c_args: shell_args, objc_args: shell_args + '-fobjc-arc', include_directories: shell_inc,
  link_with: [shell_scene, shell_canyon], dependencies: shell_deps, install: true)
