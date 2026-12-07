#pragma once

#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "i_drawable.hpp"
#include "label.hpp"

namespace grimoire {

class panel final : public i_drawable {
public:
  explicit panel(std::string title);
  ~panel() override;

  panel(panel const&) = delete;
  panel& operator=(panel const&) = delete;

  template<class T, class... Args>
  T& add(Args&&... args) {
    static_assert(std::is_base_of_v<i_drawable, T>);
    auto content = std::make_unique<T>(std::forward<Args>(args)...);
    T& reference = *content;
    m_contents.push_back(std::move(content));
    return reference;
  }

  void set_title(std::string title);
  void set_geometry(int x, int y, int width, int height);
  void render();
  void draw(WINDOW* window) override;

private:
  label m_title;
  std::vector<std::unique_ptr<i_drawable>> m_contents;
  WINDOW* m_window = nullptr;
  int m_x = 0;
  int m_y = 0;
  int m_width = 0;
  int m_height = 0;
};

} // namespace grimoire
