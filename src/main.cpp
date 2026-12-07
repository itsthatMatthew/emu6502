#include "emulator/emulator.hpp"
#include "emulator/memory_bus.hpp"

#include <iostream>
#include <string>
#include <utility>

int main(int argc, char** argv) {
  if (argc > 2) {
    std::cerr << "Usage: " << argv[0] << " [memory-file]\n";
    return 2;
  }

  emulator_app::memory_bus memory;
  if (argc == 2) {
    std::string error;
    if (!memory.load_memory_file(argv[1], error)) {
      std::cerr << error << '\n';
      return 1;
    }
  }

  emulator_app::emulator app(std::move(memory));
  return app.run();
}
