# zrn-xmb-comp. Works from the top-level project through subdir().
comp_cc = meson.get_compiler('c')
comp_wlroots = dependency('wlroots-0.20', version: '>=0.20.1')
comp_server = dependency('wayland-server')
comp_xkb = dependency('xkbcommon')
comp_xcb = dependency('xcb', required: false)
comp_icccm = dependency('xcb-icccm', required: false)

# X11 support follows what wlroots was built with and what is installed.
comp_xwayland = (comp_wlroots.get_variable('have_xwayland') == 'true' and
  comp_xcb.found() and comp_icccm.found())

comp_scanner = find_program(
  dependency('wayland-scanner', native: true).get_variable('wayland_scanner'),
  native: true)
comp_protocol_dir = meson.current_source_dir() / '..' / '..' / 'protocol'

comp_protos = []
foreach p : ['zrn-xmb-v1', 'wlr-layer-shell-unstable-v1',
    'wlr-output-power-management-unstable-v1']
  comp_protos += custom_target('comp-' + p + '-h',
    input: comp_protocol_dir / p + '.xml', output: p + '-protocol.h',
    command: [comp_scanner, 'server-header', '@INPUT@', '@OUTPUT@'])
endforeach
# wlroots has the code for its own protocols; only ours is needed here.
comp_protos += custom_target('comp-zrn-xmb-v1-c',
  input: comp_protocol_dir / 'zrn-xmb-v1.xml', output: 'zrn-xmb-v1-protocol.c',
  command: [comp_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

comp_args = ['-D_GNU_SOURCE', '-DWLR_USE_UNSTABLE',
  '-DZRN_VERSION="' + meson.project_version() + '"',
  '-DZRN_XWAYLAND=' + (comp_xwayland ? '1' : '0'), '-Wno-unused-parameter']

executable('zrn-xmb-comp',
  files('main.c', 'config.c', 'util.c', 'output.c', 'outpolicy.c', 'display.c', 'focus.c',
    'app.c', 'popup.c', 'layer.c', 'xwayland.c', 'input.c', 'pointer.c', 'tile.c',
    'log.c',
    'gamepad.c', 'shell.c', 'lease.c', 'testhooks.c') + comp_protos,
  c_args: comp_args,
  dependencies: [comp_wlroots, comp_server, comp_xkb, comp_xcb, comp_icccm,
    dependency('libinput'), dependency('libudev'), dependency('pixman-1'),
    dependency('libdrm'),
    comp_cc.find_library('m', required: false)],
  install: true)

test('tile', executable('zrn-xmb-tile-test',
  files('test/tile_test.c', 'tile.c'),
  dependencies: [comp_wlroots],
  c_args: ['-D_GNU_SOURCE', '-Wno-unused-parameter',
    '-Wno-missing-field-initializers'], build_by_default: false))

test('outpolicy', executable('zrn-xmb-outpolicy-test',
  files('test/outpolicy_test.c', 'outpolicy.c'),
  c_args: ['-D_GNU_SOURCE', '-Wno-unused-parameter',
    '-Wno-missing-field-initializers'], build_by_default: false))

# Client for test/run.sh: "ninja zrn-xmb-comp-testclient".
comp_client = dependency('wayland-client', required: false)
if comp_client.found()
  comp_wp = dependency('wayland-protocols').get_variable('pkgdatadir')
  comp_tc = []
  foreach p : [
      [comp_protocol_dir, 'zrn-xmb-v1'],
      [comp_protocol_dir, 'wlr-layer-shell-unstable-v1'],
      [comp_protocol_dir, 'wlr-screencopy-unstable-v1'],
      [comp_protocol_dir, 'virtual-keyboard-unstable-v1'],
      [comp_protocol_dir, 'wlr-virtual-pointer-unstable-v1'],
      [comp_wp / 'stable/xdg-shell', 'xdg-shell'],
      [comp_wp / 'unstable/pointer-constraints', 'pointer-constraints-unstable-v1'],
      [comp_wp / 'unstable/xdg-decoration', 'xdg-decoration-unstable-v1'],
    ]
    comp_tc += custom_target('comp-tc-' + p[1] + '-h',
      input: p[0] / p[1] + '.xml', output: p[1] + '-client-protocol.h',
      command: [comp_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])
    comp_tc += custom_target('comp-tc-' + p[1] + '-c',
      input: p[0] / p[1] + '.xml', output: p[1] + '-client-protocol.c',
      command: [comp_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])
  endforeach
  executable('zrn-xmb-comp-testclient', files('test/client.c') + comp_tc,
    c_args: ['-D_GNU_SOURCE', '-Wno-unused-parameter'],
    dependencies: [comp_client, comp_xkb], build_by_default: false)
endif
