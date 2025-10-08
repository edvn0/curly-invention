project(
  'calc',
  ['cpp', 'c'],
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
  ],
  meson_version: '>=1.9',
)

cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

# --- Platform detection ------------------------------------------------------
platform_opt = get_option('platform')
host = host_machine.system()

if platform_opt != 'auto'
  detected = platform_opt
else
  if host == 'windows'
    detected = 'windows'
  elif host == 'linux'
    uname = run_command('uname', '-r', check: false)
    if uname.returncode() == 0 and 'microsoft' in uname.stdout().to_lower()
      detected = 'wsl'
    else
      detected = 'linux'
    endif
  else
    error('Unsupported host system: ' + host)
  endif
endif

message('JIT target platform: @0@'.format(detected))

# --- Generate config header --------------------------------------------------
conf = configuration_data()
conf.set10('JIT_PLATFORM_WINDOWS', detected == 'windows')
conf.set10('JIT_PLATFORM_LINUX', detected == 'linux')
conf.set10('JIT_PLATFORM_WSL', detected == 'wsl')

config_hpp = configure_file(input: 'config/config.hpp.in', output: 'config.hpp', configuration: conf)

# Add both the source include/ dir and the build dir (for config.hpp)
inc = include_directories('include', 'config')

# --- Platform-specific deps/flags --------------------------------------------
deps = []
if detected == 'windows'
  add_project_arguments('/D_CRT_SECURE_NO_WARNINGS', language: 'cpp')
  deps += [cc.find_library('dbghelp', required: false)]
elif detected == 'linux' or detected == 'wsl'
  add_project_arguments('-fPIC', language: 'cpp')
  deps += [
    dependency('threads'),
    cc.find_library('dl', required: true),
  ]
endif

# --- Subdirectories ----------------------------------------------------------
subdir('src')
subdir('tests')

# --- Install public headers --------------------------------------------------
install_headers(
  'include/calc/ast.hpp',
  'include/calc/bytecode.hpp',
  'include/calc/compiler.hpp',
  'include/calc/fold.hpp',
  'include/calc/lexer.hpp',
  'include/calc/parser.hpp',
  'include/calc/print_ast.hpp',
  'include/calc/token.hpp',
  'include/calc/jit.hpp',
  'include/calc/jit_verify.hpp',
  subdir: 'calc',
)

# Optionally install generated config if public
install_headers(config_hpp, subdir: 'calc')