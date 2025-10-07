#include "calc/vm.hpp"
#include <cmath>
#include <stdexcept>

namespace calc {

auto
Vm::run(Bytecode const& bc) -> double
{
  stack.clear();
  for (auto const& ins : bc.code) {
    switch (ins.op) {
      case Op::push_const:
        stack.push_back(bc.const_pool.at(static_cast<std::size_t>(ins.a)));
        break;
      case Op::load: {
        auto const& name = bc.names.at(static_cast<std::size_t>(ins.a));
        auto it = env.find(name);
        if (it == env.end())
          throw std::runtime_error("undefined identifier: " + name);
        stack.push_back(it->second);
      } break;
      case Op::store: {
        auto const& name = bc.names.at(static_cast<std::size_t>(ins.a));
        double v = stack.back();
        stack.pop_back();
        env[name] = v;
        stack.push_back(v);
      } break;
      case Op::add: {
        double b = stack.back();
        stack.pop_back();
        double a = stack.back();
        stack.pop_back();
        stack.push_back(a + b);
      } break;
      case Op::sub: {
        double b = stack.back();
        stack.pop_back();
        double a = stack.back();
        stack.pop_back();
        stack.push_back(a - b);
      } break;
      case Op::mul: {
        double b = stack.back();
        stack.pop_back();
        double a = stack.back();
        stack.pop_back();
        stack.push_back(a * b);
      } break;
      case Op::div_: {
        double b = stack.back();
        stack.pop_back();
        double a = stack.back();
        stack.pop_back();
        stack.push_back(a / b);
      } break;
      case Op::pow_: {
        double b = stack.back();
        stack.pop_back();
        double a = stack.back();
        stack.pop_back();
        stack.push_back(std::pow(a, b));
      } break;
      case Op::neg: {
        double a = stack.back();
        stack.pop_back();
        stack.push_back(-a);
      } break;
    }
  }
  if (stack.empty())
    return 0.0;
  return stack.back();
}

} // namespace calc
