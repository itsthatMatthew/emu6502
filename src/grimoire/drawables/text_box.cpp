#include "text_box.hpp"
#include "label.hpp"
#include <algorithm>
#include <cstdio>
#include <ncurses.h>
#include <utility>

using namespace grimoire;

text_box::text_box(int row, std::string name, std::function<unsigned()> value,
         int digits, bool show_decimal)
  : m_row(row), m_name(std::move(name)), m_value(std::move(value)),
    m_digits(digits), m_show_decimal(show_decimal) {}

void text_box::draw(WINDOW* window) {
  if (!window) return;
  char hex_value[16];
  char decimal_value[16];
  const unsigned value = m_value();
  std::snprintf(hex_value, sizeof(hex_value), "0x%0*X", m_digits, value);
  std::snprintf(decimal_value, sizeof(decimal_value), "(%u)", value);

  const int value_width = m_digits + 2;
  const int box_width = value_width + 2;
  const int x = std::max(1, (getmaxx(window) - box_width) / 2);
  label caption(m_row, 0, m_name, true);
  caption.draw(window);
  mvwaddch(window, m_row + 1, x, ACS_ULCORNER);
  mvwhline(window, m_row + 1, x + 1, ACS_HLINE, value_width);
  mvwaddch(window, m_row + 1, x + value_width + 1, ACS_URCORNER);
  mvwaddch(window, m_row + 2, x, ACS_VLINE);
  mvwaddnstr(window, m_row + 2, x + 1, hex_value, value_width);
  mvwaddch(window, m_row + 2, x + value_width + 1, ACS_VLINE);
  if (m_show_decimal) {
    mvwaddstr(window, m_row + 2, x + box_width + 1, decimal_value);
  }
  mvwaddch(window, m_row + 3, x, ACS_LLCORNER);
  mvwhline(window, m_row + 3, x + 1, ACS_HLINE, value_width);
  mvwaddch(window, m_row + 3, x + value_width + 1, ACS_LRCORNER);
}