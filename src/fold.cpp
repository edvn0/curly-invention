#include "calc/fold.hpp"
#include <cmath>

namespace calc {

template<class>
inline constexpr bool always_false_v = false;

auto
fold_constants(Ast const& n) -> Ast
{
  return std::visit(
    [&](auto const& node) -> Ast {
      using T = std::decay_t<decltype(node)>;

      if constexpr (std::is_same_v<T, NumberNode>) {
        return node;
      } else if constexpr (std::is_same_v<T, VariableNode>) {
        return node;
      } else if constexpr (std::is_same_v<T, UPtr<UnaryNode>>) {
        Ast fr = fold_constants(node->rhs);
        if (auto num = std::get_if<NumberNode>(&fr)) {
          double v = num->value;
          if (node->op == TokenKind::minus)
            return NumberNode{ -v };
          if (node->op == TokenKind::plus)
            return NumberNode{ +v };
        }
        return make_uptr<UnaryNode>(node->op, std::move(fr));
      } else if constexpr (std::is_same_v<T, UPtr<BinaryNode>>) {
        Ast fl = fold_constants(node->lhs);
        Ast fr = fold_constants(node->rhs);
        if (auto a = std::get_if<NumberNode>(&fl)) {
          if (auto b = std::get_if<NumberNode>(&fr)) {
            double x = a->value, y = b->value;
            switch (node->op) {
              case TokenKind::plus:
                return NumberNode{ x + y };
              case TokenKind::minus:
                return NumberNode{ x - y };
              case TokenKind::star:
                return NumberNode{ x * y };
              case TokenKind::slash:
                return NumberNode{ x / y };
              case TokenKind::caret:
                return NumberNode{ std::pow(x, y) };
              default:
                break;
            }
          }
        }
        return make_uptr<BinaryNode>(node->op, std::move(fl), std::move(fr));
      } else if constexpr (std::is_same_v<T, UPtr<AssignNode>>) {
        Ast fr = fold_constants(node->rhs);
        return make_uptr<AssignNode>(node->name, std::move(fr));
      } else {
        return Ast{};
        // static_assert(always_false_v<T>, "non-exhaustive visitor!");
      }
    },
    n);
}

} // namespace calc
