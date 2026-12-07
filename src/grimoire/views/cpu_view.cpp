#include "cpu_view.hpp"
#include "grimoire/drawables/label.hpp"
#include <algorithm>
#include <cstdio>
#include <ncurses.h>
#include <string_view>

using namespace grimoire;

cpu_view::cpu_view(mos6502& cpu, i_memory& memory) : m_cpu(cpu), m_memory(memory) {
  m_registers.push_back(std::make_unique<text_box>(
    1, "AC", [&cpu] { return cpu.AC; }, 2, true));
  m_registers.push_back(std::make_unique<text_box>(
    5, "X", [&cpu] { return cpu.X; }, 2, true));
  m_registers.push_back(std::make_unique<text_box>(
    9, "Y", [&cpu] { return cpu.Y; }, 2, true));
  m_registers.push_back(std::make_unique<text_box>(
    13, "SP", [&cpu] { return cpu.SP; }, 2));
  m_registers.push_back(std::make_unique<text_box>(
    17, "PC", [&cpu] { return cpu.PC; }, 4));
  m_registers.push_back(std::make_unique<text_box>(
    21, "SR", [&cpu] { return cpu.SR; }, 2));
}

void cpu_view::draw(WINDOW* window) {
  if (!window) return;
  if (getmaxy(window) < 30 || getmaxx(window) < 20) {
    if (getmaxy(window) > 2 && getmaxx(window) > 3) {
      label(1, 2, "Needs 20x30").draw(window);
    }
    return;
  }
  for (auto& register_box : m_registers) {
    register_box->draw(window);
  }

  constexpr char status_labels[] = "N V U B D I Z C";
  label(25, 0, status_labels, true).draw(window);
  const int status_x = std::max(1, (getmaxx(window) -
    static_cast<int>(sizeof(status_labels) - 1)) / 2);
  for (int i = 0; i < 8; ++i) {
    const int x = status_x + i * 2;
    mvwaddch(window, 26, x, (m_cpu.SR & (1u << (7 - i))) ? '1' : '0');
  }

  const auto decoded = m_cpu.decode(m_memory[m_cpu.PC]);
  const auto mnemonic = decoded.mnemonic;
  const auto mode_separator = mnemonic.find('<');
  const auto mode_end = mnemonic.find('>', mode_separator);
  char instruction[48];
  if (mode_separator != std::string_view::npos &&
      mode_end != std::string_view::npos) {
    const auto mode = mnemonic.substr(mode_separator + 1,
                                      mode_end - mode_separator - 1);
    std::snprintf(instruction, sizeof(instruction), "NEXT: %.*s <%.*s>",
                  static_cast<int>(mode_separator), mnemonic.data(),
                  static_cast<int>(mode.size()), mode.data());
  } else {
    std::snprintf(instruction, sizeof(instruction), "NEXT: %.*s",
                  static_cast<int>(mnemonic.size()), mnemonic.data());
  }
  label(28, 0, instruction, true).draw(window);
}