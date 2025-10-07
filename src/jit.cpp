#include "calc/jit.hpp"

#include "calc/jit_verify.hpp"

#include <cstring>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#include <sys/mman.h>
#include <unistd.h>

namespace calc {

namespace {
struct Asm
{
  std::pmr::vector<std::uint8_t> buf;
  explicit Asm(std::pmr::memory_resource* r)
    : buf(r)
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
  auto align(std::size_t n) -> void
  {
    while (buf.size() % n)
      buf.push_back(0x90);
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

} // namespace

Jit::Jit(std::pmr::memory_resource* r)
  : r_(r)
{
}
Jit::~Jit() = default;

auto
Jit::compile(Bytecode const& bc,
             double (*pow_ptr)(double, double),
             std::size_t stack_slots) -> JitBlock
{
  auto vr = verify_bytecode(bc, r_);
  if (!vr.ok) {
    std::string msg = "jit verify failed:\n";
    for (auto const& e : vr.errors) {
      msg += " - " + e + "\n";
    }
    throw std::runtime_error(msg);
  }
  if (stack_slots < vr.max_stack)
    stack_slots = vr.max_stack + 8;

  bool needs_pow = false;
  for (auto const& ins : bc.code)
    if (ins.op == Op::pow_) {
      needs_pow = true;
      break;
    }
  if (needs_pow && !pow_ptr)
    throw std::runtime_error("jit: pow required but pow_ptr is null");

  if (stack_slots == 0)
    stack_slots = 64;
  Asm a{ r_ };

  push_rbp(a);
  mov_rbp_rsp(a);
  push_r12(a);
  std::uint32_t stack_bytes = static_cast<std::uint32_t>(stack_slots * 8);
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
        if (!pow_ptr)
          throw std::runtime_error("jit: pow required but pow_ptr is null");
        mov_rax_imm64(a, reinterpret_cast<std::uint64_t>(pow_ptr));
        call_rax(a);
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

  auto fn = reinterpret_cast<jit_function>(mem);
  return JitBlock{ mem, alloc, fn };
}

} // namespace calc
