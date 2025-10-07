#include "calc/compiler.hpp"
#include "calc/fold.hpp"
#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "calc/print_ast.hpp"
#include "calc/vm.hpp"
#include <iostream>
#include <memory_resource>
#include <span>

auto
main() -> int
{
  std::byte buf[1 << 16];
  std::pmr::monotonic_buffer_resource arena{ buf, sizeof(buf) };
  std::pmr::memory_resource* r = &arena;

  calc::Vm vm{ r };
  std::string line;
  while (std::getline(std::cin, line)) {
    try {
      auto toks = calc::lex(line);
      calc::Ast ast = calc::parse(std::span<calc::Token const>{ toks });
      ast = calc::fold_constants(ast);
      calc::print_ast(ast);
      calc::CompileCtx cc{ r };
      calc::compile(cc, ast);
      double res = vm.run(cc.out);
      std::cout.setf(std::ios::fmtflags(0), std::ios::floatfield);
      std::cout << "=> " << res << "\n";
    } catch (std::exception const& e) {
      std::cerr << "error: " << e.what() << "\n";
    }
  }
  return 0;
}
