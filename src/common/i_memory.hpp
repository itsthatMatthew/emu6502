#pragma once
#include "types.hpp"

struct i_memory {
  virtual types::byte operator[](types::word address) const = 0;
  virtual types::byte& operator[](types::word address) = 0;
};
