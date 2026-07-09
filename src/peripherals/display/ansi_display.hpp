/// Simple memory mapped display with a buffer that can be written to and issued
/// a draw call to display its content in the console.

#pragma once

#include "../../common/types.hpp"
#include "../../common/i_memory.hpp"

#include <iostream>
#include <vector>
#include <string>

template<size_t width, size_t height>
struct ansi_display : public i_memory {
  explicit ansi_display(std::ostream& os = std::cout)
    : m_buffer(width * height, 0x00), m_out(os)
  { }

  types::byte read(types::word address) const override {
    if (address == m_draw_reg_addr) {
      draw();
      return m_draw_register;
    }
    return m_buffer[address];
  }

  types::byte& ref(types::word address) override {
    if (address == m_draw_reg_addr) {
      draw();
      return m_draw_register;
    }
    return m_buffer[address];
  }

  void write(types::word address, types::byte value) override {
    if (address == m_draw_reg_addr) {
      draw();
      return;
    }
    m_buffer[address] = value;
  }

  void draw() const {
    for (size_t y = 0; y < height; ++y) {
      for (size_t x = 0; x < width; ++x) {
        const auto rgb = read(y * width + x);
        const auto r = (rgb & 0b11100000) >> 5;
        const auto g = (rgb & 0b00011100) >> 2;
        const auto b = (rgb & 0b00000011);
        m_out << "\x1b[38;2;" + std::to_string(r * 36) + ";" + std::to_string(g * 36) + ";" + std::to_string(b * 85) + "m██";
      }
      m_out << '\n';
    }

    m_out << std::flush;
  }

private:
  types::byte m_draw_register = 0x00;
  types::word m_draw_reg_addr = width * height;
  std::vector<types::byte> m_buffer;
  std::ostream& m_out;
};