/// Shift-rotate addressing definition source file

#include "mos6502.hpp"

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ACCUMULATOR>() {
  return AC;
}

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ZERO_PAGE>() {
  m_shift_rotate_address = fetch_next_byte();
  return m_memory.read(m_shift_rotate_address);
}

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ZERO_PAGE_X>() {
  m_shift_rotate_address = (fetch_next_byte() + X) % 256;
  return m_memory.read(m_shift_rotate_address);
}

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ABSOLUTE>() {
  m_shift_rotate_address = fetch_next_address();
  return m_memory.read(m_shift_rotate_address);
}

template<> [[nodiscard]] types::byte mos6502::shift_rotate_addressing<ABSOLUTE_X>() {
  m_shift_rotate_address = fetch_next_address() + X;
  return m_memory.read(m_shift_rotate_address);
}