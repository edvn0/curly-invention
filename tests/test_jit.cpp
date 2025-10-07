#include "calc/ast.hpp"
#include "calc/compiler.hpp"
#include "calc/fold.hpp"
#include "calc/jit.hpp"
#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "doctest.h"
#include <cmath>
#include <memory_resource>
#include <vector>

using namespace calc;

static auto
compile_jit(std::string const& s,
            std::pmr::memory_resource* r,
            Jit& jit,
            std::vector<double>& vars_out,
            CompileCtx& cc_out,
            JitBlock& block_out) -> void
{
  auto ts = lex(s);
  auto ast = parse(std::span<Token const>{ ts });
  ast = fold_constants(ast);
  CompileCtx cc{ r };
  compile(cc, ast);
  vars_out.assign(cc.out.names.size(), 0.0);
  block_out = jit.compile(cc.out, 128);
  cc_out = std::move(cc);
}

TEST_CASE("jit: pure arithmetic")
{
  std::pmr::unsynchronized_pool_resource pool;
  Jit jit{ &pool };
  std::vector<double> vars;
  CompileCtx cc{ &pool };
  JitBlock blk{};
  compile_jit("(1+2)*3^2 - 5/2", &pool, jit, vars, cc, blk);
  auto res = blk.entry(vars.data());
  CHECK(res == doctest::Approx(27.0 - 2.5));
}

TEST_CASE("jit: variables and assignment")
{
  std::pmr::unsynchronized_pool_resource pool;
  Jit jit{ &pool };
  std::vector<double> vars;
  CompileCtx cc{ &pool };
  JitBlock blk{};

  compile_jit("x = 2 + 3*4", &pool, jit, vars, cc, blk);
  auto r1 = blk.entry(vars.data());
  CHECK(r1 == doctest::Approx(14.0));
  auto ix =
    std::find(cc.out.names.begin(), cc.out.names.end(), std::string("x")) -
    cc.out.names.begin();
  CHECK(vars.at(static_cast<std::size_t>(ix)) == doctest::Approx(14.0));

  compile_jit("x * 2", &pool, jit, vars, cc, blk);
  auto r2 = blk.entry(vars.data());
  CHECK(r2 == doctest::Approx(28.0));
}

TEST_CASE("jit: exponentiation and unary")
{
  std::pmr::unsynchronized_pool_resource pool;
  Jit jit{ &pool };
  std::vector<double> vars;
  CompileCtx cc{ &pool };
  JitBlock blk{};

  compile_jit("-3^2", &pool, jit, vars, cc, blk);
  auto r1 = blk.entry(vars.data());
  CHECK(r1 == doctest::Approx(-9.0));

  compile_jit("(-3)^2", &pool, jit, vars, cc, blk);
  auto r2 = blk.entry(vars.data());
  CHECK(r2 == doctest::Approx(9.0));
}
