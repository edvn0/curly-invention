#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "calc/token.hpp"
#include "doctest.h"

using calc::Token;

static auto
parse_wrap(std::string const& s)
{
  auto ts = calc::lex(s);
  return calc::parse(std::span<Token const>{ ts });
}

TEST_CASE("error_extra_tokens")
{
  REQUIRE_THROWS(parse_wrap("1 2"));
}

TEST_CASE("error_left_of_assign_not_ident")
{
  REQUIRE_THROWS(parse_wrap("1 = 2"));
}

TEST_CASE("error_missing_rparen")
{
  auto ts = calc::lex("(1+2");
  REQUIRE_THROWS(calc::parse(std::span<Token const>{ ts }));
}

TEST_CASE("error_unexpected_token_nud")
{
  auto ts = calc::lex(")");
  REQUIRE_THROWS(calc::parse(std::span<Token const>{ ts }));
}
