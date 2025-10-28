project(
  'tap-device-explorer',
  'c',
  meson_version : '>= 1.3.0',
  version : '0.1',
  default_options : ['warning_level=3'],
)

dependencies = [
]

exe = executable(
  'tap-device-explorer',
  'tap_device_explorer.c',
  dependencies : dependencies,
  install : true,
)

brexe = executable(
  'br-test',
  'tap-forwarding-by-br.c',
  dependencies : dependencies,
  install : true,
)


test('basic', exe)
