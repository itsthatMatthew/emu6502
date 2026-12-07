#include "memory_view.hpp"
#include "grimoire/drawables/label.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <ncurses.h>

using namespace grimoire;

memory_view::memory_view(mos6502& cpu, i_memory& memory,
                         types::word const& last_zero_page_access)
  : m_cpu(cpu), m_memory(memory),
    m_last_zero_page_access(last_zero_page_access) {}

void memory_view::show_section(types::word start, types::word end, bool centered) {
  m_custom_view = true;
  m_centered_view = centered;
  m_start = start;
  m_end = end;
}

void memory_view::show_overview() {
  m_custom_view = false;
}

void memory_view::draw(WINDOW* window) {
  if (!window) return;
  const int height = getmaxy(window);
  const int width = getmaxx(window);
  if (height < 20 || width < 30) {
    if (height > 2 && width > 13) {
      label(1, 2, "Needs 30x20").draw(window);
    }
    return;
  }

  const int bytes_per_row = bytes_per_row_for_width(width);
  const int text_column = ascii_column(width, bytes_per_row);
  draw_header(window, bytes_per_row, text_column);
  if (m_custom_view) {
    draw_custom_view(window, height, bytes_per_row, text_column);
    return;
  }

  int row = 2;
  draw_formatted_label(window, row++, "ZERO PAGE NEAR 0x%02X",
                        static_cast<unsigned>(m_last_zero_page_access));
  const int zero_page_rows = 0x0100 / bytes_per_row;
  const int zero_page_center = m_last_zero_page_access / bytes_per_row;
  const int zero_page_first = std::clamp(zero_page_center - 2, 0,
                                          zero_page_rows - 4);
  draw_rows(window, static_cast<types::word>(zero_page_first * bytes_per_row),
            4, bytes_per_row, row, height - 5,
            m_last_zero_page_access, true, text_column);

  ++row;
  draw_formatted_label(window, row++, "STACK SP=0x%02X",
                        static_cast<unsigned>(m_cpu.SP));
  const auto stack_address = static_cast<types::word>(0x0100 + m_cpu.SP);
  const int first_stack_row = std::clamp(
    static_cast<int>(stack_address) / bytes_per_row - 1,
    0x0100 / bytes_per_row, (0x0200 - 3 * bytes_per_row) / bytes_per_row);
  draw_rows(window, static_cast<types::word>(first_stack_row * bytes_per_row),
            3, bytes_per_row, row, height - 5, stack_address, true, text_column);

  ++row;
  draw_formatted_label(window, row++, "PROGRAM PC=0x%04X",
                        static_cast<unsigned>(m_cpu.PC));
  const int vector_row = height - 5;
  const int program_rows = std::max(0, vector_row - 1 - row);
  const int memory_rows = 0xFFFF / bytes_per_row + 1;
  const int pc_row = m_cpu.PC / bytes_per_row;
  const int first_program_row = std::clamp(pc_row - program_rows / 2, 0,
                                        std::max(0, memory_rows - program_rows));
  draw_rows(window, static_cast<types::word>(first_program_row * bytes_per_row),
            program_rows, bytes_per_row, row, vector_row - 1, m_cpu.PC, true,
            text_column);

  label(vector_row, 2, "VECTORS").draw(window);
  draw_vector(window, vector_row + 1, "NMI", 0xFFFA);
  draw_vector(window, vector_row + 2, "RESET", 0xFFFC);
  draw_vector(window, vector_row + 3, "IRQ/BRK", 0xFFFE);
}

int memory_view::bytes_per_row_for_width(int width) {
  return width >= 90 ? 16 : width >= 50 ? 8 : 4;
}

int memory_view::ascii_column(int width, int bytes_per_row) {
  const int hex_end = 10 + (bytes_per_row - 1) * 5 + 4;
  const int available_gap = width - 1 - hex_end - bytes_per_row;
  if (available_gap < 1) return -1;
  return hex_end + std::min(3, available_gap);
}

void memory_view::draw_formatted_label(WINDOW* window, int row,
                                  char const* format, unsigned value) {
  char text[64];
  std::snprintf(text, sizeof(text), format, value);
  label(row, 2, text).draw(window);
}

