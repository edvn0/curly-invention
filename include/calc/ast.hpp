#pragma once
#include "token.hpp"
#include <memory>
#include <string>
#include <variant>


namespace calc {

struct NumberNode
{
  double value{};
};
struct VariableNode
{
  std::string name{};
};
struct UnaryNode;
struct BinaryNode;
struct AssignNode;

using Ast = std::variant<NumberNode,
                         VariableNode,
                         std::unique_ptr<UnaryNode>,
                         std::unique_ptr<BinaryNode>,
                         std::unique_ptr<AssignNode>>;

struct UnaryNode
{
  TokenKind op{};
  Ast rhs{};
};
struct BinaryNode
{
  TokenKind op{};
  Ast lhs{};
  Ast rhs{};
};
struct AssignNode
{
  std::string name{};
  Ast rhs{};
};

} // namespace calc
