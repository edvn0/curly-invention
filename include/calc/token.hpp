#pragma once
#include <cstdint>
#include <string>

namespace calc {

enum class TokenKind : std::uint8_t
{
  eof,
  number,
  ident,
  plus,
  minus,
  star,
  slash,
  caret,
  lparen,
  rparen,
  equal
};

struct Token
{
  TokenKind kind{};
  double number{};
  std::string text{};
  std::uint32_t pos{};
};

} // namespace calc
