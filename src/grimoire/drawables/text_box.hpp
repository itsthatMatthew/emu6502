#pragma once

#include <functional>
#include <string>
#include "i_drawable.hpp"

namespace grimoire {

class text_box final : public i_drawable {
public:
  text_box(int row, std::string name, std::function<unsigned()> value,
           int digits, bool show_decimal = false);

  void draw(WINDOW* window) override;
private:
  int m_row;
  std::string m_name;
  std::function<unsigned()> m_value;
  int m_digits;
  bool m_show_decimal;
};

} // namespace grimoire
