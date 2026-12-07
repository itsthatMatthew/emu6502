#pragma once

#include "common/i_memory.hpp"
#include "cpu/mos6502.hpp"
#include "grimoire/drawables/i_drawable.hpp"

namespace grimoire {

class memory_view final : public i_drawable {
public:
  memory_view(mos6502& cpu, i_memory& memory,
              types::word const& last_zero_page_access);

  void show_section(types::word start, types::word end, bool centered);
  void show_overview();
  void draw(WINDOW* window) override;

private:
  mos6502& m_cpu;
  i_memory& m_memory;
  types::word const& m_last_zero_page_access;
  bool m_custom_view = false;
  bool m_centered_view = false;
  types::word m_start = 0;
  types::word m_end = 0;

  static int bytes_per_row_for_width(int width);
  static int ascii_column(int width, int bytes_per_row);
  static void draw_formatted_label(WINDOW* window, int row,
                                   char const* format, unsigned value);
  static void draw_header(WINDOW* window, int bytes_per_row, int text_column);
  
  void draw_custom_view(WINDOW* window, int height, int bytes_per_row,
                        int text_column);
  void draw_rows(WINDOW* window, types::word start, int count,
                 int bytes_per_row, int& row, int end_row,
                 types::word highlight, bool highlight_enabled,
                 int text_column, bool clip_enabled = false,
                 types::word clip_start = 0, types::word clip_end = 0);
  void draw_vector(WINDOW* window, int row, char const* name,
                   types::word address);
};

} // namespace grimoire
