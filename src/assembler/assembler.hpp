#pragma once

#include "common/types.hpp"

#include <array>
#include <filesystem>
#include <optional>
#include <string>

namespace assembler {

class compiler {
public:
  using memory_image = std::array<types::byte, 0x10000>;

  static bool is_assembly_source(std::filesystem::path const& input);
  std::optional<std::string> assemble(std::filesystem::path const& input,
                                     memory_image& memory) const;
  std::optional<std::string> assemble(std::filesystem::path const& input,
                                     std::filesystem::path const& output) const;
};

} // namespace assembler
