#include "emulator/memory_bus.hpp"
#include "cpu/mos6502.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <vector>

namespace emulator_app {

memory_bus::memory_bus() {
  const std::array<types::byte, 17> program = {
    0xA2, 0x00, // LDX #$00
    0x8A,       // TXA
    0x9D, static_cast<types::byte>(FRAMEBUFFER_START),
    static_cast<types::byte>(FRAMEBUFFER_START >> 8), // STA framebuffer,X
    0xE8,             // INX
    0xD0, 0xF9,       // BNE loop
    0xA9, 0x80, // LDA #$80 (draw)
    0x8D, static_cast<types::byte>(DISPLAY_REGISTER),
    static_cast<types::byte>(DISPLAY_REGISTER >> 8), // STA display register
    0x4C, 0x0E, 0x06 // JMP $060E
  };
  std::copy(program.begin(), program.end(), m_bytes.begin() + 0x0600);
  m_bytes[mos6502::RES_LB] = 0x00;
  m_bytes[mos6502::RES_HB] = 0x06;
  m_bytes[mos6502::IRQ_LB] = 0x00;
  m_bytes[mos6502::IRQ_HB] = 0x06;
}

types::byte memory_bus::operator[](types::word address) const {
  return m_bytes[address];
}

types::byte& memory_bus::operator[](types::word address) {
  return m_bytes[address];
}

types::byte memory_bus::read(types::word address) {
  if (address < 0x0100) m_last_zero_page_access = address;
  return m_bytes[address];
}

void memory_bus::write(types::word address, types::byte value) {
  if (address < 0x0100) m_last_zero_page_access = address;
  m_bytes[address] = value;

  if (address != DISPLAY_REGISTER) return;
  if (value & DISPLAY_CLEAR) {
    std::fill_n(m_bytes.begin() + FRAMEBUFFER_START, FRAMEBUFFER_SIZE,
                types::byte{0});
  }
  if (value & DISPLAY_DRAW) {
    m_text_mode = (value & 0x01) != 0;
    std::copy_n(m_bytes.begin() + FRAMEBUFFER_START, FRAMEBUFFER_SIZE,
                m_display_frame.begin());
  }
}

bool memory_bus::load_binary(std::string const& path, std::string& error) {
  std::ifstream input(path, std::ios::binary | std::ios::ate);
  if (!input) {
    error = "Unable to open '" + path + "' for reading.";
    return false;
  }

  const auto length = input.tellg();
  if (length < 0) {
    error = "Unable to determine the size of '" + path + "'.";
    return false;
  }
  if (static_cast<std::uintmax_t>(length) > m_bytes.size()) {
    error = "Binary file exceeds the 64 KiB memory address space.";
    return false;
  }

  std::vector<types::byte> data(static_cast<std::size_t>(length));
  input.seekg(0, std::ios::beg);
  if (!data.empty()) {
    input.read(reinterpret_cast<char*>(data.data()),
               static_cast<std::streamsize>(data.size()));
    if (!input || input.gcount() != static_cast<std::streamsize>(data.size())) {
      error = "Unable to read the complete binary file '" + path + "'.";
      return false;
    }
  }

  std::copy(data.begin(), data.end(), m_bytes.begin());
  return true;
}

bool memory_bus::dump_binary(std::string const& path, std::string& error) const {
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) {
    error = "Unable to open '" + path + "' for writing.";
    return false;
  }
  output.write(reinterpret_cast<char const*>(m_bytes.data()),
               static_cast<std::streamsize>(m_bytes.size()));
  output.flush();
  if (!output) {
    error = "Unable to write the complete 64 KiB memory dump to '" + path + "'.";
    return false;
  }
  return true;
}

std::array<types::byte, memory_bus::FRAMEBUFFER_SIZE> const&
memory_bus::display_frame() const {
  return m_display_frame;
}

bool const& memory_bus::text_mode() const {
  return m_text_mode;
}

types::word const& memory_bus::last_zero_page_access() const {
  return m_last_zero_page_access;
}

}