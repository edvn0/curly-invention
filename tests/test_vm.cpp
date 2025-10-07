#include "calc/ast.hpp"
#include "calc/compiler.hpp"
#include "calc/fold.hpp"
#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "calc/token.hpp"
#include "calc/vm.hpp"
#include "doctest.h"
#include <memory_resource>

using calc::CompileCtx;
using calc::Token;
using calc::Vm;

static auto
eval(std::string const& s, Vm& vm, std::pmr::memory_resource* r) -> double
{
  auto ts = calc::lex(s);
  auto ast = calc::parse(std::span<Token const>{ ts });
  ast = calc::fold_constants(ast);
  CompileCtx cc{ r };
  calc::compile(cc, ast);
  return vm.run(cc.out);
}

TEST_CASE("vm_pure_expressions")
{
  std::byte buf[1 << 15];
  std::pmr::monotonic_buffer_resource arena{ buf, sizeof(buf) };
  Vm vm{ &arena };
  REQUIRE_EQ(eval("1+2*3^2", vm, &arena), doctest::Approx(19.0));
  REQUIRE_EQ(eval("(1+2)*3^2", vm, &arena), doctest::Approx(27.0));
}

TEST_CASE("vm_assignment_and_use")
{
  std::pmr::unsynchronized_pool_resource pool;
  Vm vm{ &pool };
  REQUIRE_EQ(eval("x = 2 + 3*4", vm, &pool), doctest::Approx(14.0));
  REQUIRE_EQ(eval("x * 2", vm, &pool), doctest::Approx(28.0));
  REQUIRE_EQ(eval("y = x^2 - 10", vm, &pool), doctest::Approx(186.0));
  REQUIRE_EQ(eval("y / x", vm, &pool), doctest::Approx(186.0 / 14.0));
}

TEST_CASE("vm_unary")
{
  std::pmr::unsynchronized_pool_resource pool;
  Vm vm{ &pool };
  REQUIRE_EQ(eval("-5", vm, &pool), -5.0);
  REQUIRE_EQ(eval("+5", vm, &pool), 5.0);
  REQUIRE_EQ(eval("-3^2", vm, &pool), 9.0);
}
