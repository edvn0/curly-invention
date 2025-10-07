#include "calc/ast.hpp"
#include "calc/token.hpp"
#include <iostream>

namespace calc {

auto
print_ast(Ast const& n, std::uint32_t depth = 0) -> void
{
  auto indent = [depth]() {
    for (std::uint32_t k = 0; k < depth; ++k)
      std::cout << "  ";
  };
  std::visit(
    [&](auto const& node) {
      using T = std::decay_t<decltype(node)>;
      if constexpr (std::is_same_v<T, NumberNode>) {
        indent();
        std::cout << "Number(" << node.value << ")\n";
      } else if constexpr (std::is_same_v<T, VariableNode>) {
        indent();
        std::cout << "Var(" << node.name << ")\n";
      } else if constexpr (std::is_same_v<T, std::unique_ptr<UnaryNode>>) {
        auto k = node->op;
        indent();
        std::cout << "Unary(" << (k == TokenKind::minus ? '-' : '+') << ")\n";
        print_ast(node->rhs, depth + 1);
      } else if constexpr (std::is_same_v<T, std::unique_ptr<BinaryNode>>) {
        char c = '?';
        switch (node->op) {
          case TokenKind::plus:
            c = '+';
            break;
          case TokenKind::minus:
            c = '-';
            break;
          case TokenKind::star:
            c = '*';
            break;
          case TokenKind::slash:
            c = '/';
            break;
          case TokenKind::caret:
            c = '^';
            break;
          default:
            break;
        }
        indent();
        std::cout << "Binary(" << c << ")\n";
        print_ast(node->lhs, depth + 1);
        print_ast(node->rhs, depth + 1);
      } else if constexpr (std::is_same_v<T, std::unique_ptr<AssignNode>>) {
        indent();
        std::cout << "Assign(" << node->name << ")\n";
        print_ast(node->rhs, depth + 1);
      }
    },
    n);
}

} // namespace calc
