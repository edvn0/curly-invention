#pragma once
#include "ast.hpp"
#include "token.hpp"

namespace calc {
auto fold_constants(Ast const&) -> Ast;
} // namespace calc
