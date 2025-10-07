#include "calc/compiler.hpp"
#include <stdexcept>

namespace calc {

template<class>
inline constexpr bool always_false_v = false;

auto
CompileCtx::name_index(std::string const& s) -> std::int32_t
{
  if (auto it = name_to_idx.find(s); it != name_to_idx.end())
    return it->second;
  std::int32_t idx = static_cast<std::int32_t>(out.names.size());
  out.names.emplace_back(s);
  name_to_idx.emplace(out.names.back(), idx);
  return idx;
}

auto
CompileCtx::const_index(double v) -> std::int32_t
{
  out.const_pool.push_back(v);
  return static_cast<std::int32_t>(out.const_pool.size() - 1);
}

auto
CompileCtx::emit(Op op, std::int32_t a) -> void
{
  out.code.push_back({ op, a });
}

auto
compile(CompileCtx& c, Ast const& n) -> void
{
  std::visit(
    [&](auto const& node) {
      using T = std::decay_t<decltype(node)>;
      if constexpr (std::is_same_v<T, NumberNode>) {
        c.emit(Op::push_const, c.const_index(node.value));
      } else if constexpr (std::is_same_v<T, VariableNode>) {
        c.emit(Op::load, c.name_index(node.name));
      } else if constexpr (std::is_same_v<T, UPtr<UnaryNode>>) {
        compile(c, node->rhs);
        if (node->op == TokenKind::minus)
          c.emit(Op::neg);
      } else if constexpr (std::is_same_v<T, UPtr<BinaryNode>>) {
        compile(c, node->lhs);
        compile(c, node->rhs);
        switch (node->op) {
          case TokenKind::plus:
            c.emit(Op::add);
            break;
          case TokenKind::minus:
            c.emit(Op::sub);
            break;
          case TokenKind::star:
            c.emit(Op::mul);
            break;
          case TokenKind::slash:
            c.emit(Op::div_);
            break;
          case TokenKind::caret:
            c.emit(Op::pow_);
            break;
          default:
            throw std::runtime_error("bad op");
        }
      } else if constexpr (std::is_same_v<T, UPtr<AssignNode>>) {
        compile(c, node->rhs);
        c.emit(Op::store, c.name_index(node->name));
      } else {
        static_assert(always_false_v<T>, "non-exhaustive visitor!");
      }
    },
    n);
}

} // namespace calc
