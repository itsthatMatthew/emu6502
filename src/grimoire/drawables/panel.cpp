#include "panel.hpp"
#include <ncurses.h>
#include <stdexcept>
#include <utility>

using namespace grimoire;

panel::panel(std::string title)
  : m_title(0, 2, std::move(title)) {}

panel::~panel() {
  if (m_window) delwin(m_window);
}

void panel::set_title(std::string title) {
  m_title.set_text(std::move(title));
}

void panel::set_geometry(int x, int y, int width, int height) {
  if (x == m_x && y == m_y && width == m_width && height == m_height) return;
  if (m_window) {
    delwin(m_window);
    m_window = nullptr;
  }
  m_x = x;
  m_y = y;
  m_width = width;
  m_height = height;
}

void panel::render() {
  if (m_width <= 0 || m_height <= 0) return;
  if (!m_window) {
    m_window = newwin(m_height, m_width, m_y, m_x);
    if (!m_window) {
      throw std::runtime_error("Unable to create ncurses dashboard panel.");
    }
    keypad(m_window, TRUE);
  }
  draw(m_window);
  wnoutrefresh(m_window);
}

void panel::draw(WINDOW* window) {
  if (!window) return;
  werase(window);
  box(window, 0, 0);
  m_title.draw(window);
  for (auto& content : m_contents) {
    content->draw(window);
  }
}