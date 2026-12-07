cmake_minimum_required(VERSION 3.16)
project(emu6502 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(emu6502
  src/main.cpp
  src/cpu/mos6502.cpp
  src/cpu/execution.cpp
  src/cpu/fetch.cpp
  src/cpu/store.cpp
  src/cpu/shift_rotate_addressing.cpp
  src/grimoire/env_guard.cpp
  src/grimoire/drawables/label.cpp
  src/grimoire/drawables/text_box.cpp
  src/grimoire/drawables/panel.cpp
  src/grimoire/views/controls_view.cpp
  src/grimoire/views/cpu_view.cpp
  src/grimoire/views/dashboard.cpp
  src/grimoire/views/memory_view.cpp
  src/grimoire/views/monitor_view.cpp
  src/emulator/emulator.cpp
  src/emulator/memory_bus.cpp
  src/assembler/assembler.cpp
  )

target_include_directories(emu6502 PRIVATE src)
target_compile_options(emu6502 PRIVATE -Wall -Wextra)
target_link_libraries(emu6502 PRIVATE ncurses)

add_executable(emu6502-assembler
  src/assembler/main.cpp
  src/assembler/assembler.cpp
)

target_include_directories(emu6502-assembler PRIVATE src)
target_compile_options(emu6502-assembler PRIVATE -Wall -Wextra)
