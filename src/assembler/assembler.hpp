#pragma once
#include <iosfwd>
#include <optional>
#include <string>

namespace assembler {
  std::optional<std::string> assemble(std::istream& is, std::ostream& os);
}
