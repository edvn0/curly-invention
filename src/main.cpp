#include "calc/compiler.hpp"
#include "calc/fold.hpp"
#include "calc/jit.hpp"
#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "calc/print_ast.hpp"
#include "calc/vm.hpp"

#include <array>
#include <iostream>
#include <memory_resource>
#include <span>

namespace {
template<std::ranges::contiguous_range R>
auto
create_monotonic_from_contiguous_buffer(R&& buf)
  -> std::pmr::monotonic_buffer_resource
{
  auto span = std::span(buf);
  if (span.data() == nullptr || span.size_bytes() == 0) {
    throw std::invalid_argument("buffer must not be empty");
  }
  return std::pmr::monotonic_buffer_resource{ span.data(), span.size_bytes() };
}
}

auto
main() -> int
{
  std::array<std::byte, 1 << 16> buf{};
  std::pmr::monotonic_buffer_resource arena =
    create_monotonic_from_contiguous_buffer(buf);
  std::pmr::memory_resource* r = &arena;

  calc::Vm vm{ r };
  calc::Jit jit{ r };
  std::string line;
  while (std::getline(std::cin, line)) {
    try {
      auto toks = calc::lex(line);
      calc::Ast ast = calc::parse(std::span<calc::Token const>{ toks });
      ast = calc::fold_constants(ast);
      calc::print_ast(ast);
      calc::CompileCtx cc{ r };
      calc::compile(cc, ast);
      jit.compile(cc.out, 128);
      double res = vm.run(cc.out);
      std::cout.setf(std::ios::fmtflags(0), std::ios::floatfield);
      std::cout << "=> " << res << "\n";
    } catch (std::exception const& e) {
      std::cerr << "error: " << e.what() << "\n";
    }
  }
  return 0;
}
