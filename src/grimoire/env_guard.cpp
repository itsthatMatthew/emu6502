#include "grimoire/env_guard.hpp"
#include <ncurses.h>
#include <stdexcept>
#include <termios.h>
#include <unistd.h>

using namespace grimoire;

env_guard::env_guard() {
  initscr();
  cbreak();
  nonl();
  noecho();
  curs_set(0);
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);
  termios input_settings{};
  if (tcgetattr(STDIN_FILENO, &input_settings) == -1) {
    endwin();
    throw std::runtime_error("Unable to read terminal input settings.");
  }
  input_settings.c_iflag &= static_cast<tcflag_t>(~IXON);
  if (tcsetattr(STDIN_FILENO, TCSANOW, &input_settings) == -1) {
    endwin();
    throw std::runtime_error("Unable to configure terminal control-key input.");
  }
  start_color();
  use_default_colors();

  init_pair(1, COLOR_CYAN, -1);
  init_pair(2, COLOR_WHITE, COLOR_BLUE);
  init_pair(3, COLOR_YELLOW, -1);

  clear();
  refresh();
}

env_guard::~env_guard() {
  endwin();
}

void env_guard::clear() const { ::clear(); }
void env_guard::refresh() const { ::refresh(); }

std::optional<int> env_guard::poll_key() const {
  const int ch = getch();
  if (ch == ERR) return std::nullopt;
  return ch;
}