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

struct PimplDeleter
{
  template<class T>
  void operator()(T* p) const noexcept
  {
    delete p;
  }
};

template<class T>
using UPtr = std::unique_ptr<T, PimplDeleter>;

template<typename T, typename... Args>
auto
make_uptr(Args&&... t) -> UPtr<std::decay_t<T>>
{
  return UPtr<std::decay_t<T>>(new std::decay_t<T>(std::forward<Args>(t)...),
                               PimplDeleter{});
}

using UnaryPtr = UPtr<UnaryNode>;
using BinaryPtr = UPtr<BinaryNode>;
using AssignPtr = UPtr<AssignNode>;

using Ast =
  std::variant<NumberNode, VariableNode, UnaryPtr, BinaryPtr, AssignPtr>;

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
