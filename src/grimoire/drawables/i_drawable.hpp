#pragma once

#include <ncurses.h>

namespace grimoire {

class i_drawable {
public:
  virtual ~i_drawable() = default;
  virtual void draw(WINDOW* window) = 0;
};

}