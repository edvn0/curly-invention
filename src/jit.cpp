#include "calc/jit.hpp"

#include "calc/jit_verify.hpp"

#include <cstring>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#include <format>
#include <iomanip>
#include <iostream>
#include <span>
#include <sstream>
#include <sys/mman.h>
#include <unistd.h>

namespace calc {

auto
format_hex_dump(std::span<std::uint8_t const> data) -> std::string;

namespace {

enum class JumpType : std::uint8_t
{
  jne,
  je,
  jl,
  jmp,
  call
};

struct Jump
{
  std::size_t instruction_pos;
  std::size_t offset_pos;
  JumpType type;
  bool is_rel8; // true for 8-bit relative, false for 32-bit
};

struct Label
{
  std::size_t pos;
  bool resolved;
};

struct Asm
{
  std::pmr::vector<std::uint8_t> buf;
  std::pmr::vector<Jump> pending_jumps;

  explicit Asm(std::pmr::memory_resource* r)
    : buf(r)
    , pending_jumps(r)
  {
  }

  auto u8(std::uint8_t v) -> void { buf.push_back(v); }

  auto u32(std::uint32_t v) -> void
  {
    for (int i = 0; i < 4; ++i)
      buf.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
  }

  auto u64(std::uint64_t v) -> void
  {
    for (int i = 0; i < 8; ++i)
      buf.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
  }

  auto i32(std::int32_t rel) -> void { u32(static_cast<std::uint32_t>(rel)); }

  auto align(std::size_t n) -> void
  {
    while (buf.size() % n)
      buf.push_back(0x90);
  }

  auto here() -> Label { return Label{ buf.size(), true }; }

  auto create_label() -> Label { return Label{ 0, false }; }

  auto bind(Label& lbl) -> void
  {
    lbl.pos = buf.size();
    lbl.resolved = true;
  }

  // Create a jump/call that will be resolved later
  auto jne_rel32(Label const& target) -> void
  {
    std::size_t inst_pos = buf.size();
    u8(0x0F);
    u8(0x85);
    std::size_t offset_pos = buf.size();

    if (target.resolved) {
      std::int32_t rel =
        static_cast<std::int32_t>(target.pos - (offset_pos + 4));
      i32(rel);
    } else {
      pending_jumps.push_back(
        Jump{ inst_pos, offset_pos, JumpType::jne, false });
      u32(0); // placeholder
    }
  }

  auto je_rel8(Label const& target) -> void
  {
    std::size_t inst_pos = buf.size();
    u8(0x74);
    std::size_t offset_pos = buf.size();

    if (target.resolved) {
      std::int8_t rel = static_cast<std::int8_t>(target.pos - (offset_pos + 1));
      u8(static_cast<std::uint8_t>(rel));
    } else {
      pending_jumps.push_back(Jump{ inst_pos, offset_pos, JumpType::je, true });
      u8(0); // placeholder
    }
  }

  auto jl_rel8(Label const& target) -> void
  {
    std::size_t inst_pos = buf.size();
    u8(0x7C);
    std::size_t offset_pos = buf.size();

    if (target.resolved) {
      std::int8_t rel = static_cast<std::int8_t>(target.pos - (offset_pos + 1));
      u8(static_cast<std::uint8_t>(rel));
    } else {
      pending_jumps.push_back(Jump{ inst_pos, offset_pos, JumpType::jl, true });
      u8(0); // placeholder
    }
  }

  auto jmp_rel8(Label const& target) -> void
  {
    std::size_t inst_pos = buf.size();
    u8(0xEB);
    std::size_t offset_pos = buf.size();

    if (target.resolved) {
      std::int8_t rel = static_cast<std::int8_t>(target.pos - (offset_pos + 1));
      u8(static_cast<std::uint8_t>(rel));
    } else {
      pending_jumps.push_back(
        Jump{ inst_pos, offset_pos, JumpType::jmp, true });
      u8(0); // placeholder
    }
  }

