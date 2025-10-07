#pragma once
#include "bytecode.hpp"
#include <cstddef>
#include <cstdint>
#include <memory_resource>

namespace calc {

using jit_function = double (*)(double* vars);

struct JitBlock
{
  void* code{};
  std::size_t size{};
  jit_function entry{};
};

struct Jit
{
  explicit Jit(std::pmr::memory_resource* r = std::pmr::get_default_resource());
  ~Jit();

  auto compile(Bytecode const& bc,
               double (*pow_ptr)(double, double) = nullptr,
               std::size_t stack_slots = 64) -> JitBlock;

private:
  std::pmr::memory_resource* r_;
};

} // namespace calc
