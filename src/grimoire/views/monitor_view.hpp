#pragma once

#include "common/types.hpp"
#include "grimoire/drawables/i_drawable.hpp"
#include <array>

namespace grimoire {

class monitor_view final : public i_drawable {
public:
  monitor_view(std::array<types::byte, 0x0400> const& frame,
               bool const& text_mode);

  static void init_colors();
  void draw(WINDOW* window) override;

private:
  std::array<types::byte, 0x0400> const& m_frame;
  bool const& m_text_mode;

  static short monitor_pair(types::byte value);
};

} // namespace grimoire
