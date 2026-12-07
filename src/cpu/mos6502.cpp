/// MOS6502 definitions source file.

#include "mos6502.hpp"

mos6502::mos6502(i_memory& memory) : m_memory(memory) {
  reset();
}

void mos6502::reset() {
  AC = 0;
  X = 0;
  Y = 0;
  SR = 0;
  SP = 0xFF;
  PC = m_memory.read(RES_LB) |
       (static_cast<types::word>(m_memory.read(RES_HB)) << 8);
  m_shift_rotate_address = 0;
}

void mos6502::set_flag(types::byte flag, bool condition) { if (condition) SR |= flag; else SR &= ~flag; }
types::byte mos6502::get_flag(types::byte flag) const { return SR & flag; }

void mos6502::push_stack(types::byte value) {
  m_memory.write(STACK_PAGE + SP--, value);
}
types::byte mos6502::pop_stack() { return m_memory.read(STACK_PAGE + ++SP); }
