#include "dashboard.hpp"
#include "controls_view.hpp"
#include "cpu_view.hpp"
#include "memory_view.hpp"
#include "monitor_view.hpp"
#include <algorithm>
#include <ncurses.h>

using namespace grimoire;

dashboard::dashboard(mos6502& cpu, i_memory& memory,
          std::array<types::byte, 0x0400> const& display_frame,
          bool const& text_mode, types::word const& last_zero_page_access)
  : m_text_mode(text_mode) {
  monitor_view::init_colors();

  m_panels[0] = std::make_unique<panel>("MEMORY");
  m_memory_view = &m_panels[0]->add<memory_view>(
    cpu, memory, last_zero_page_access);
  m_panels[1] = std::make_unique<panel>("CPU");
  m_panels[1]->add<cpu_view>(cpu, memory);
  m_panels[2] = std::make_unique<panel>(
    text_mode ? "MONITOR 32x32 ASCII" : "MONITOR 32x32 COLOR");
  m_panels[2]->add<monitor_view>(display_frame, text_mode);
  m_panels[3] = std::make_unique<panel>("CONTROLS");
  m_controls_view = &m_panels[3]->add<controls_view>();
  resize();
}

void dashboard::show_memory_section(types::word start, types::word end, bool centered) {
  m_memory_view->show_section(start, end, centered);
}

void dashboard::show_memory_overview() {
  m_memory_view->show_overview();
}

void dashboard::resize() {
  const int rows = getmaxy(stdscr);
  const int cols = getmaxx(stdscr);
  if (rows == m_rows && cols == m_cols) return;
  m_rows = rows;
  m_cols = cols;

  if (rows < 4 || cols < 12) {
    for (auto& current_panel : m_panels) {
      if (current_panel) current_panel->set_geometry(0, 0, 0, 0);
    }
    return;
  }

  const int top_height = std::max(3, rows - 6);
  int widths[3];
  if (cols >= 128) {
    constexpr int cpu_preferred_width = 34;
    constexpr int memory_min_width = 30;
    constexpr int monitor_width = 66;
    widths[1] = std::min(cpu_preferred_width,
                          cols - memory_min_width - monitor_width - 2);
    widths[2] = monitor_width;
    widths[0] = cols - widths[1] - widths[2] - 2;
  } else {
    const int panel_width = std::max(3, (cols - 2) / 3);
    widths[0] = panel_width;
    widths[1] = panel_width;
    widths[2] = cols - panel_width * 2 - 2;
  }

  m_panels[0]->set_geometry(0, 0, widths[0], top_height);
  m_panels[1]->set_geometry(widths[0] + 1, 0, widths[1], top_height);
  m_panels[2]->set_geometry(widths[0] + widths[1] + 2, 0,
                            widths[2], top_height);
  const int controls_y = std::min(top_height, rows - 1);
  m_panels[3]->set_geometry(0, controls_y, cols, rows - controls_y);
}

void dashboard::render(bool running, unsigned frequency, std::string const& status) {
  resize();
  if (m_rows < 4 || m_cols < 12) {
    werase(stdscr);
    mvwaddnstr(stdscr, 0, 0,
                "Resize terminal to at least 12 columns by 4 rows.",
                std::max(0, m_cols));
    wnoutrefresh(stdscr);
    return;
  }
  m_controls_view->set_state(running, frequency, status);
  m_panels[2]->set_title(
    m_text_mode ? "MONITOR 32x32 ASCII" : "MONITOR 32x32 COLOR");
  for (auto& current_panel : m_panels) {
    current_panel->render();
  }
  doupdate();
}