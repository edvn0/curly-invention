// src/parser.cpp
#include "calc/parser.hpp"
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace calc {

#ifndef CALC_TRACE_PARSE
#define CALC_TRACE_PARSE 0
#endif

namespace {

constexpr auto
is_right_assoc(TokenKind k) -> bool
{
  return k == TokenKind::caret || k == TokenKind::equal;
}

constexpr auto
lbp(TokenKind k) -> std::uint8_t
{
  switch (k) {
    case TokenKind::equal:
      return 1;
    case TokenKind::plus:
      return 10;
    case TokenKind::minus:
      return 10;
    case TokenKind::star:
      return 20;
    case TokenKind::slash:
      return 20;
    case TokenKind::caret:
      return 30;
    default:
      return 0;
  }
}

auto
token_name(TokenKind k) -> std::string_view
{
  switch (k) {
    case TokenKind::eof:
      return "eof";
    case TokenKind::number:
      return "number";
    case TokenKind::ident:
      return "ident";
    case TokenKind::plus:
      return "plus";
    case TokenKind::minus:
      return "minus";
    case TokenKind::star:
      return "star";
    case TokenKind::slash:
      return "slash";
    case TokenKind::caret:
      return "caret";
    case TokenKind::lparen:
      return "lparen";
    case TokenKind::rparen:
      return "rparen";
    case TokenKind::equal:
      return "equal";
  }
  return "?";
}
}

template<class Derived>
struct PrattParserBase
{
  std::span<Token const> toks;
  std::uint32_t i{ 0 };

  auto in_bounds() const -> bool { return i < toks.size(); }

  auto curr_ref() const -> Token const&
  {
    if (!in_bounds()) {
      dump_state("curr_ref OOB");
      throw std::runtime_error("parser: out of range");
    }
    return toks[i];
  }

  auto curr() const -> Token const& { return curr_ref(); }

  auto advance() -> Token const&
  {
#if CALC_TRACE_PARSE
    trace("advance()");
#endif
    auto const& t = curr_ref();
    ++i;
    return t;
  }

  auto at(TokenKind k) const -> bool
  {
    return in_bounds() && toks[i].kind == k;
  }

  auto consume(TokenKind k) -> void
  {
    if (!at(k)) {
      dump_state("consume: expected different token");
      throw std::runtime_error("expected token");
    }
#if CALC_TRACE_PARSE
    trace(std::string("consume(").append(token_name(k)).append(")").c_str());
#endif
    advance();
  }

  auto parse_expression(std::uint8_t min_bp = 0, std::uint32_t depth = 0) -> Ast
  {
#if CALC_TRACE_PARSE
    trace(("enter parse_expression min_bp=" + std::to_string(min_bp)).c_str(),
          depth);
#endif
    auto const& t0 = advance();
#if CALC_TRACE_PARSE
    trace(("nud on " + std::string(token_name(t0.kind))).c_str(), depth);
#endif
    Ast lhs = static_cast<Derived*>(this)->nud(t0, depth + 1);

    while (true) {
      if (!in_bounds()) {
        dump_state("loop head OOB");
        throw std::runtime_error("parser: out of range in loop");
      }

      TokenKind op = curr().kind;
      std::uint8_t bp = lbp(op);

#if CALC_TRACE_PARSE
      trace(("loop op=" + std::string(token_name(op)) +
             " bp=" + std::to_string(bp) + " min_bp=" + std::to_string(min_bp))
              .c_str(),
            depth);
#endif

      if (op == TokenKind::eof || bp == 0 || bp < min_bp)
        break;

      advance();

      if (op == TokenKind::equal) {
        auto* v = std::get_if<VariableNode>(&lhs);
        if (!v) {
          dump_state("left of '=' not ident");
          throw std::runtime_error("left of '=' must be identifier");
        }
        auto next_bp =
          static_cast<std::uint8_t>(bp + (is_right_assoc(op) ? 0 : 1));
#if CALC_TRACE_PARSE
        trace(("parse rhs of '=' with bp=" + std::to_string(next_bp)).c_str(),
              depth);
#endif
        Ast rhs = parse_expression(next_bp, depth + 1);
        lhs =
          std::make_unique<AssignNode>(AssignNode{ v->name, std::move(rhs) });
        continue;
      }

      auto rhs_bp =
        static_cast<std::uint8_t>(bp + (is_right_assoc(op) ? 0 : 1));
#if CALC_TRACE_PARSE
      trace(("parse rhs of " + std::string(token_name(op)) +
             " with bp=" + std::to_string(rhs_bp))
              .c_str(),
            depth);
#endif
      Ast rhs = parse_expression(rhs_bp, depth + 1);
      lhs = std::make_unique<BinaryNode>(
        BinaryNode{ op, std::move(lhs), std::move(rhs) });
    }
#if CALC_TRACE_PARSE
    trace("exit parse_expression", depth);
#endif
    return lhs;
  }

protected:
#if CALC_TRACE_PARSE
  auto trace(char const* msg, std::uint32_t depth = 0) const -> void
  {
    for (std::uint32_t k = 0; k < depth; ++k)
      std::cerr << "  ";
    std::cerr << "[i=" << i << "/" << toks.size() << "] " << msg;
    if (in_bounds()) {
      auto const& t = toks[i];
      std::cerr << " | curr=" << token_name(t.kind);
      if (t.kind == TokenKind::number)
        std::cerr << " " << t.number;
      if (t.kind == TokenKind::ident)
        std::cerr << " '" << t.text << "'";
    } else {
      std::cerr << " | curr=<OOB>";
    }
    std::cerr << "\n";
  }
#endif

public:
  auto dump_state(char const* why) const -> void
  {
    std::cerr << "parse error: " << why << " at i=" << i
              << " size=" << toks.size() << "\n";
    std::int64_t start = static_cast<std::int64_t>(i) - 3;
    if (start < 0)
      start = 0;
    std::uint32_t end =
      std::min<std::uint32_t>(i + 3, static_cast<std::uint32_t>(toks.size()));
    for (std::uint32_t k = static_cast<std::uint32_t>(start); k < end; ++k) {
      auto const& t = toks[k];
      std::cerr << (k == i ? " -> " : "    ") << "[" << k << "] "
                << token_name(t.kind);
      if (t.kind == TokenKind::number)
        std::cerr << " " << t.number;
      if (t.kind == TokenKind::ident)
        std::cerr << " '" << t.text << "'";
      std::cerr << " (pos=" << t.pos << ")\n";
    }
  }
};

struct ArithmeticParser final : PrattParserBase<ArithmeticParser>
{
  using Base = PrattParserBase<ArithmeticParser>;
  explicit ArithmeticParser(std::span<Token const> ts)
    : Base{ ts }
  {
  }

  auto nud(Token const& t, std::uint32_t depth) -> Ast
  {
#if CALC_TRACE_PARSE
    Base::trace(("nud dispatch " + std::string(token_name(t.kind))).c_str(),
                depth);
#endif
    switch (t.kind) {
      case TokenKind::number:
        return NumberNode{ t.number };
      case TokenKind::ident:
        return VariableNode{ t.text };
      case TokenKind::plus:
        return std::make_unique<UnaryNode>(
          UnaryNode{ t.kind, Base::parse_expression(40, depth) });
      case TokenKind::minus:
        return std::make_unique<UnaryNode>(
          UnaryNode{ t.kind, Base::parse_expression(40, depth) });
      case TokenKind::lparen: {
        Ast e = Base::parse_expression(0, depth);
        Base::consume(TokenKind::rparen);
        return e;
      }
      default:
        Base::dump_state("unexpected token in nud");
        throw std::runtime_error("unexpected token");
    }
  }
};

auto
parse(std::span<Token const> toks) -> Ast
{
  if (toks.empty())
    throw std::runtime_error("parser: empty token stream");
  ArithmeticParser p{ toks };
  Ast ast = p.parse_expression(0, 0);
  if (!p.at(TokenKind::eof)) {
    // dump helps if lexer failed to append EOF or we stopped early
    p.dump_state("extra tokens after expression");
    throw std::runtime_error("extra tokens");
  }
  return ast;
}

} // namespace calc
