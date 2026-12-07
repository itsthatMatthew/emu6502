#include "label.hpp"
#include <algorithm>
#include <ncurses.h>
#include <utility>

using namespace grimoire;

label::label(int row, int column, std::string text, bool centered)
  : m_row(row), m_column(column), m_text(std::move(text)),
    m_centered(centered) {}

void label::set_text(std::string text) {
  m_text = std::move(text);
}

void label::draw(WINDOW* window) {
  if (!window || m_text.empty()) return;
  const int width = getmaxx(window);
  const int column = m_centered
    ? std::max(1, (width - static_cast<int>(m_text.size())) / 2)
    : m_column;
  if (column < 0 || column >= width - 1) return;
  mvwaddnstr(window, m_row, column, m_text.c_str(), width - column - 1);
}