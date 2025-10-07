#include "calc/vm.hpp"
#include <cmath>
#include <stdexcept>

namespace calc {

namespace {
template<Op Operation>
struct Exec;

template<>
struct Exec<Op::push_const>
{
  static auto apply(Vm& vm, Bytecode const& bc, std::int32_t a) -> void
  {
    vm.stack.push_back(bc.const_pool.at(static_cast<std::size_t>(a)));
  }
};

template<>
struct Exec<Op::load>
{
  static auto apply(Vm& vm, Bytecode const& bc, std::int32_t a) -> void
  {
    auto const& name = bc.names.at(static_cast<std::size_t>(a));
    auto it = vm.env.find(name);
    if (it == vm.env.end())
      throw std::runtime_error("undefined identifier: " + name);
    vm.stack.push_back(it->second);
  }
};

template<>
struct Exec<Op::store>
{
  static auto apply(Vm& vm, Bytecode const& bc, std::int32_t a) -> void
  {
    auto const& name = bc.names.at(static_cast<std::size_t>(a));
    double v = vm.stack.back();
    vm.stack.pop_back();
    vm.env[name] = v;
    vm.stack.push_back(v);
  }
};

template<>
struct Exec<Op::add>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double b = vm.stack.back();
    vm.stack.pop_back();
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(a + b);
  }
};

template<>
struct Exec<Op::sub>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double b = vm.stack.back();
    vm.stack.pop_back();
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(a - b);
  }
};

template<>
struct Exec<Op::mul>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double b = vm.stack.back();
    vm.stack.pop_back();
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(a * b);
  }
};

template<>
struct Exec<Op::div_>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double b = vm.stack.back();
    vm.stack.pop_back();
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(a / b);
  }
};

template<>
struct Exec<Op::pow_>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double b = vm.stack.back();
    vm.stack.pop_back();
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(std::pow(a, b));
  }
};

template<>
struct Exec<Op::neg>
{
  static auto apply(Vm& vm, Bytecode const&, std::int32_t) -> void
  {
    double a = vm.stack.back();
    vm.stack.pop_back();
    vm.stack.push_back(-a);
  }
};
}

auto
Vm::run(Bytecode const& bc) -> double
{
  stack.clear();
  for (auto const& ins : bc.code) {
    switch (ins.op) {
      case Op::push_const:
        Exec<Op::push_const>::apply(*this, bc, ins.a);
        break;
      case Op::load:
        Exec<Op::load>::apply(*this, bc, ins.a);
        break;
      case Op::store:
        Exec<Op::store>::apply(*this, bc, ins.a);
        break;
      case Op::add:
        Exec<Op::add>::apply(*this, bc, ins.a);
        break;
      case Op::sub:
        Exec<Op::sub>::apply(*this, bc, ins.a);
        break;
      case Op::mul:
        Exec<Op::mul>::apply(*this, bc, ins.a);
        break;
      case Op::div_:
        Exec<Op::div_>::apply(*this, bc, ins.a);
        break;
      case Op::pow_:
        Exec<Op::pow_>::apply(*this, bc, ins.a);
        break;
      case Op::neg:
        Exec<Op::neg>::apply(*this, bc, ins.a);
        break;
    }
  }
  if (stack.empty())
    return 0.0;
  return stack.back();
}

} // namespace calc
