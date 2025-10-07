#pragma once
#include <cstdint>
#include <memory_resource>
#include <string>
#include <vector>

namespace calc {

enum class Op : std::uint8_t
{
  push_const,
  load,
  store,
  add,
  sub,
  mul,
  div_,
  pow_,
  neg
};

struct Instr
{
  Op op{};
  std::int32_t a{};
};

struct Bytecode
{
  std::pmr::vector<Instr> code;
  std::pmr::vector<double> const_pool;
  std::pmr::vector<std::string> names;
  explicit Bytecode(
    std::pmr::memory_resource* r = std::pmr::get_default_resource())
    : code(r)
    , const_pool(r)
    , names(r)
  {
  }
};

} // namespace calc
