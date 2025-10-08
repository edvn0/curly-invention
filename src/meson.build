lib = static_library(
  'calc_lib',
  sources: [
    'lexer.cpp',
    'parser.cpp',
    'fold.cpp',
    'compiler.cpp',
    'vm.cpp',
    'print_ast.cpp',
    'jit.cpp',
    'jit_verify.cpp',
  ],
  include_directories: inc,
  dependencies: deps,
  install: true,
)

executable(
  'calc',
  sources: ['main.cpp'],
  link_with: lib,
  include_directories: inc,
  dependencies: deps,
  install: true,
)