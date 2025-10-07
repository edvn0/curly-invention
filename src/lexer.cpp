#include "calc/lexer.hpp"

#include <charconv>
#include <stdexcept>

namespace calc {
namespace {
auto
is_space(char c) -> bool
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}
auto
is_digit(char c) -> bool
{
  return c >= '0' && c <= '9';
}
auto
is_alpha(char c) -> bool
{
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
auto
is_alnum(char c) -> bool
{
  return is_alpha(c) || is_digit(c);
}
}

auto
lex(std::string_view src) -> std::vector<Token>
{
  std::vector<Token> out;
  std::uint32_t i{ 0 };
  while (i < src.size()) {
    char c = src[i];
    if (is_space(c)) {
      ++i;
      continue;
    }
    switch (c) {
      case '+':
        out.push_back({ TokenKind::plus, 0.0, {}, i++ });
        break;
      case '-':
        out.push_back({ TokenKind::minus, 0.0, {}, i++ });
        break;
      case '*':
        out.push_back({ TokenKind::star, 0.0, {}, i++ });
        break;
      case '/':
        out.push_back({ TokenKind::slash, 0.0, {}, i++ });
        break;
      case '^':
        out.push_back({ TokenKind::caret, 0.0, {}, i++ });
        break;
      case '(':
        out.push_back({ TokenKind::lparen, 0.0, {}, i++ });
        break;
      case ')':
        out.push_back({ TokenKind::rparen, 0.0, {}, i++ });
        break;
      case '=':
        out.push_back({ TokenKind::equal, 0.0, {}, i++ });
        break;
      default: {
        if (is_digit(c) || c == '.') {
          std::uint32_t start = i;
          bool dot = (c == '.');
          ++i;
          while (i < src.size()) {
            char d = src[i];
            if (is_digit(d)) {
              ++i;
              continue;
            }
            if (d == '.' && !dot) {
              dot = true;
              ++i;
              continue;
            }
            break;
          }
          double value{};
          auto sv = src.substr(start, i - start);
          auto res = std::from_chars(sv.data(), sv.data() + sv.size(), value);
          if (res.ec == std::errc::invalid_argument)
            value = std::stod(std::string{ sv });
          out.push_back({ TokenKind::number, value, {}, start });
        } else if (is_alpha(c)) {
          std::uint32_t start = i++;
          while (i < src.size() && is_alnum(src[i]))
            ++i;
          out.push_back({ TokenKind::ident,
                          0.0,
                          std::string{ src.substr(start, i - start) },
                          start });
        } else {
          throw std::runtime_error("unexpected character at " +
                                   std::to_string(i));
        }
      } break;
    }
  }
  out.push_back(
    { TokenKind::eof, 0.0, {}, static_cast<std::uint32_t>(src.size()) });
  return out;
}

} // namespace calc
