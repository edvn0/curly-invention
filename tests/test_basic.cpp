#include "calc/lexer.hpp"
#include "doctest.h"
using calc::TokenKind;

TEST_CASE("lexer basic")
{
  auto ts = calc::lex("1+2");
  REQUIRE_EQ(ts.front().kind, TokenKind::number);
  REQUIRE_EQ(ts.back().kind, TokenKind::eof);
}