  auto call_rel32(Label const& target) -> void
  {
    std::size_t inst_pos = buf.size();
    u8(0xE8);
    std::size_t offset_pos = buf.size();

    if (target.resolved) {
      std::int32_t rel =
        static_cast<std::int32_t>(target.pos - (offset_pos + 4));
      i32(rel);
    } else {
      pending_jumps.push_back(
        Jump{ inst_pos, offset_pos, JumpType::call, false });
      u32(0); // placeholder
    }
  }

  // Resolve all pending jumps to a target label
  auto resolve_jumps(Label const& target) -> void
  {
    if (!target.resolved) {
      throw std::runtime_error("Cannot resolve jumps to unbound label");
    }

    for (auto& jmp : pending_jumps) {
      if (jmp.is_rel8) {
        std::int32_t rel =
          static_cast<std::int32_t>(target.pos - (jmp.offset_pos + 1));
        if (rel < -128 || rel > 127) {
          throw std::runtime_error("rel8 jump out of range");
        }
        buf[jmp.offset_pos] = static_cast<std::uint8_t>(rel);
      } else {
        std::int32_t rel =
          static_cast<std::int32_t>(target.pos - (jmp.offset_pos + 4));
        std::memcpy(&buf[jmp.offset_pos], &rel, 4);
      }
    }
    pending_jumps.clear();
  }
};

auto
mov_rax_imm64(Asm& a, std::uint64_t imm) -> void
{
  a.u8(0x48);
  a.u8(0xB8);
  a.u64(imm);
}
auto
call_rax(Asm& a) -> void
{
  a.u8(0xFF);
  a.u8(0xD0);
}
auto
push_rbp(Asm& a) -> void
{
  a.u8(0x55);
}
auto
mov_rbp_rsp(Asm& a) -> void
{
  a.u8(0x48);
  a.u8(0x89);
  a.u8(0xE5);
}
auto
pop_rbp(Asm& a) -> void
{
  a.u8(0x5D);
}
auto
retq(Asm& a) -> void
{
  a.u8(0xC3);
}
auto
push_r12(Asm& a) -> void
{
  a.u8(0x41);
  a.u8(0x54);
}
auto
pop_r12(Asm& a) -> void
{
  a.u8(0x41);
  a.u8(0x5C);
}
auto
sub_rsp_imm32(Asm& a, std::uint32_t n) -> void
{
  a.u8(0x48);
  a.u8(0x81);
  a.u8(0xEC);
  a.u32(n);
}
auto
add_rsp_imm32(Asm& a, std::uint32_t n) -> void
{
  a.u8(0x48);
  a.u8(0x81);
  a.u8(0xC4);
  a.u32(n);
}
auto
mov_r12_rsp(Asm& a) -> void
{
  a.u8(0x49);
  a.u8(0x89);
  a.u8(0xE4);
} // r12 = rsp
auto
add_r12_imm8(Asm& a, std::uint8_t n) -> void
{
  a.u8(0x49);
  a.u8(0x83);
  a.u8(0xC4);
  a.u8(n);
}
auto
sub_r12_imm8(Asm& a, std::uint8_t n) -> void
{
  a.u8(0x49);
  a.u8(0x83);
  a.u8(0xEC);
  a.u8(n);
}

// xmm moves
auto
movsd_xmm0_mrax(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x00);
} // movsd xmm0, [rax]
auto
movsd_xmm1_mrax(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x08);
} // movsd xmm1, [rax]
auto
movsd_mr12_xmm0(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x41);
  a.u8(0x0F);
  a.u8(0x11);
  a.u8(0x04);
  a.u8(0x24);
} // movsd [r12], xmm0
auto
movsd_xmm0_mr12(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x41);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x04);
  a.u8(0x24);
} // movsd xmm0, [r12]
auto
movsd_xmm1_mr12(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x41);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x4C);
  a.u8(0x24);
  a.u8(0xF8);
} // xmm1, [r12-8]

