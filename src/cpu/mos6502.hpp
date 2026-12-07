#pragma once

/// Main header file for the 6502's class architecture and declarations.

#include "common/types.hpp"
#include "common/i_memory.hpp"
#include "common/addressing.hpp"
#include <functional>
#include <string_view>

/// Declares an operation that is supported, but does not specify which
/// addressing modes will be implemented. Calling the given method with an
/// unimplemented addressing mode results in a compile time error.
#define DECLARE(name) \
  template<addressing_modes mode> inline void name() \
  { static_assert(false, "Unsupported addressing mode"); } \
  template<addressing_modes mode> inline void name##_impl();

/// Declares that a specific addressing mode will be valid. Forwards execution
/// to the umbrella implementation definition (through template instantiation).
#define MODE(name, mode) \
  template<> inline void mos6502::name<mode>() { name##_impl<mode>(); }

/// Instruction implementation header with implicit addressing mode.
#define INSTRUCTION_IMPL(name) \
  template<addressing_modes mode> inline void mos6502::name##_impl()

/// Instruction implementation header with explicit addressing mode.
#define INSTRUCTION_W_MODE(name, mode) \
  template<> inline void mos6502::name<mode>()

/// Macro selector to support both implicit and explicit header instantiations.
#define GET_MACRO(_1, _2, name, ...) name

/// Instruction implementation header for both implicit and explicit addressing
/// modes. With just the instruction name specified, an implicit mode function
/// header will be generated, that can be called with any addressing mode. With
/// both the instruction name and addressing mode specified, an explicit mode
/// function header will be generated.
///
/// Explicit mode example:
///   INSTRUCTION(JMP, ABSOLUTE) { ... }
///   INSTRUCTION(JMP, INDIRECT) { ... }
/// Instruction can only be called in the specified addressing mode(s).
/// Multiple addressing mode implementations are allowed for the same
/// instruction.
///
/// Implicit mode example:
///   MODE(BIT, ZERO_PAGE);
///   MODE(BIT, ABSOLUTE);
///   INSTRUCTION(BIT) { ... }
/// Instruction can be called by any addressing mode, but that mode has to be
/// declared by a MODE() macro.
#define INSTRUCTION(...) GET_MACRO(__VA_ARGS__, INSTRUCTION_W_MODE, INSTRUCTION_IMPL)(__VA_ARGS__)

/// Numerical position definitions for the processor status flags.
enum processor_status_flags : types::byte {
  C = (1 << 0),
  Z = (1 << 1),
  I = (1 << 2),
  D = (1 << 3),
  B = (1 << 4),
  U = (1 << 5),
  V = (1 << 6),
  N = (1 << 7)
};

/// The MOS6502 processor's class definition.
struct mos6502 {
  struct decoded_instruction {
    std::function<void()> execute;
    std::string_view mnemonic;
  };

  void tick(std::function<void()> attached = nullptr);
  void reset();

//private:
  decoded_instruction decode(types::byte);

  struct cpu_registers {
    types::word PC;
    types::byte AC;
    types::byte X;
    types::byte Y;
    types::byte SR;
    types::byte SP;
  } registers;

  types::word& PC = registers.PC;
  types::byte& AC = registers.AC;
  types::byte& X = registers.X;
  types::byte& Y = registers.Y;
  types::byte& SR = registers.SR;
  types::byte& SP = registers.SP;

  static constexpr types::word STACK_PAGE = 0x0100;
  static constexpr types::word NMI_LB = 0xFFFA;
  static constexpr types::word NMI_HB = 0xFFFB;
  static constexpr types::word RES_LB = 0xFFFC;
  static constexpr types::word RES_HB = 0xFFFD;
  static constexpr types::word IRQ_LB = 0xFFFE;
  static constexpr types::word IRQ_HB = 0xFFFF;

  i_memory& m_memory;
  types::word m_shift_rotate_address = 0;
  mos6502(i_memory& memory);

  void set_flag(types::byte flag, bool condition);
  [[nodiscard]] types::byte get_flag(types::byte flag) const;

  void push_stack(types::byte value);
  [[nodiscard]] types::byte pop_stack();

  [[nodiscard]] types::byte fetch_next_byte();
  [[nodiscard]] types::word fetch_next_address();

  template<addressing_modes mode>
  [[noreturn]] types::word fetch_operand_address() { static_assert(false, "Unsupported addressing mode"); }
  template<addressing_modes mode>
  [[noreturn]] types::byte fetch() { static_assert(false, "Unsupported addressing mode"); }
  template<addressing_modes mode>
  void store(types::byte data) { static_assert(false, "Unsupported addressing mode"); }

/// The following instruction mnemonics will be callable in at least one
/// addressing mode. Some have only a single valid mode, while others have
/// multiple, see the reference: http://www.6502.org/tutorials/6502opcodes.html

  DECLARE(ADC);
  DECLARE(AND);
  DECLARE(ASL);
  DECLARE(BCC);
  DECLARE(BCS);
  DECLARE(BEQ);
  DECLARE(BIT);
  DECLARE(BMI);
  DECLARE(BNE);
  DECLARE(BPL);
  DECLARE(BRK);
  DECLARE(BVC);
  DECLARE(BVS);
  DECLARE(CLC);
  DECLARE(CLD);
  DECLARE(CLI);
  DECLARE(CLV);
  DECLARE(CMP);
  DECLARE(CPX);
  DECLARE(CPY);
  DECLARE(DEC);
  DECLARE(DEX);
  DECLARE(DEY);
  DECLARE(EOR);
  DECLARE(INC);
  DECLARE(INX);
  DECLARE(INY);
  DECLARE(JMP);
  DECLARE(JSR);
  DECLARE(LDA);
  DECLARE(LDX);
  DECLARE(LDY);
  DECLARE(LSR);
  DECLARE(NOP);
  DECLARE(ORA);
  DECLARE(PHA);
  DECLARE(PHP);
  DECLARE(PLA);
  DECLARE(PLP);
  DECLARE(ROL);
  DECLARE(ROR);
  DECLARE(RTI);
  DECLARE(RTS);
  DECLARE(SBC);
  DECLARE(SEC);
  DECLARE(SED);
  DECLARE(SEI);
  DECLARE(STA);
  DECLARE(STX);
  DECLARE(STY);
  DECLARE(TAX);
  DECLARE(TAY);
  DECLARE(TSX);
  DECLARE(TXA);
  DECLARE(TXS);
  DECLARE(TYA);

/// The following are conditional helper functions for an easier implementation.

  template<addressing_modes mode>types::byte shift_rotate_addressing();

  template<addressing_modes mode>
  void store_shift_rotate(types::byte value) {
    if constexpr (mode == ACCUMULATOR) AC = value;
    else m_memory.write(m_shift_rotate_address, value);
  }

  void branch(bool condition) {
    const types::byte memory = fetch_next_byte();
    const types::word offset = (memory & 0x80) ? (memory | 0xFF00) : memory;
    const types::word ptr = PC + offset;
    if (condition) PC = ptr;
  }

  void register_dec(types::byte& reg) {
    types::byte result = --reg;
    set_flag(Z, result == 0);
    set_flag(N, result & 0x80);
  }

  void register_inc(types::byte& reg) {
    types::byte result = ++reg;
    set_flag(Z, result == 0);
    set_flag(N, result & 0x80);
  }

  void transfer_flags(types::byte result) {
    set_flag(Z, result == 0);
    set_flag(N, result & 0x80);
  }
};

/// The following are various instruction definitions.

MODE(ADC, IMMEDIATE);
MODE(ADC, ZERO_PAGE);
MODE(ADC, ZERO_PAGE_X);
MODE(ADC, ABSOLUTE);
MODE(ADC, ABSOLUTE_X);
MODE(ADC, ABSOLUTE_Y);
MODE(ADC, INDIRECT_X);
MODE(ADC, INDIRECT_Y);
INSTRUCTION(ADC) {
  const auto memory = fetch<mode>();
  const types::word result = AC + memory + get_flag(C);
  set_flag(C, result > 0xFF);
  set_flag(Z, result == 0);
  set_flag(V, (result ^ AC) & (result ^ memory) & 0x80);
  set_flag(N, result & 0x80);
  AC = result & 0xFF;
}

MODE(AND, IMMEDIATE);
MODE(AND, ZERO_PAGE);
MODE(AND, ZERO_PAGE_X);
MODE(AND, ABSOLUTE);
MODE(AND, ABSOLUTE_X);
MODE(AND, ABSOLUTE_Y);
MODE(AND, INDIRECT_X);
MODE(AND, INDIRECT_Y);
INSTRUCTION(AND) {
  const auto memory = fetch<mode>();
  AC &= memory;
  set_flag(Z, AC == 0);
  set_flag(N, AC & 0x80);
}

MODE(ASL, ACCUMULATOR);
MODE(ASL, ZERO_PAGE);
MODE(ASL, ZERO_PAGE_X);
MODE(ASL, ABSOLUTE);
MODE(ASL, ABSOLUTE_X);
INSTRUCTION(ASL) {
  types::byte value = shift_rotate_addressing<mode>();
  set_flag(C, value & 0x80);
  value <<= 1;
  set_flag(Z, value == 0);
  set_flag(N, 0);
  store_shift_rotate<mode>(value);
}

MODE(BIT, ZERO_PAGE);
MODE(BIT, ABSOLUTE);
INSTRUCTION(BIT) {
  const auto memory = fetch<mode>();
  set_flag(Z, (AC & memory) == 0);
  set_flag(V, memory & V);
  set_flag(N, memory & N);
}

INSTRUCTION(BPL, RELATIVE) { branch(!get_flag(N)); }
INSTRUCTION(BMI, RELATIVE) { branch(get_flag(N)); }
INSTRUCTION(BVC, RELATIVE) { branch(!get_flag(V)); }
INSTRUCTION(BVS, RELATIVE) { branch(get_flag(V)); }
INSTRUCTION(BCC, RELATIVE) { branch(!get_flag(C)); }
INSTRUCTION(BCS, RELATIVE) { branch(get_flag(C)); }
INSTRUCTION(BNE, RELATIVE) { branch(!get_flag(Z)); }
INSTRUCTION(BEQ, RELATIVE) { branch(get_flag(Z)); }

INSTRUCTION(BRK, IMPLIED) {
  (void)fetch_next_byte();
  push_stack((PC >> 8)& 0xFF);
  push_stack(PC & 0xFF);
  push_stack(SR | 0b00110000);
  PC = m_memory.read(IRQ_LB) + (m_memory.read(IRQ_HB) << 8);
}

MODE(CMP, IMMEDIATE);
MODE(CMP, ZERO_PAGE);
MODE(CMP, ZERO_PAGE_X);
MODE(CMP, ABSOLUTE);
MODE(CMP, ABSOLUTE_X);
MODE(CMP, ABSOLUTE_Y);
MODE(CMP, INDIRECT_X);
MODE(CMP, INDIRECT_Y);
INSTRUCTION(CMP) {
  const auto memory = fetch<mode>();
  set_flag(C, AC >= memory);
  set_flag(Z, AC == memory);
  set_flag(N, (AC - memory) & 0x80);
}

MODE(CPX, IMMEDIATE);
MODE(CPX, ZERO_PAGE);
MODE(CPX, ABSOLUTE);
INSTRUCTION(CPX) {
  const auto memory = fetch<mode>();
  set_flag(C, X >= memory);
  set_flag(Z, X == memory);
  set_flag(N, (X - memory) & 0x80);
}

MODE(CPY, IMMEDIATE);
MODE(CPY, ZERO_PAGE);
MODE(CPY, ABSOLUTE);
INSTRUCTION(CPY) {
  const auto memory = fetch<mode>();
  set_flag(C, Y >= memory);
  set_flag(Z, Y == memory);
  set_flag(N, (Y - memory) & 0x80);
}

MODE(DEC, ZERO_PAGE);
MODE(DEC, ZERO_PAGE_X);
MODE(DEC, ABSOLUTE);
MODE(DEC, ABSOLUTE_X);
INSTRUCTION(DEC) {
  const types::word address = fetch_operand_address<mode>();
  const types::byte result = static_cast<types::byte>(m_memory.read(address) - 1);
  m_memory.write(address, result);
  set_flag(Z, result == 0);
  set_flag(N, result & 0x80);
}


MODE(EOR, IMMEDIATE);
MODE(EOR, ZERO_PAGE);
MODE(EOR, ZERO_PAGE_X);
MODE(EOR, ABSOLUTE);
MODE(EOR, ABSOLUTE_X);
MODE(EOR, ABSOLUTE_Y);
MODE(EOR, INDIRECT_X);
MODE(EOR, INDIRECT_Y);
INSTRUCTION(EOR) {
  const auto memory = fetch<mode>();
  AC ^= memory;
  set_flag(Z, AC == 0);
  set_flag(N, AC & 0x80);
}

INSTRUCTION(CLC, IMPLIED) { set_flag(C, false); }
INSTRUCTION(SEC, IMPLIED) { set_flag(C, true); }
INSTRUCTION(CLI, IMPLIED) { set_flag(I, false); }
INSTRUCTION(SEI, IMPLIED) { set_flag(I, true); }
INSTRUCTION(CLV, IMPLIED) { set_flag(V, false); }
INSTRUCTION(CLD, IMPLIED) { set_flag(D, false); }
INSTRUCTION(SED, IMPLIED) { set_flag(D, true); }

MODE(INC, ZERO_PAGE);
MODE(INC, ZERO_PAGE_X);
MODE(INC, ABSOLUTE);
MODE(INC, ABSOLUTE_X);
INSTRUCTION(INC) {
  const types::word address = fetch_operand_address<mode>();
  types::byte result = static_cast<types::byte>(m_memory.read(address) + 1);
  m_memory.write(address, result);
  set_flag(Z, result == 0);
  set_flag(N, result & 0x80);
}

INSTRUCTION(JMP, ABSOLUTE) { PC = fetch_next_address(); }
INSTRUCTION(JMP, INDIRECT) { 
  const types::word pointer_low = fetch_next_byte();
  const types::word pointer_high = fetch_next_byte();
  const types::word low = m_memory.read((pointer_high << 8) + pointer_low);
  const types::word high = m_memory.read((pointer_high << 8) + (pointer_low + 1) % 256);
  PC = (high << 8) + low;
}


INSTRUCTION(JSR, ABSOLUTE) {
  push_stack((PC >> 8) & 0xFF);
  push_stack((PC + 1) & 0xFF);
  PC = fetch_next_address();
}

MODE(LDA, IMMEDIATE);
MODE(LDA, ZERO_PAGE);
MODE(LDA, ZERO_PAGE_X);
MODE(LDA, ABSOLUTE);
MODE(LDA, ABSOLUTE_X);
MODE(LDA, ABSOLUTE_Y);
MODE(LDA, INDIRECT_X);
MODE(LDA, INDIRECT_Y);
INSTRUCTION(LDA) {
  const auto memory = fetch<mode>();
  AC = memory;
  set_flag(Z, AC == 0);
  set_flag(N, AC & 0x80);
}

MODE(LDX, IMMEDIATE);
MODE(LDX, ZERO_PAGE);
MODE(LDX, ZERO_PAGE_Y);
MODE(LDX, ABSOLUTE);
MODE(LDX, ABSOLUTE_Y);
INSTRUCTION(LDX) {
  const auto memory = fetch<mode>();
  X = memory;
  set_flag(Z, X == 0);
  set_flag(N, X & 0x80);
}

MODE(LDY, IMMEDIATE);
MODE(LDY, ZERO_PAGE);
MODE(LDY, ZERO_PAGE_X);
MODE(LDY, ABSOLUTE);
MODE(LDY, ABSOLUTE_X);
INSTRUCTION(LDY) {
  const auto memory = fetch<mode>();
  Y = memory;
  set_flag(Z, Y == 0);
  set_flag(N, Y & 0x80);
}

MODE(LSR, ACCUMULATOR);
MODE(LSR, ZERO_PAGE);
MODE(LSR, ZERO_PAGE_X);
MODE(LSR, ABSOLUTE);
MODE(LSR, ABSOLUTE_X);
INSTRUCTION(LSR) {
  auto value = shift_rotate_addressing<mode>();
  set_flag(C, value & 1);
  value >>= 1;
  set_flag(Z, value == 0);
  set_flag(N, 0);
  store_shift_rotate<mode>(value);
}

INSTRUCTION(NOP, IMPLIED) { }

MODE(ORA, IMMEDIATE);
MODE(ORA, ZERO_PAGE);
MODE(ORA, ZERO_PAGE_X);
MODE(ORA, ABSOLUTE);
MODE(ORA, ABSOLUTE_X);
MODE(ORA, ABSOLUTE_Y);
MODE(ORA, INDIRECT_X);
MODE(ORA, INDIRECT_Y);
INSTRUCTION(ORA) {
  const auto memory = fetch<mode>();
  AC |= memory;
  set_flag(Z, AC == 0);
  set_flag(N, AC & 0x80);
}

INSTRUCTION(TAX, IMPLIED) { transfer_flags(X = AC); }
INSTRUCTION(TXA, IMPLIED) { transfer_flags(AC = X); }
INSTRUCTION(DEX, IMPLIED) { register_dec(X); }
INSTRUCTION(INX, IMPLIED) { register_inc(X); }
INSTRUCTION(TAY, IMPLIED) { transfer_flags(Y = AC); }
INSTRUCTION(TYA, IMPLIED) { transfer_flags(AC = Y); }
INSTRUCTION(DEY, IMPLIED) { register_dec(Y); }
INSTRUCTION(INY, IMPLIED) { register_inc(Y); }

MODE(ROL, ACCUMULATOR);
MODE(ROL, ZERO_PAGE);
MODE(ROL, ZERO_PAGE_X);
MODE(ROL, ABSOLUTE);
MODE(ROL, ABSOLUTE_X);
INSTRUCTION(ROL) {
  auto value = shift_rotate_addressing<mode>();
  const bool carry = value & 0x80;
  value <<= 1;
  value |= get_flag(C);
  set_flag(C, carry);
  set_flag(Z, value == 0);
  set_flag(N, value & 0x80);
  store_shift_rotate<mode>(value);
}

MODE(ROR, ACCUMULATOR);
MODE(ROR, ZERO_PAGE);
MODE(ROR, ZERO_PAGE_X);
MODE(ROR, ABSOLUTE);
MODE(ROR, ABSOLUTE_X);
INSTRUCTION(ROR) {
  auto value = shift_rotate_addressing<mode>();
  const bool carry = value & 1;
  value >>= 1;
  value |= get_flag(C) << 7;
  set_flag(C, carry);
  set_flag(Z, value == 0);
  set_flag(N, value & 0x80);
  store_shift_rotate<mode>(value);
}

INSTRUCTION(RTI, IMPLIED) {
  SR = pop_stack();
  PC = pop_stack() + (pop_stack() << 8);
}

INSTRUCTION(RTS, IMPLIED) {
  PC = pop_stack() + (pop_stack() << 8) + 1;
}

MODE(SBC, IMMEDIATE);
MODE(SBC, ZERO_PAGE);
MODE(SBC, ZERO_PAGE_X);
MODE(SBC, ABSOLUTE);
MODE(SBC, ABSOLUTE_X);
MODE(SBC, ABSOLUTE_Y);
MODE(SBC, INDIRECT_X);
MODE(SBC, INDIRECT_Y);
INSTRUCTION(SBC) {  
  const auto memory = fetch<mode>();
  const types::word result =
    AC + static_cast<types::byte>(~memory) + get_flag(C);
  set_flag(C, result > 0xFF);
  set_flag(Z, result == 0);
  set_flag(V, (result ^ AC) & (result ^ ~memory) & 0x80);
  set_flag(N, result & 0x80);
  AC = result & 0xFF;
}

MODE(STA, ZERO_PAGE_X);
MODE(STA, ZERO_PAGE);
MODE(STA, ABSOLUTE);
MODE(STA, ABSOLUTE_X);
MODE(STA, ABSOLUTE_Y);
MODE(STA, INDIRECT_X);
MODE(STA, INDIRECT_Y);
INSTRUCTION(STA) { store<mode>(AC); }
INSTRUCTION(TXS, IMPLIED) { transfer_flags(SP = X); }
INSTRUCTION(TSX, IMPLIED) { transfer_flags(X = SP); }
INSTRUCTION(PHA, IMPLIED) { push_stack(AC); }
INSTRUCTION(PLA, IMPLIED) { AC = pop_stack(); }
INSTRUCTION(PHP, IMPLIED) { push_stack(SR & 0b00110000); }
INSTRUCTION(PLP, IMPLIED) { SR = pop_stack(); }

MODE(STX, ZERO_PAGE);
MODE(STX, ZERO_PAGE_Y);
MODE(STX, ABSOLUTE);
INSTRUCTION(STX) { store<mode>(X); }

MODE(STY, ZERO_PAGE);
MODE(STY, ZERO_PAGE_X);
MODE(STY, ABSOLUTE);
INSTRUCTION(STY) { store<mode>(Y); }

/// The following are template specializations necessary to support other member
/// functions that are used by the class.

template<> [[nodiscard]] types::word mos6502::fetch_operand_address<ZERO_PAGE>();
template<> [[nodiscard]] types::word mos6502::fetch_operand_address<ZERO_PAGE_X>();
template<> [[nodiscard]] types::word mos6502::fetch_operand_address<ABSOLUTE>();
template<> [[nodiscard]] types::word mos6502::fetch_operand_address<ABSOLUTE_X>();

template<> [[nodiscard]] types::byte mos6502::fetch<IMMEDIATE>();
template<> [[nodiscard]] types::byte mos6502::fetch<ZERO_PAGE>();
template<> [[nodiscard]] types::byte mos6502::fetch<ZERO_PAGE_X>();
template<> [[nodiscard]] types::byte mos6502::fetch<ZERO_PAGE_Y>();
template<> [[nodiscard]] types::byte mos6502::fetch<ABSOLUTE>();
template<> [[nodiscard]] types::byte mos6502::fetch<ABSOLUTE_X>();
template<> [[nodiscard]] types::byte mos6502::fetch<ABSOLUTE_Y>();
template<> [[nodiscard]] types::byte mos6502::fetch<INDIRECT_X>();
template<> [[nodiscard]] types::byte mos6502::fetch<INDIRECT_Y>();

template<> void mos6502::store<ZERO_PAGE>(types::byte data);
template<> void mos6502::store<ZERO_PAGE_X>(types::byte data);
template<> void mos6502::store<ZERO_PAGE_Y>(types::byte data);
template<> void mos6502::store<ABSOLUTE>(types::byte data);
template<> void mos6502::store<ABSOLUTE_X>(types::byte data);
template<> void mos6502::store<ABSOLUTE_Y>(types::byte data);
template<> void mos6502::store<INDIRECT_X>(types::byte data);
template<> void mos6502::store<INDIRECT_Y>(types::byte data);

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ACCUMULATOR>();
template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ZERO_PAGE>();
template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ZERO_PAGE_X>();
template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ABSOLUTE>();
template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ABSOLUTE_X>();
