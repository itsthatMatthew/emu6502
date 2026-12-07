/// Common memory type definitions used by the 6502 architecture.
/// Byte: 8 bits wide value - usually an immediate value.
/// Word: 16 bits wide value - usually an address or an absolute jump.

#pragma once
#include <cstdint>

namespace types {
  using byte = std::uint8_t;
  using word = std::uint16_t;
  
  namespace literals {
    constexpr byte operator ""_b(unsigned long long value) {
      return static_cast<byte>(value);
    }
    constexpr byte operator ""_byte(unsigned long long value) {
      return static_cast<byte>(value);
    }
    constexpr byte operator ""_immediate(unsigned long long value) {
      return static_cast<byte>(value);
    }
    
    constexpr word operator ""_w(unsigned long long value) {
      return static_cast<word>(value);
    }
    constexpr word operator""_word(unsigned long long value) {
      return static_cast<word>(value);
    }

    constexpr word operator ""_a(unsigned long long value) {
      return static_cast<word>(value);
    }
    constexpr word operator ""_address(unsigned long long value) {
      return static_cast<word>(value);
    }
    constexpr word operator ""_absolute(unsigned long long value) {
      return static_cast<word>(value);
    }
  }
}
