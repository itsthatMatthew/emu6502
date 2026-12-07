#pragma once

#include "common/types.hpp"
#include "cpu/mos6502.hpp"
#include "grimoire/env_guard.hpp"
#include "grimoire/views/dashboard.hpp"
#include "emulator/memory_bus.hpp"
#include <chrono>
#include <string>

namespace emulator_app {

class emulator {
public:
  explicit emulator(memory_bus memory = {});
  int run();

private:
  enum class prompt {
    none,
    memory,
    write,
    load_file,
    dump_file
  };

  grimoire::env_guard m_environment;
  memory_bus m_memory;
  mos6502 m_cpu;
  grimoire::dashboard m_ui;
  prompt m_prompt = prompt::none;
  bool m_running = false;
  bool m_quit = false;
  unsigned m_frequency = 10;
  char m_editing = '\0';
  types::word m_write_default_address = 0;
  std::string m_edit_value;
  std::string m_memory_input;
  std::string m_write_input;
  std::string m_file_input;
  std::string m_status;
  std::chrono::steady_clock::time_point m_next_cycle;
  std::chrono::steady_clock::time_point m_last_render;
  bool m_redraw = true;

  void step_cpu(bool force_redraw = true);
  void handle_key(int key);
  void handle_memory_prompt(int key);
  void handle_write_prompt(int key);
  void handle_file_prompt(int key);
  void handle_register_prompt(int key);
  void handle_control_key(int key);
  void process_clock();
  void render();
};

} // namespace emulator_app
