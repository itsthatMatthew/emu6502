#pragma once

#include <string>
#include "i_drawable.hpp"

namespace grimoire {

class label final : public i_drawable {
public:
  label(int row, int column, std::string text, bool centered = false);
  
  void set_text(std::string text);
  void draw(WINDOW* window) override;
private:
  int m_row;
  int m_column;
  std::string m_text;
  bool m_centered;
};

} // namespace grimoire
