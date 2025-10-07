project(
  'calc',
  'cpp',
  version: '0.1.0',
  default_options: [
    'cpp_std=c++20',
    'warning_level=3',
  ],
)

inc = include_directories('include')

subdir('src')
subdir('tests')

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