void memory_view::draw_header(WINDOW* window, int bytes_per_row, int text_column) {
  constexpr char offsets[] = "0123456789ABCDEF";
  for (int column = 0; column < bytes_per_row; ++column) {
    mvwaddch(window, 1, 11 + column * 5, offsets[column]);
  }
  if (text_column >= 0) {
    label(1, text_column, bytes_per_row >= 5 ? "ASCII" : "TEXT").draw(window);
  }
}

void memory_view::draw_custom_view(WINDOW* window, int height, int bytes_per_row,
                      int text_column) {
  const int visible_rows = height - 4;
  int row = 2;
  if (m_centered_view) {
    draw_formatted_label(window, row++, "AROUND 0x%04X",
                          static_cast<unsigned>(m_start));
    const int total_rows = 0x10000 / bytes_per_row;
    const int center_row = m_start / bytes_per_row;
    const int first_row = std::clamp(center_row - visible_rows / 2, 0,
                                      total_rows - visible_rows);
    draw_rows(window, static_cast<types::word>(first_row * bytes_per_row),
              visible_rows, bytes_per_row, row, height - 1,
              m_start, true, text_column);
    return;
  }

  const int first_row = m_start / bytes_per_row;
  const int last_row = m_end / bytes_per_row;
  const int requested_rows = last_row - first_row + 1;
  const int rows_to_show = std::min(requested_rows, visible_rows);
  if (requested_rows > visible_rows) {
    char range[80];
    std::snprintf(range, sizeof(range), "RANGE 0x%04X-0x%04X (MORE)",
                  static_cast<unsigned>(m_start), static_cast<unsigned>(m_end));
    label(row++, 2, range).draw(window);
  } else {
    char range[64];
    std::snprintf(range, sizeof(range), "RANGE 0x%04X-0x%04X",
                  static_cast<unsigned>(m_start), static_cast<unsigned>(m_end));
    label(row++, 2, range).draw(window);
  }
  draw_rows(window, static_cast<types::word>(first_row * bytes_per_row),
            rows_to_show, bytes_per_row, row, height - 1,
            m_start, true, text_column, true, m_start, m_end);
}

void memory_view::draw_rows(WINDOW* window, types::word start, int count,
                int bytes_per_row, int& row, int end_row,
                types::word highlight, bool highlight_enabled,
                int text_column, bool clip_enabled,
                types::word clip_start, types::word clip_end) {
  for (int line = 0; line < count && row < end_row; ++line, ++row) {
    const unsigned base = static_cast<unsigned>(start) +
                          static_cast<unsigned>(line * bytes_per_row);
    if (base > 0xFFFF) break;
    mvwprintw(window, row, 2, "0x%04X:", base);
    bool row_highlighted = false;
    std::array<char, 16> ascii;
    ascii.fill(' ');
    for (int column = 0;
          column < bytes_per_row && base + column <= 0xFFFF; ++column) {
      const auto address = static_cast<types::word>(base + column);
      if (clip_enabled && (address < clip_start || address > clip_end)) {
        continue;
      }
      const bool highlighted = highlight_enabled && address == highlight;
      row_highlighted = row_highlighted || highlighted;
      const auto value = m_memory[address];
      ascii[column] = value >= 0x20 && value <= 0x7E
        ? static_cast<char>(value) : '.';
      if (highlighted) wattron(window, A_REVERSE | A_BOLD);
      mvwprintw(window, row, 10 + column * 5, "0x%02X",
                static_cast<unsigned>(value));
      if (highlighted) wattroff(window, A_REVERSE | A_BOLD);
    }
    if (text_column >= 0) {
      for (int column = 0; column < bytes_per_row; ++column) {
        const unsigned address = base + static_cast<unsigned>(column);
        const bool highlighted = highlight_enabled && address <= 0xFFFF &&
          address == highlight &&
          (!clip_enabled || (address >= clip_start && address <= clip_end));
        if (highlighted) wattron(window, A_REVERSE | A_BOLD);
        mvwaddch(window, row, text_column + column, ascii[column]);
        if (highlighted) wattroff(window, A_REVERSE | A_BOLD);
      }
    }
    if (row_highlighted) mvwaddch(window, row, 1, '>');
  }
}

void memory_view::draw_vector(WINDOW* window, int row, char const* name,
                  types::word address) {
  mvwprintw(window, row, 2, "%s @ 0x%04X: 0x%04X",
            name, static_cast<unsigned>(address),
            static_cast<unsigned>(m_memory[address]) +
            (static_cast<unsigned>(m_memory[address + 1]) << 8));
}