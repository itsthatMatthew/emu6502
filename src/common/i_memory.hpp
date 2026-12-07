/// Trivial interface for something that can be addressed for both writing to
/// and reading from. Implementers must support both operations.

#pragma once
#include "types.hpp"

struct i_memory {
  virtual ~i_memory() = default;

  virtual types::byte operator[](types::word address) const = 0;
  virtual types::byte& operator[](types::word address) = 0;

  virtual types::byte read(types::word address) {
    return static_cast<i_memory const&>(*this)[address];
  }

  virtual void write(types::word address, types::byte value) {
    (*this)[address] = value;
  }
};
