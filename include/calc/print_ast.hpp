#pragma once
#include "ast.hpp"

namespace calc {
auto
print_ast(const Ast&, std::uint32_t depth = 0) -> void;
}
