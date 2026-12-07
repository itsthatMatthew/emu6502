#pragma once

#include "common/i_memory.hpp"
#include "cpu/mos6502.hpp"
#include "grimoire/drawables/panel.hpp"
#include <array>
#include <memory>
#include <string>

namespace grimoire {

class memory_view;
class controls_view;

class dashboard {
public:
  dashboard(mos6502& cpu, i_memory& memory,
            std::array<types::byte, 0x0400> const& display_frame,
            bool const& text_mode, types::word const& last_zero_page_access);
  dashboard(dashboard const&) = delete;
  dashboard& operator=(dashboard const&) = delete;

  void show_memory_section(types::word start, types::word end, bool centered);
  void show_memory_overview();
  void resize();
  void render(bool running, unsigned frequency, std::string const& status);

private:
  std::array<std::unique_ptr<panel>, 4> m_panels;
  bool const& m_text_mode;
  memory_view* m_memory_view = nullptr;
  controls_view* m_controls_view = nullptr;
  int m_rows = 0;
  int m_cols = 0;
};

} // namespace grimoire
