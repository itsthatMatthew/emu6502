#include "monitor_view.hpp"
#include "grimoire/drawables/label.hpp"
#include <ncurses.h>

using namespace grimoire;

monitor_view::monitor_view(std::array<types::byte, 0x0400> const& frame,
                           bool const& text_mode)
  : m_frame(frame), m_text_mode(text_mode) {}

void monitor_view::init_colors() {
  if (!has_colors()) return;
  if (COLORS >= 256 && COLOR_PAIRS >= 217) {
    for (short red = 0; red < 6; ++red) {
      for (short green = 0; green < 6; ++green) {
        for (short blue = 0; blue < 6; ++blue) {
          const short color = static_cast<short>(16 + red * 36 + green * 6 + blue);
          const short pair = static_cast<short>(1 + red * 36 + green * 6 + blue);
          init_pair(pair, color, color);
        }
      }
    }
    return;
  }

  const short colors[] = {COLOR_BLACK, COLOR_RED, COLOR_GREEN, COLOR_YELLOW,
                          COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE};
  for (short i = 0; i < 8 && i + 1 < COLOR_PAIRS; ++i) {
    init_pair(static_cast<short>(i + 1), colors[i], colors[i]);
  }
}

void monitor_view::draw(WINDOW* window) {
  if (!window) return;
  const int height = getmaxy(window);
  const int width = getmaxx(window);
  if (height < 34 || width < 66) {
    if (height > 2 && width > 3) {
      label(1, 2, "Needs 66x34").draw(window);
    }
    return;
  }

  for (int y = 0; y < 32; ++y) {
    for (int x = 0; x < 32; ++x) {
      const auto value = m_frame[y * 32 + x];
      if (m_text_mode) {
        const char character = value >= 0x20 && value <= 0x7E
          ? static_cast<char>(value) : ' ';
        mvwaddch(window, y + 1, x + 17, character);
      } else {
        const short pair = monitor_pair(value);
        const int pixel_column = x * 2 + 1;
        mvwaddch(window, y + 1, pixel_column, ' ' | COLOR_PAIR(pair));
        mvwaddch(window, y + 1, pixel_column + 1, ' ' | COLOR_PAIR(pair));
      }
    }
  }
}

short monitor_view::monitor_pair(types::byte value) {
  if (!has_colors()) return 0;
  if (COLORS >= 256 && COLOR_PAIRS >= 217) {
    const int red = ((value >> 5) & 0x07) * 5 / 7;
    const int green = ((value >> 2) & 0x07) * 5 / 7;
    const int blue = (value & 0x03) * 5 / 3;
    return static_cast<short>(1 + red * 36 + green * 6 + blue);
  }
  if (COLOR_PAIRS < 9) return 0;
  const int red = ((value >> 5) & 0x07) >= 4;
  const int green = ((value >> 2) & 0x07) >= 4;
  const int blue = (value & 0x03) >= 2;
  return static_cast<short>(red + green * 2 + blue * 4 + 1);
}