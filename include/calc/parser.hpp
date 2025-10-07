#pragma once

#include "ast.hpp"

#include "token.hpp"
#include <span>

namespace calc {

auto
parse(std::span<Token const> toks) -> Ast;

} // namespace calc
