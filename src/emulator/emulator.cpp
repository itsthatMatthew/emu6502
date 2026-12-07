#include "emulator/emulator.hpp"
#include "emulator/memory_bus.hpp"
#include "emulator/parsing.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <exception>
#include <string_view>
#include <thread>
#include <utility>

namespace emulator_app {

emulator::emulator(memory_bus memory)
  : m_memory(std::move(memory)),
    m_cpu(m_memory),
    m_ui(m_cpu, m_memory, m_memory.display_frame(), m_memory.text_mode(),
         m_memory.last_zero_page_access()) {
  m_next_cycle = std::chrono::steady_clock::now();
  m_last_render = m_next_cycle;
}

int emulator::run() {
  while (!m_quit) {
    if (const auto key = m_environment.poll_key()) {
      handle_key(*key);
    }
    process_clock();
    const auto now = std::chrono::steady_clock::now();
    if (m_redraw || now - m_last_render >= std::chrono::milliseconds(50)) {
      render();
      m_last_render = now;
      m_redraw = false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return 0;
}

void emulator::step_cpu(bool force_redraw) {
  try {
    m_cpu.tick();
  } catch (std::exception const& error) {
    m_running = false;
    m_status = std::string("CPU stopped: ") + error.what();
    m_redraw = true;
  } catch (char const* error) {
    m_running = false;
    m_status = std::string("CPU stopped: ") + error;
    m_redraw = true;
  } catch (...) {
    m_running = false;
    m_status = "CPU stopped: unknown error.";
    m_redraw = true;
  }
  if (force_redraw) m_redraw = true;
}

void emulator::handle_key(int key) {
  if (key == KEY_RESIZE) {
    m_ui.resize();
    m_redraw = true;
  } else if (m_prompt == prompt::memory) {
    handle_memory_prompt(key);
  } else if (m_prompt == prompt::write) {
    handle_write_prompt(key);
  } else if (m_prompt == prompt::load_file || m_prompt == prompt::dump_file) {
    handle_file_prompt(key);
  } else if (m_editing != '\0') {
    handle_register_prompt(key);
  } else {
    handle_control_key(key);
  }
}

void emulator::handle_memory_prompt(int key) {
  bool show_prompt = true;
  if (key == 27) {
    m_prompt = prompt::none;
    m_memory_input.clear();
    m_status = "Memory selection cancelled.";
  } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
    if (!m_memory_input.empty()) m_memory_input.pop_back();
  } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
    const auto separator = m_memory_input.find('-');
    types::word start = 0;
    types::word end = 0;
    if (separator == std::string::npos) {
      if (parse_hex_address(m_memory_input, start)) {
        m_ui.show_memory_section(start, start, true);
        m_prompt = prompt::none;
        m_memory_input.clear();
        char message[64];
        std::snprintf(message, sizeof(message), "Memory centered at 0x%04X.",
                      static_cast<unsigned>(start));
        m_status = message;
      } else {
        m_status = "Enter one address or START-END (1-4 hex digits each).";
        show_prompt = false;
      }
    } else if (m_memory_input.find('-', separator + 1) == std::string::npos &&
               parse_hex_address(std::string_view(m_memory_input).substr(0, separator), start) &&
               parse_hex_address(std::string_view(m_memory_input).substr(separator + 1), end) &&
               start <= end) {
      m_ui.show_memory_section(start, end, false);
      m_prompt = prompt::none;
      m_memory_input.clear();
      char message[80];
      std::snprintf(message, sizeof(message), "Memory range 0x%04X-0x%04X.",
                    static_cast<unsigned>(start), static_cast<unsigned>(end));
      m_status = message;
    } else {
      m_status = "Invalid range; use START-END with START <= END.";
      show_prompt = false;
    }
  } else if (std::isxdigit(static_cast<unsigned char>(key)) ||
             key == 'x' || key == 'X' || key == '-') {
    if (m_memory_input.size() < 13) {
      m_memory_input.push_back(static_cast<char>(key));
    } else {
      m_status = "Memory input is too long.";
      show_prompt = false;
    }
  }

  if (m_prompt == prompt::memory && show_prompt) {
    const auto with_prefix = [](std::string_view address) {
      std::string formatted;
      if (address.size() < 2 || address[0] != '0' ||
          (address[1] != 'x' && address[1] != 'X')) {
        formatted = "0x";
      }
      formatted.append(address);
      return formatted;
    };
    const auto separator = m_memory_input.find('-');
    if (separator == std::string::npos) {
      m_status = "Memory: " + with_prefix(m_memory_input) +
                 "_  Enter=apply Esc=cancel";
    } else {
      m_status = "Memory: " +
        with_prefix(std::string_view(m_memory_input).substr(0, separator)) + "-" +
        with_prefix(std::string_view(m_memory_input).substr(separator + 1)) +
        "_  Enter=apply Esc=cancel";
    }
  }
  m_redraw = true;
}

void emulator::handle_write_prompt(int key) {
  bool show_prompt = true;
  if (key == 27) {
    m_prompt = prompt::none;
    m_write_input.clear();
    m_status = "Memory write cancelled.";
  } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
    if (!m_write_input.empty()) m_write_input.pop_back();
  } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
    types::word address = 0;
    types::byte value = 0;
    if (parse_memory_write(m_write_input, m_write_default_address, address, value)) {
      m_memory.write_external(address, value);
      char message[64];
      std::snprintf(message, sizeof(message), "Wrote 0x%02X to 0x%04X.",
                    static_cast<unsigned>(value), static_cast<unsigned>(address));
      m_status = message;
      m_prompt = prompt::none;
      m_write_input.clear();
    } else {
      m_status = "Enter VALUE or ADDRESS VALUE (hex byte; 1-4 digit address).";
      show_prompt = false;
    }
  } else if (std::isxdigit(static_cast<unsigned char>(key)) ||
             key == 'x' || key == 'X' || key == ' ' || key == '\t') {
    if (m_write_input.size() < 15) {
      m_write_input.push_back(static_cast<char>(
        std::isxdigit(static_cast<unsigned char>(key))
          ? std::toupper(static_cast<unsigned char>(key)) : key));
    } else {
      m_status = "Memory write input is too long.";
      show_prompt = false;
    }
  }

  if (m_prompt == prompt::write && show_prompt) {
    m_status = memory_write_prompt(m_write_input, m_write_default_address);
  }
  m_redraw = true;
}

