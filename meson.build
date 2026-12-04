project('multi threaded grep', 'c', version: '0.0.1',
  default_options: [
    'warning_level=2',
    'buildtype=debug'
  ]
)

cc = meson.get_compiler('c')
ignore_override_warnings = cc.get_supported_arguments([
    '-Wno-override-init',         # GCC
    '-Wno-initializer-overrides'  # Clang
])
add_project_arguments(ignore_override_warnings, language: 'c')
add_project_arguments('-DCGLM_ALL_UNALIGNED', language : 'c')

# ── Dependencies and linker flags ─────────────────────────────────────

math_dep = cc.find_library('m', required: true)
dl_dep = cc.find_library('dl', required: true)

# ── Sources and includes ──────────────────────────────────────────────

inc_dirs = include_directories(
  'third_party',
  'src/base',
  'src/linux',
  'src/linux/base',
  'src/window_manager',
  'src/render/vk',
)

base_srcs = files(
  'src/base/base_arena.c',
  'src/base/base_core.c',
  'src/base/base_entry_point.c',
  'src/base/base_file.c',
  'src/base/base_heap.c',
  'src/base/base_log.c',
  'src/base/base_math.c',
  'src/base/base_str.c',
  'src/base/base_thread.c',
  'src/base/base_thread_ctx.c',
  'src/base/base_vec.c',
  'src/base/base_program_ctx.c',
)

gfx_srcs = files(
  'src/window_manager/window_manager.c',
  'src/render/vk/vk_core.c',
)

host_sources = files(
  'src/prog/entry_point.c',
)

# ── Linux ────────────────────────────────────────────────────────

linux_srcs = files(
  'src/linux/base/linux_base.c',
  'src/linux/window_manager/linux_window_manager.c',
  'src/render/vk/linux/linux_vk_layer.c',
)

x11_deps = [
  dependency('x11'),      # Core Xlib (XOpenDisplay, XCreateWindow, XKBlib)
  dependency('xi'),       # XInput2 (XIQueryVersion, XISelectEvents, XI_RawMotion)
  dependency('xrandr'),   # XRandR (XRRGetScreenResourcesCurrent, refresh rate)
  dependency('xfixes'),   # XFixes (XFixesCreatePointerBarrier)
  dependency('xext'),     # XSync (_NET_WM_SYNC_REQUEST / XSyncSetCounter)
]

# ── Executable ────────────────────────────────────────────────────────

engine_deps = [math_dep, dl_dep, x11_deps]

executable('window',
  [base_srcs, gfx_srcs, linux_srcs, host_sources],
  include_directories: [inc_dirs],
  dependencies: [engine_deps],
)
