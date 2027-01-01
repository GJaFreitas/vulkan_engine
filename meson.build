project('multi threaded grep', 'c', version: '0.0.1',
  default_options: [
    'warning_level=2',
    'buildtype=debug'
  ]
)
if get_option('buildtype').startswith('debug')
  add_project_arguments('-DDEBUG', language: ['c', 'cpp'])
endif

fs = import('fs')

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

sh = find_program('sh')
vma_dir = meson.current_source_dir() / 'src/render/vk/vma'
vma_wrapper = custom_target('vma_wrapper',
  output: 'vma_wrapper.o',
  command: [
    sh, '-c',
    'cd "$1" && sh ./build_script.sh && cp vma_wrapper.o "$2"',
    '--', vma_dir, meson.current_build_dir() / 'vma_wrapper.o',
  ],
  build_by_default: true,
)

# ── Shaders ───────────────────────────────────────────────────────────

slangc = find_program('slangc', required: true)

shader_srcs = files(
  'shaders/ui_uber.slang',
)

shader_out_dir = meson.project_source_root() / 'shaders' / 'compiled'
run_command('mkdir', '-p', shader_out_dir, check: true)

compiled_shaders = []
foreach src : shader_srcs
  compiled_shaders += custom_target(
    fs.stem(src) + '_spv',
    input: src,
    output: '@BASENAME@.spv',
    command: [
      slangc, '@INPUT@',
      '-I', meson.project_source_root() / 'shaders' / 'include',
      '-target', 'spirv',
      '-profile', 'spirv_1_6',
      '-emit-spirv-directly',
      '-fvk-use-scalar-layout',
      '-O2',
      '-o', shader_out_dir / '@OUTPUT@',
    ],
    build_by_default: true,
  )
endforeach

# ── Sources and includes ──────────────────────────────────────────────

inc_dirs = include_directories(
  'third_party',
  'src/base',
  'src/linux',
  'src/linux/base',
  'src/window_manager',
  'src/render/vk',
  'src/render',
  'src/ui',
  'src/dl',
  'src/engine',
  'shaders/include',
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
  'src/render/render_core.c',
  'src/ui/ui_core.c',
  'src/ui/ui_theme.c',
)

host_sources = files(
  'src/engine/engine_core.c',
  'src/dl/dl_core.c',
)

# ── Linux ─────────────────────────────────────────────────────────────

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

engine_srcs = [base_srcs, gfx_srcs, linux_srcs, host_sources, compiled_shaders]
engine_deps = [math_dep, dl_dep, x11_deps]

executable('window',
  [vma_wrapper, base_srcs, gfx_srcs, linux_srcs, host_sources, compiled_shaders],
  include_directories: [inc_dirs],
  dependencies: [engine_deps],
  export_dynamic: true,
)

# ── Dynamic Linked Files ─────────────────────────────────────────────────────────────

dinamic_srcs = files(
  'src/ui/ui_dynamic.c',
)

game_module = shared_library('game_module',
  dinamic_srcs,
  include_directories: [inc_dirs],
  dependencies: engine_deps,
  # Allow symbol resolution at load time if needed
  override_options: ['b_lundef=false'],
)
