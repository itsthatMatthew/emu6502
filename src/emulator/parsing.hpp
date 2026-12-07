#pragma once

#include <cctype>
#include <cstdio>
#include <ncurses.h>
#include <string>
#include <string_view>
#include "common/types.hpp"

namespace emulator_app {

inline bool parse_hex_address(std::string_view text, types::word& address) {
  if (text.size() >= 2 && text[0] == '0' &&
      (text[1] == 'x' || text[1] == 'X')) {
    text.remove_prefix(2);
  }
  if (text.empty() || text.size() > 4) return false;

  unsigned value = 0;
  for (unsigned char digit : text) {
    if (!std::isxdigit(digit)) return false;
    value = value * 16 + static_cast<unsigned>(
      std::isdigit(digit) ? digit - '0' :
      std::toupper(digit) - 'A' + 10);
  }
  address = static_cast<types::word>(value);
  return true;
}

inline bool parse_hex_byte(std::string_view text, types::byte& value) {
  if (text.size() >= 2 && text[0] == '0' &&
      (text[1] == 'x' || text[1] == 'X')) {
    text.remove_prefix(2);
  }
  if (text.empty() || text.size() > 2) return false;

  types::word parsed = 0;
  if (!parse_hex_address(text, parsed) || parsed > 0xFF) return false;
  value = static_cast<types::byte>(parsed);
  return true;
}

inline std::string_view trim(std::string_view text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.remove_prefix(1);
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.remove_suffix(1);
  }
  return text;
}

inline bool parse_memory_write(std::string_view input, types::word default_address,
                               types::word& address, types::byte& value) {
  input = trim(input);
  const auto separator = input.find_first_of(" \t");
  if (separator == std::string_view::npos) {
    address = default_address;
    return parse_hex_byte(input, value);
  }

  const auto address_text = trim(input.substr(0, separator));
  auto value_text = trim(input.substr(separator + 1));
  if (!parse_hex_address(address_text, address)) return false;

  const auto extra_separator = value_text.find_first_of(" \t");
  if (extra_separator != std::string_view::npos) {
    if (!trim(value_text.substr(extra_separator)).empty()) return false;
    value_text = trim(value_text.substr(0, extra_separator));
  }
  return parse_hex_byte(value_text, value);
}

inline std::string memory_write_prompt(std::string_view input,
                                       types::word default_address) {
  const auto without_prefix = [](std::string_view text) {
    if (text.size() >= 2 && text[0] == '0' &&
        (text[1] == 'x' || text[1] == 'X')) {
      text.remove_prefix(2);
    }
    return text;
  };

  input = trim(input);
  const auto separator = input.find_first_of(" \t");
  std::string prompt_text = "Write ";
  if (separator == std::string_view::npos) {
    prompt_text += "value 0x";
    prompt_text.append(without_prefix(input));
    prompt_text += "_ at PC ";
    char address[8];
    std::snprintf(address, sizeof(address), "0x%04X",
                  static_cast<unsigned>(default_address));
    prompt_text += address;
    prompt_text += " OR address 0x_ value 0x_";
  } else {
    prompt_text += "address 0x";
    prompt_text.append(without_prefix(trim(input.substr(0, separator))));
    prompt_text += " value 0x";
    prompt_text.append(without_prefix(trim(input.substr(separator + 1))));
    prompt_text += "_";
  }
  prompt_text += "; Enter=apply Esc=cancel";
  return prompt_text;
}

inline types::byte encode_key_input(int key) {
  if (key >= 0 && key <= 0x7F) return static_cast<types::byte>(key);
  if (key == KEY_UP) return 0x80;
  if (key == KEY_DOWN) return 0x81;
  if (key == KEY_LEFT) return 0x82;
  if (key == KEY_RIGHT) return 0x83;
  if (key == KEY_HOME) return 0x84;
  if (key == KEY_END) return 0x85;
  if (key == KEY_PPAGE) return 0x86;
  if (key == KEY_NPAGE) return 0x87;
  if (key == KEY_IC) return 0x88;
  if (key == KEY_DC) return 0x89;
  if (key == KEY_BACKSPACE) return 0x08;
  if (key == KEY_ENTER) return 0x0D;
  if (key >= KEY_F(1) && key <= KEY_F(12)) {
    return static_cast<types::byte>(0x90 + key - KEY_F(1));
  }
  return 0xFF;
}

} // namespace