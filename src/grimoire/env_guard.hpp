#pragma once

#include <optional>

namespace grimoire {

struct env_guard {
  env_guard();
  ~env_guard();

  void clear() const;
  void refresh() const;

  std::optional<int> poll_key() const;
}; // struct env_guard;

} // namespace grimoire