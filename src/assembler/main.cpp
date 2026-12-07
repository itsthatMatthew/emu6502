#include "assembler.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

void print_usage(char const* program) {
  std::cerr << "Usage: " << program << " <source-file> [-o <output-file>]\n";
}

} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--help") {
    print_usage(argv[0]);
    return 0;
  }
  if (argc != 2 && argc != 4) {
    print_usage(argv[0]);
    return 2;
  }
  if (argc == 4 && std::string_view(argv[2]) != "-o") {
    print_usage(argv[0]);
    return 2;
  }

  const std::filesystem::path input(argv[1]);
  std::filesystem::path output;
  if (argc == 4) {
    output = argv[3];
  } else {
    output = input;
    output.replace_extension(".bin");
  }

  assembler::compiler compiler;
  if (const auto error = compiler.assemble(input, output)) {
    std::cerr << *error << '\n';
    return 1;
  }
  std::cout << "Wrote 64 KiB memory image to " << output.string() << ".\n";
  return 0;
}
