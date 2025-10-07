#pragma once
#include "ast.hpp"
#include "bytecode.hpp"
#include "token.hpp"
#include <memory_resource>
#include <unordered_map>


namespace calc {

struct CompileCtx
{
  std::pmr::unordered_map<std::string, std::int32_t> name_to_idx;
  Bytecode out;
  explicit CompileCtx(
    std::pmr::memory_resource* r = std::pmr::get_default_resource())
    : name_to_idx(r)
    , out(r)
  {
  }
  auto name_index(std::string const& s) -> std::int32_t;
  auto const_index(double v) -> std::int32_t;
  auto emit(Op op, std::int32_t a = 0) -> void;
};

auto
compile(CompileCtx& c, Ast const& n) -> void;

} // namespace calc
