/// Trivial interface for something that can be stored persistently and then
/// loaded into operative memory. Implementers must support both operations.

#pragma once
#include <iosfwd>

struct i_loadable {
  virtual ~i_loadable() = default;

  virtual bool save(std::ostream& os) const = 0;
  virtual bool load(std::istream& is) = 0;
};
