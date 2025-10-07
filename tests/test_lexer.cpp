#include "calc/lexer.hpp"
#include "calc/token.hpp"
#include "doctest.h"
using calc::TokenKind;

TEST_CASE("lexer_numbers_and_operators")
{
  auto ts = calc::lex("1+2*3^4-5/6");
  REQUIRE(ts.front().kind == TokenKind::number);
  REQUIRE(ts.back().kind == TokenKind::eof);
}

TEST_CASE("lexer_identifiers_and_assignment")
{
  auto ts = calc::lex("x = foo123 + _b");
  REQUIRE(ts.at(0).kind == TokenKind::ident);
  REQUIRE(ts.at(1).kind == TokenKind::equal);
  REQUIRE(ts.at(2).kind == TokenKind::ident);
  REQUIRE(ts.at(3).kind == TokenKind::plus);
  REQUIRE(ts.at(4).kind == TokenKind::ident);
  REQUIRE(ts.back().kind == TokenKind::eof);
}

TEST_CASE("lexer_parentheses")
{
  auto ts = calc::lex("(42)");
  REQUIRE(ts.at(0).kind == TokenKind::lparen);
  REQUIRE(ts.at(1).kind == TokenKind::number);
  REQUIRE(ts.at(2).kind == TokenKind::rparen);
  REQUIRE(ts.at(3).kind == TokenKind::eof);
}
