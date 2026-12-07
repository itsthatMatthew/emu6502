#include "controls_view.hpp"
#include "grimoire/drawables/label.hpp"
#include <cstdio>
#include <ncurses.h>

using namespace grimoire;

void controls_view::set_state(bool running, unsigned frequency, std::string const& status) {
  m_running = running;
  m_frequency = frequency;
  m_status = status;
}

void controls_view::draw(WINDOW* window) {
  if (!window) return;
  const int height = getmaxy(window);
  if (height > 2) {
    char controls[128];
    std::snprintf(controls, sizeof(controls),
                  "%s @ %uHz; CTRL+SPACE run/pause; CTRL+N step; CTRL+R reset; CTRL+U/D speed; CTRL+Q quit",
                  m_running ? "RUNNING" : "PAUSED", m_frequency);
    label(1, 2, controls).draw(window);
  }
  if (height > 3) {
    label(2, 2, "CTRL+W write; CTRL+L load binary; CTRL+B dump memory; CTRL+M memory; CTRL+O overview")
      .draw(window);
  }
  if (height > 4) {
    label(3, 2, "CTRL+A/X/Y/S/P/T edit registers").draw(window);
  }
  if (height > 5 && !m_status.empty()) {
    label(4, 2, m_status).draw(window);
  }
}