// var base: rdi (System V first arg)
auto
lea_rax_rdi_idx8(Asm& a, std::uint32_t idx) -> void
{
  a.u8(0x48);
  a.u8(0x8D);
  a.u8(0x87); // LEA rax, [rdi + disp32]
  a.u32(idx * 8u);
}
auto
movsd_xmm0_mrax_store(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x11);
  a.u8(0x00); // movsd [rax], xmm0
}

auto
addsd_xmm0_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x58);
  a.u8(0xC1);
}
auto
subsd_xmm0_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x5C);
  a.u8(0xC1);
}
auto
mulsd_xmm0_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x59);
  a.u8(0xC1);
}
auto
divsd_xmm0_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x5E);
  a.u8(0xC1);
}

// xmm1 = 0.0 - xmm0
auto
xorpd_xmm1_xmm1(Asm& a) -> void
{
  a.u8(0x66);
  a.u8(0x0F);
  a.u8(0x57);
  a.u8(0xC9);
} // xorpd xmm1,xmm1
auto
subsd_xmm1_xmm0(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x5C);
  a.u8(0xC8);
} // subsd xmm1,xmm0

// move xmm regs for pow
auto
movapd_xmm1_xmm0(Asm& a) -> void
{
  a.u8(0x66);
  a.u8(0x0F);
  a.u8(0x28);
  a.u8(0xC8);
} // movapd xmm1,xmm0
auto
movsd_xmm0_mr12_8below_top(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x41);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x44);
  a.u8(0x24);
  a.u8(0xF8); // xmm0, [r12-8]
}
auto
movsd_mr12_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x41);
  a.u8(0x0F);
  a.u8(0x11);
  a.u8(0x0C);
  a.u8(0x24);
}

// Additional instructions for inline pow
auto
movapd_xmm2_xmm0(Asm& a) -> void
{
  a.u8(0x66);
  a.u8(0x0F);
  a.u8(0x28);
  a.u8(0xD0);
} // movapd xmm2,xmm0

auto
cvttsd2si_eax_xmm1(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x2C);
  a.u8(0xC1);
} // cvttsd2si eax,xmm1

auto
cvtsi2sd_xmm3_eax(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x2A);
  a.u8(0xD8);
} // cvtsi2sd xmm3,eax

auto
ucomisd_xmm1_xmm3(Asm& a) -> void
{
  a.u8(0x66);
  a.u8(0x0F);
  a.u8(0x2E);
  a.u8(0xCB);
} // ucomisd xmm1,xmm3

auto
mov_ecx_eax(Asm& a) -> void
{
  a.u8(0x89);
  a.u8(0xC1);
} // mov ecx,eax

auto
cmp_ecx_imm8(Asm& a, std::uint8_t imm) -> void
{
  a.u8(0x83);
  a.u8(0xF9);
  a.u8(imm);
} // cmp ecx,imm8

auto
mov_xmm0_xmm2(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0xC2);
} // movsd xmm0,xmm2

auto
test_ecx_1(Asm& a) -> void
{
  a.u8(0xF6);
  a.u8(0xC1);
  a.u8(0x01);
} // test cl,1

auto
mulsd_xmm0_xmm2(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x59);
  a.u8(0xC2);
} // mulsd xmm0,xmm2

auto
mulsd_xmm2_xmm2(Asm& a) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x59);
  a.u8(0xD2);
} // mulsd xmm2,xmm2

auto
shr_ecx_1(Asm& a) -> void
{
  a.u8(0xD1);
  a.u8(0xE9);
} // shr ecx,1

auto
xorpd_xmm0_xmm0(Asm& a) -> void
{
  a.u8(0x66);
  a.u8(0x0F);
  a.u8(0x57);
  a.u8(0xC0);
} // xorpd xmm0,xmm0

auto
movsd_xmm0_rip_rel(Asm& a, std::int32_t offset) -> void
{
  a.u8(0xF2);
  a.u8(0x0F);
  a.u8(0x10);
  a.u8(0x05); // movsd xmm0,[rip+offset]
  a.i32(offset);
}