void emulator::handle_file_prompt(int key) {
  bool show_prompt = true;
  if (key == 27) {
    m_prompt = prompt::none;
    m_file_input.clear();
    m_status = "File operation cancelled.";
  } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
    if (!m_file_input.empty()) m_file_input.pop_back();
  } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
    if (m_file_input.empty()) {
      m_status = "Enter a file path; Escape cancels.";
      show_prompt = false;
    } else {
      std::string error;
      const bool loaded = m_prompt == prompt::load_file;
      const bool succeeded = loaded
        ? m_memory.load_memory_file(m_file_input, error)
        : m_memory.dump_binary(m_file_input, error);
      if (succeeded) {
        if (loaded) {
          m_cpu.reset();
          m_next_cycle = std::chrono::steady_clock::now();
        }
        m_status = loaded
          ? "Loaded memory file '" + m_file_input +
            "' at 0x0000 and reset CPU."
          : "Dumped 64 KiB memory to '" + m_file_input + "'.";
        m_prompt = prompt::none;
        m_file_input.clear();
      } else {
        m_status = error;
        show_prompt = false;
      }
    }
  } else if (key >= 0x20 && key <= 0x7E) {
    if (m_file_input.size() < 240) {
      m_file_input.push_back(static_cast<char>(key));
    } else {
      m_status = "File path is too long.";
    }
  }

  if (show_prompt && m_prompt == prompt::load_file) {
    m_status = "Load binary at 0x0000: " + m_file_input +
               "_  Enter=load Esc=cancel";
  } else if (show_prompt && m_prompt == prompt::dump_file) {
    m_status = "Dump 64 KiB to: " + m_file_input +
               "_  Enter=dump Esc=cancel";
  }
  m_redraw = true;
}

void emulator::handle_register_prompt(int key) {
  if (key == 27) {
    m_editing = '\0';
    m_edit_value.clear();
    m_status = "Register edit cancelled.";
  } else if (key == KEY_BACKSPACE || key == 127 || key == 8) {
    if (!m_edit_value.empty()) m_edit_value.pop_back();
  } else if (key == '\n' || key == '\r' || key == KEY_ENTER) {
    if (!m_edit_value.empty()) {
      unsigned value = 0;
      for (char digit : m_edit_value) {
        value = value * 16 + static_cast<unsigned>(
          std::isdigit(static_cast<unsigned char>(digit))
            ? digit - '0'
            : std::toupper(static_cast<unsigned char>(digit)) - 'A' + 10);
      }
      switch (m_editing) {
        case 'a': m_cpu.AC = static_cast<types::byte>(value); m_status = "Updated AC."; break;
        case 'x': m_cpu.X = static_cast<types::byte>(value); m_status = "Updated X."; break;
        case 'y': m_cpu.Y = static_cast<types::byte>(value); m_status = "Updated Y."; break;
        case 's': m_cpu.SP = static_cast<types::byte>(value); m_status = "Updated SP."; break;
        case 't': m_cpu.SR = static_cast<types::byte>(value); m_status = "Updated SR."; break;
        case 'p': m_cpu.PC = static_cast<types::word>(value); m_status = "Updated PC."; break;
        default: break;
      }
    }
    m_editing = '\0';
    m_edit_value.clear();
  } else if (std::isxdigit(static_cast<unsigned char>(key))) {
    const unsigned max_digits = m_editing == 'p' ? 4u : 2u;
    if (m_edit_value.size() < max_digits) {
      m_edit_value.push_back(static_cast<char>(
        std::toupper(static_cast<unsigned char>(key))));
    } else {
      const char* name = m_editing == 'a' ? "AC" : m_editing == 'x' ? "X" :
                         m_editing == 'y' ? "Y" : m_editing == 's' ? "SP" :
                         m_editing == 't' ? "SR" : "PC";
      m_editing = '\0';
      m_edit_value.clear();
      m_status = std::string(name) + " accepts only " +
                 std::to_string(max_digits * 4) + "-bit values; edit cancelled.";
    }
  }

  if (m_editing != '\0') {
    const char* name = m_editing == 'a' ? "AC" : m_editing == 'x' ? "X" :
                       m_editing == 'y' ? "Y" : m_editing == 's' ? "SP" :
                       m_editing == 't' ? "SR" : "PC";
    m_status = std::string(name) + " hex: 0x" + m_edit_value +
               "_  Enter=apply Esc=cancel";
  }
  m_redraw = true;
}

