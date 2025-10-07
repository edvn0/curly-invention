#pragma once

#include "token.hpp"

#include <string_view>
#include <vector>

namespace calc {

auto
lex(std::string_view src) -> std::vector<Token>;

} // namespace calc
