#include "calc/jit_verify.hpp"

namespace calc {

static auto
op_pops(Op op) -> std::uint32_t
{
  switch (op) {
    case Op::push_const:
      return 0;
    case Op::load:
      return 0;
    case Op::store:
      return 1;
    case Op::add:
    case Op::sub:
    case Op::mul:
    case Op::div_:
    case Op::pow_:
      return 2;
    case Op::neg:
      return 1;
  }
  return 0;
}

static auto
op_pushes(Op op) -> std::uint32_t
{
  switch (op) {
    case Op::push_const:
      return 1;
    case Op::load:
      return 1;
    case Op::store:
      return 1;
    case Op::add:
    case Op::sub:
    case Op::mul:
    case Op::div_:
    case Op::pow_:
      return 1;
    case Op::neg:
      return 1;
  }
  return 0;
}

auto
verify_bytecode(Bytecode const& bc, std::pmr::memory_resource* r)
  -> VerifyResult
{
  VerifyResult vr;
  vr.errors = std::pmr::vector<std::string>{ r };

  std::int64_t depth = 0;
  std::uint32_t max_depth = 0;

  for (std::size_t i = 0; i < bc.code.size(); ++i) {
    auto const& ins = bc.code[i];
    auto pops = static_cast<std::int64_t>(op_pops(ins.op));
    auto pushes = static_cast<std::int64_t>(op_pushes(ins.op));

    if (depth < pops) {
      vr.errors.emplace_back("stack underflow at instruction " +
                             std::to_string(i));
    } else {
      depth -= pops;
    }

    switch (ins.op) {
      case Op::push_const:
        if (ins.a < 0 ||
            static_cast<std::size_t>(ins.a) >= bc.const_pool.size())
          vr.errors.emplace_back("push_const index out of range at " +
                                 std::to_string(i));
        break;
      case Op::load:
      case Op::store:
        if (ins.a < 0 || static_cast<std::size_t>(ins.a) >= bc.names.size())
          vr.errors.emplace_back("name index out of range at " +
                                 std::to_string(i));
        break;
      default:
        break;
    }

    depth += pushes;
    if (depth < 0)
      vr.errors.emplace_back("negative stack depth at " + std::to_string(i));
    if (static_cast<std::uint32_t>(depth) > max_depth)
      max_depth = static_cast<std::uint32_t>(depth);
  }

  if (depth != 1) {
    vr.errors.emplace_back("final stack depth must be 1, got " +
                           std::to_string(depth));
  }

  vr.max_stack = max_depth;
  vr.ok = vr.errors.empty();
  return vr;
}

} // namespace calc