// Emit inline pow using integer exponentiation
// Input: xmm0 = base, xmm1 = exponent
// Output: xmm0 = base^exponent
// Clobbers: xmm2, xmm3, eax, ecx
auto
emit_inline_pow(Asm& a) -> Label
{
  Label pow_start = a.here();

  // Save base in xmm2
  movapd_xmm2_xmm0(a);

  // Convert exponent to integer
  cvttsd2si_eax_xmm1(a);

  // Convert back to double to check if it's an integer
  cvtsi2sd_xmm3_eax(a);

  // Compare original exponent with converted value
  ucomisd_xmm1_xmm3(a);

  // If not equal (not an integer), jump to non-integer handling
  Label non_integer = a.create_label();
  a.jne_rel32(non_integer);

  // Integer path: binary exponentiation
  mov_ecx_eax(a); // ecx = exponent

  // Check if exponent is negative
  cmp_ecx_imm8(a, 0);
  Label negative_exp = a.create_label();
  a.jl_rel8(negative_exp);

  // Load 1.0 into xmm0 (result accumulator)
  // We'll use RIP-relative addressing to load from constant pool
  xorpd_xmm0_xmm0(a);

  // Reserve space for the constant pool offset (will be fixed up)
  Label const_1_load_pos = a.here();
  std::size_t fixup_pos = a.buf.size();
  movsd_xmm0_rip_rel(a, 0); // placeholder offset

  // Binary exponentiation loop
  Label loop_start = a.here();
  cmp_ecx_imm8(a, 0);
  Label loop_exit = a.create_label();
  a.je_rel8(loop_exit);

  test_ecx_1(a);
  Label skip_mul = a.create_label();
  a.je_rel8(skip_mul);

  mulsd_xmm0_xmm2(a);

  a.bind(skip_mul);
  mulsd_xmm2_xmm2(a);
  shr_ecx_1(a);

  a.jmp_rel8(loop_start);

  a.bind(loop_exit);
  retq(a);

  // Negative exponent handling (return 0 for now)
  a.bind(negative_exp);
  a.resolve_jumps(negative_exp);
  xorpd_xmm0_xmm0(a);
  retq(a);

  // Non-integer handling (return 0 for now)
  a.bind(non_integer);
  a.resolve_jumps(non_integer);
  xorpd_xmm0_xmm0(a);
  retq(a);

  // Constant pool for 1.0
  a.align(8);
  Label const_1_pos = a.here();

  // Fix up the RIP-relative offset
  std::int32_t const_rel = static_cast<std::int32_t>(
    const_1_pos.pos - (fixup_pos + 8)); // +8 because instruction is 8 bytes
  std::memcpy(&a.buf[fixup_pos + 4], &const_rel, 4);

  double one = 1.0;
  a.u64(*reinterpret_cast<std::uint64_t*>(&one));

  return pow_start;
}

} // namespace

Jit::Jit(std::pmr::memory_resource* r)
  : memory_resource(r)
{
}
Jit::~Jit() = default;

