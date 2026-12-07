#include "emulator/memory_bus.hpp"
#include "assembler/assembler.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace emulator_app {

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
  if (address >= ROM_START && address < ROM_END) {
    char message[64];
    std::snprintf(message, sizeof(message),
                  "CPU write to read-only ROM at 0x%04X.",
                  static_cast<unsigned>(address));
    throw std::runtime_error(message);
  }
  write_unprotected(address, value);
}

void memory_bus::write_external(types::word address, types::byte value) {
  write_unprotected(address, value);
}

void memory_bus::write_unprotected(types::word address, types::byte value) {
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

bool memory_bus::load_memory_file(std::string const& path, std::string& error) {
  if (!assembler::compiler::is_assembly_source(path)) {
    return load_binary(path, error);
  }

  assembler::compiler compiler;
  assembler::compiler::memory_image image{};
  if (const auto assembly_error = compiler.assemble(path, image)) {
    error = *assembly_error;
    return false;
  }
  m_bytes = image;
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