void emulator::handle_control_key(int key) {
  switch (key) {
    case 17: // Ctrl+Q
      m_quit = true;
      break;
    case 0: // Ctrl+Space
      m_running = !m_running;
      m_next_cycle = std::chrono::steady_clock::now();
      m_status = m_running ? "Clock started." : "Clock paused.";
      m_redraw = true;
      break;
    case 14: // Ctrl+N
      if (!m_running) step_cpu();
      break;
    case 21: // Ctrl+U
      m_frequency = std::min(1000000u, m_frequency * 10);
      m_status = "Clock frequency increased.";
      m_redraw = true;
      break;
    case 4: // Ctrl+D
      m_frequency = std::max(1u, m_frequency / 10);
      m_status = "Clock frequency decreased.";
      m_redraw = true;
      break;
    case 13: // Ctrl+M
      m_prompt = prompt::memory;
      m_memory_input.clear();
      m_status = "Memory: enter 0x1234 or 0x1000-0x10FF.";
      m_redraw = true;
      break;
    case 23: // Ctrl+W
      m_prompt = prompt::write;
      m_write_default_address = m_cpu.PC;
      m_write_input.clear();
      m_status = memory_write_prompt(m_write_input, m_write_default_address);
      m_redraw = true;
      break;
    case 12: // Ctrl+L
      m_prompt = prompt::load_file;
      m_file_input.clear();
      m_status = "Load binary or assembly at 0x0000: _  Enter=load Esc=cancel";
      m_redraw = true;
      break;
    case 2: // Ctrl+B
      m_prompt = prompt::dump_file;
      m_file_input.clear();
      m_status = "Dump 64 KiB to: _  Enter=dump Esc=cancel";
      m_redraw = true;
      break;
    case 18: // Ctrl+R
      m_cpu.reset();
      m_next_cycle = std::chrono::steady_clock::now();
      m_status = "CPU reset.";
      m_redraw = true;
      break;
    case 15: // Ctrl+O
      m_ui.show_memory_overview();
      m_status = "Memory overview restored.";
      m_redraw = true;
      break;
    case 1: // Ctrl+A
    case 24: // Ctrl+X
    case 25: // Ctrl+Y
    case 19: // Ctrl+S
    case 16: // Ctrl+P
    case 20: // Ctrl+T
      m_editing = key == 1 ? 'a' : key == 24 ? 'x' : key == 25 ? 'y' :
                  key == 19 ? 's' : key == 16 ? 'p' : 't';
      m_edit_value.clear();
      m_status = std::string(m_editing == 'a' ? "AC" : m_editing == 'x' ? "X" :
                             m_editing == 'y' ? "Y" : m_editing == 's' ? "SP" :
                             m_editing == 't' ? "SR" : "PC") +
                 " hex: 0x_  Enter=apply Esc=cancel";
      m_redraw = true;
      break;
    default: {
      const auto input = encode_key_input(key);
      m_memory.write(memory_bus::INPUT_REGISTER, input);
      char message[40];
      std::snprintf(message, sizeof(message), "Input register: 0x%02X.",
                    static_cast<unsigned>(input));
      m_status = message;
      m_redraw = true;
      break;
    }
  }
}

void emulator::process_clock() {
  const auto now = std::chrono::steady_clock::now();
  const auto interval = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
    std::chrono::duration<double>(1.0 / m_frequency));
  unsigned cycles = 0;
  while (m_running && now >= m_next_cycle && cycles < 10000) {
    step_cpu(false);
    m_next_cycle += interval;
    ++cycles;
  }
}

void emulator::render() {
  m_ui.render(m_running, m_frequency, m_status);
}

} // namespace emulator_app
