#pragma once

#include "grimoire/drawables/i_drawable.hpp"
#include <string>

namespace grimoire {

class controls_view final : public i_drawable {
public:
  void set_state(bool running, unsigned frequency, std::string const& status);
  void draw(WINDOW* window) override;

private:
  bool m_running = false;
  unsigned m_frequency = 0;
  std::string m_status;
};

} // namespace grimoire
