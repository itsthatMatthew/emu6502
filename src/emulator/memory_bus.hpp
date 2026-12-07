#pragma once

#include "common/types.hpp"
#include "common/i_memory.hpp"
#include <cstddef>
#include <array>
#include <string>

namespace emulator_app {

class memory_bus final : public i_memory {
public:
  static constexpr types::word INPUT_REGISTER = 0xFF00;
  static constexpr types::word DISPLAY_REGISTER = 0xFF01;
  static constexpr types::word FRAMEBUFFER_START = 0x0200;
  static constexpr std::size_t FRAMEBUFFER_SIZE = 0x0400;
  static constexpr types::word ROM_START = 0x0600;
  static constexpr types::word ROM_END = 0x1000;

  memory_bus() = default;

  types::byte operator[](types::word address) const override;
  types::byte& operator[](types::word address) override;
  types::byte read(types::word address) override;
  void write(types::word address, types::byte value) override;
  void write_external(types::word address, types::byte value);

  bool load_binary(std::string const& path, std::string& error);
  bool load_memory_file(std::string const& path, std::string& error);
  bool dump_binary(std::string const& path, std::string& error) const;

  std::array<types::byte, FRAMEBUFFER_SIZE> const& display_frame() const;
  bool const& text_mode() const;
  types::word const& last_zero_page_access() const;

private:
  static constexpr types::byte DISPLAY_DRAW = 0x80;
  static constexpr types::byte DISPLAY_CLEAR = 0x40;
  void write_unprotected(types::word address, types::byte value);
  std::array<types::byte, 0x10000> m_bytes{};
  std::array<types::byte, FRAMEBUFFER_SIZE> m_display_frame{};
  bool m_text_mode = false;
  types::word m_last_zero_page_access = 0;
};

} // namespace emulator_app