#include "cpu/mos6502.hpp"
#include "peripherals/display/ansi_display.hpp"

#include <cstdio>
#include <array>
#include <algorithm>

int main() {
  using namespace types;

  constexpr size_t MEMSIZE = 0xFFFF + 1; // 0xFFFF should be a valid address
  struct : i_memory {
    ansi_display<23, 13> display;
    byte m[MEMSIZE] = { 0x0 };
    byte operator[](word a) const override {
      if (a >= 0x2000 && a < 0x2FFF) return display[a - 0x2000];
      return m[a];
    }
    byte& operator[](word a) override {
      if (a >= 0x2000 && a < 0x2FFF) return display[a - 0x2000];
      return m[a];
    }
  } memory;

  printf("Setting up memory...\n");

  const std::vector<byte> program = {
    0xA2, 0x00, // LDX #$00
    0xA9, 0x00, // LDA #$00

    0x9D, 0x00, 0x20, // STA $2000,X
    0xE8, // INX
    0x18, // CLC
    0x69, 0x01, // ADC #$01
    0xE0, 0x00, // CPX #$00
    0xD0, 0xF5, // BNE -11

    0xA9, 0x01, // LDA #$01
    0x8D, 0x2B, 0x21, // STA $2101
    0x4C, 0x14, 0x06 // JMP $6014
  };

  for (size_t i = 0; i < program.size(); ++i) {
    memory[0x0600 + i] = program[i];
  }

  memory[mos6502::RES_LB] = 0x00; // Reset vector set to address 0x0600
  memory[mos6502::RES_HB] = 0x06;
  memory[mos6502::IRQ_LB] = 0x00; // Interrupt vector as well (for now)
  memory[mos6502::IRQ_HB] = 0x06; // Could be triggered by BRK (0x00)
  
  printf("Setting up MOS6502...\n");
  mos6502 cpu(memory);
  
  auto simple_debugger = [&]() {
    static size_t cycle = 1;
    printf("\n%lu. cycle\n", cycle++);

    printf("[CPU]\n");
    printf("  AC [0x%02X] (%d)\n", cpu.AC, cpu.AC);
    printf("  X  [0x%02X] (%d)\n", cpu.X, cpu.X);
    printf("  Y  [0x%02X] (%d)\n", cpu.Y, cpu.Y);
    printf("  SP [0x%02X]\n", cpu.SP);
    printf("  PC [0x%04X] (NV-BDIZC)\n", cpu.PC);
    printf("  SR [0x%02X]   (%u%u%u%u%u%u%u%u)\n", cpu.SR, (cpu.SR & N) >> 7, (cpu.SR & V) >> 6, (cpu.SR & U) >> 5, (cpu.SR & B) >> 4, (cpu.SR & D) >> 3, (cpu.SR & I) >> 2, (cpu.SR & Z) >> 1, (cpu.SR & C) >> 0);

    printf("[STACK]\n");
    constexpr int stack_eps = 3;
    for (int idx = std::max<int>(0, cpu.SP - stack_eps); idx <= std::min<int>(255, cpu.SP + stack_eps); idx++) {
      if (idx == cpu.SP) printf ("> "); else printf("  ");
      printf("[0x%04X] 0x%02X\n", idx + (0x01 << 8), memory[idx + (0x01 << 8)]);
    }

    printf("[PROGRAM]\n");
    constexpr int program_eps = 5;
    for (int idx = std::max<int>(0, cpu.PC - program_eps); idx <= std::min<int>(MEMSIZE - 1, cpu.PC + program_eps); idx++) {
      if (idx == cpu.PC) printf ("> "); else printf("  ");
      printf("[0x%04X] 0x%02X\n", idx, memory[idx]);
    }

    printf("Press any key to step...");
    getchar();
  };

  printf("Setup finished, starting execution...\n\n");
  simple_debugger();

  try {
    while(true)
      cpu.tick(/*simple_debugger*/);
  }
  catch (const std::exception& e) {
    printf("%s\n", e.what());
  }
  catch(const char* str) {
    printf("%s\n", str);
  }
  catch(...) {
    printf("Unknown error occoured.\n");
  }

  return 0;
}