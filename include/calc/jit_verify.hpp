#pragma once
#include "bytecode.hpp"
#include <memory_resource>
#include <string>
#include <vector>

namespace calc {

struct VerifyResult
{
  bool ok{ false };
  std::pmr::vector<std::string> errors;
  std::uint32_t max_stack{ 0 };
};

auto
verify_bytecode(Bytecode const& bc,
                std::pmr::memory_resource* r = std::pmr::get_default_resource())
  -> VerifyResult;

} // namespace calc
