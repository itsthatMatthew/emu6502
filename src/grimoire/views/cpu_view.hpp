#pragma once

#include "common/i_memory.hpp"
#include "cpu/mos6502.hpp"
#include "grimoire/drawables/i_drawable.hpp"
#include "grimoire/drawables/text_box.hpp"
#include <memory>
#include <vector>

namespace grimoire {

class cpu_view final : public i_drawable {
public:
  cpu_view(mos6502& cpu, i_memory& memory);

  void draw(WINDOW* window) override;

private:
  mos6502& m_cpu;
  i_memory& m_memory;
  std::vector<std::unique_ptr<text_box>> m_registers;
};

} // namespace grimoire
