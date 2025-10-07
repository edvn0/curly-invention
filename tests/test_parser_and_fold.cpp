#include "calc/ast.hpp"
#include "calc/fold.hpp"
#include "calc/lexer.hpp"
#include "calc/parser.hpp"
#include "calc/token.hpp"
#include "doctest.h"

using calc::Ast;
using calc::BinaryNode;
using calc::NumberNode;
using calc::Token;
using calc::VariableNode;

static auto
parse_to_ast(std::string const& s) -> Ast
{
  auto ts = calc::lex(s);
  return calc::parse(std::span<Token const>{ ts });
}

TEST_CASE("parser_precedence_and_associativity")
{
  {
    auto ast = parse_to_ast("1+2*3");
    auto folded = calc::fold_constants(ast);
    auto* n = std::get_if<NumberNode>(&folded);
    REQUIRE(n != nullptr);
    REQUIRE(n->value == doctest::Approx(7.0));
  }
  {
    auto ast = parse_to_ast("2^3^2");
    auto folded = calc::fold_constants(ast);
    auto* n = std::get_if<NumberNode>(&folded);
    REQUIRE(n != nullptr);
    REQUIRE(n->value == doctest::Approx(512.0));
  }
}

TEST_CASE("parser_unary_and_parentheses")
{
  {
    auto ast = parse_to_ast("-(1+2)");
    auto folded = calc::fold_constants(ast);
    auto* n = std::get_if<NumberNode>(&folded);
    REQUIRE(n != nullptr);
    REQUIRE(n->value == doctest::Approx(-3.0));
  }
  {
    auto ast = parse_to_ast("-3^2");
    auto folded = calc::fold_constants(ast);
    auto* n = std::get_if<NumberNode>(&folded);
    REQUIRE(n != nullptr);
    REQUIRE(n->value == doctest::Approx(9.0));
  }
}

TEST_CASE("fold_constant_only_reduces_to_number")
{
  auto ast = parse_to_ast("(1+2)*3");
  auto folded = calc::fold_constants(ast);
  REQUIRE(std::holds_alternative<NumberNode>(folded));
  auto* n = std::get_if<NumberNode>(&folded);
  REQUIRE(n != nullptr);
  REQUIRE(n->value == doctest::Approx(9.0));
}

TEST_CASE("fold_preserves_structure_with_variables")
{
  auto ast = parse_to_ast("x + (1+2)");
  auto folded = calc::fold_constants(ast);
  REQUIRE(!std::holds_alternative<NumberNode>(folded));
  auto* bin = std::get_if<std::unique_ptr<BinaryNode>>(&folded);
  REQUIRE(bin);
  REQUIRE(*bin);
  auto* rnum = std::get_if<NumberNode>(&(*bin)->rhs);
  REQUIRE(rnum != nullptr);
  REQUIRE(rnum->value == doctest::Approx(3.0));
}