auto
Jit::compile(Bytecode const& bc, std::size_t stack_slots) -> JitBlock
{
  auto vr = verify_bytecode(bc, memory_resource);
  if (!vr.ok) {
    std::string msg = "jit verify failed:\n";
    for (auto const& e : vr.errors) {
      msg += " - " + e + "\n";
    }
    throw std::runtime_error(msg);
  }
  if (stack_slots < vr.max_stack)
    stack_slots = vr.max_stack + 8;

  if (stack_slots == 0)
    stack_slots = 64;

  Asm a{ memory_resource };

  // Emit inline pow function first
  Label pow_func = emit_inline_pow(a);

  // Main function starts here
  Label main_start = a.here();

  push_rbp(a);
  mov_rbp_rsp(a);
  push_r12(a);

  // Ensure stack alignment (System V ABI requires 16-byte alignment)
  std::uint32_t stack_bytes = static_cast<std::uint32_t>(stack_slots * 8);
  stack_bytes = (stack_bytes + 15) & ~15u; // Round up to multiple of 16

  sub_rsp_imm32(a, stack_bytes);
  mov_r12_rsp(a);

  for (auto const& ins : bc.code) {
    switch (ins.op) {
      case Op::push_const: {
        std::uint64_t addr = reinterpret_cast<std::uint64_t>(
          &bc.const_pool.at(static_cast<std::size_t>(ins.a)));
        mov_rax_imm64(a, addr);
        movsd_xmm0_mrax(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::load: {
        std::uint32_t idx = static_cast<std::uint32_t>(ins.a);
        lea_rax_rdi_idx8(a, idx);
        movsd_xmm0_mrax(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::store: {
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a);
        std::uint32_t idx = static_cast<std::uint32_t>(ins.a);
        lea_rax_rdi_idx8(a, idx);
        movsd_xmm0_mrax_store(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::add: {
        movsd_xmm1_mr12(a); // [r12-8]
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a); // [r12-8] after sub
        sub_r12_imm8(a, 8);
        addsd_xmm0_xmm1(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::sub: {
        movsd_xmm1_mr12(a);
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a);
        sub_r12_imm8(a, 8);
        subsd_xmm0_xmm1(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::mul: {
        movsd_xmm1_mr12(a);
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a);
        sub_r12_imm8(a, 8);
        mulsd_xmm0_xmm1(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::div_: {
        movsd_xmm1_mr12(a);
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a);
        sub_r12_imm8(a, 8);
        divsd_xmm0_xmm1(a);
        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
      case Op::neg: {
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a); // load top -> xmm0
        xorpd_xmm1_xmm1(a); // xmm1 = +0.0
        subsd_xmm1_xmm0(a); // xmm1 = 0 - xmm0
        movsd_mr12_xmm1(a); // store back to [r12]
        add_r12_imm8(a, 8);
      } break;
      case Op::pow_: {
        // b on top, a below => want pow(a,b)
        movsd_xmm1_mr12(a);
        sub_r12_imm8(a, 8);
        movsd_xmm0_mr12(a);
        sub_r12_imm8(a, 8);

        // Call inline pow function
        a.call_rel32(pow_func);

        movsd_mr12_xmm0(a);
        add_r12_imm8(a, 8);
      } break;
    }
  }

  sub_r12_imm8(a, 8);
  movsd_xmm0_mr12(a);

  add_rsp_imm32(a, stack_bytes);
  pop_r12(a);
  pop_rbp(a);
  retq(a);

  a.align(16);

  std::size_t pagesize = static_cast<std::size_t>(::sysconf(_SC_PAGESIZE));
  std::size_t n = a.buf.size();
  std::size_t alloc = (n + pagesize - 1) / pagesize * pagesize;

  void* mem = ::mmap(
    nullptr, alloc, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
  if (mem == MAP_FAILED)
    throw std::runtime_error("mmap rw failed");
  std::memcpy(mem, a.buf.data(), n);
  if (::mprotect(mem, alloc, PROT_READ | PROT_EXEC) != 0) {
    ::munmap(mem, alloc);
    throw std::runtime_error("mprotect rx failed");
  }

  std::cout << ("{}",
                format_hex_dump(std::span<std::uint8_t const>(
                  static_cast<std::uint8_t*>(mem), a.buf.size())))
            << "\n";

  auto fn = reinterpret_cast<jit_function>(static_cast<std::uint8_t*>(mem) +
                                           main_start.pos);
  return JitBlock{ mem, alloc, fn };
}

auto
format_hex_dump(std::span<std::uint8_t const> data) -> std::string
{
  std::ostringstream oss;
  oss << std::hex << std::setfill('0');

  std::size_t i = 0;
  for (auto b : data) {
    if (i % 16 == 0) {
      if (i != 0)
        oss << '\n';
      oss << std::setw(4) << i << ": ";
    }
    oss << std::setw(2) << static_cast<unsigned>(b) << ' ';
    ++i;
  }
  oss << '\n';
  return oss.str();
}

} // namespace calc