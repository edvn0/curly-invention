#pragma once
#include "bytecode.hpp"
#include <memory_resource>
#include <unordered_map>


namespace calc {

struct Vm
{
  std::pmr::vector<double> stack;
  std::pmr::unordered_map<std::string, double> env;
  explicit Vm(std::pmr::memory_resource* r = std::pmr::get_default_resource())
    : stack(r)
    , env(r)
  {
  }
  auto run(Bytecode const& bc) -> double;
};

} // namespace calc
