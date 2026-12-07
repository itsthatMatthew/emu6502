# EMU6502

![Emulator running in the terminal](./docs/media/emulator.png)

This is a 6502 emulator project. Its main goal is to provide a visual
representation of the processor's inner workings, down to the individual instruction level.

The porject uses ncurses, hence it's only compatible with supporting Linux distros. Ncurses needs to be installed if you want to build and/or run the emulator:

```sh
sudo apt install ncurses-dev cmake g++ -y
```

You can build the project with cmake from the repo's root directory. Once finished, you can simply run the emulator in your terminal window.

```sh
cmake -S . -B build
cmake --build build --parallel

./build/emu6502
```

The emulator starts with zeroed memory when no file is supplied. To load a
binary memory image or assemble a source file at startup, pass its path:

```sh
./build/emu6502 examples/assemblies/display_test.asm
./build/emu6502 program.bin
```

Assembly sources are recognized by their text syntax, so the file extension
does not matter. Binary files are loaded directly. Startup loading happens
before the debugger opens; invalid input is reported in the terminal.

## Assembler

Builds an assembler CLI alongside the emulator:

```sh
./build/emu6502-assembler snake.asm -o snake.bin
```

The source extension is unrestricted. If `-o` is omitted, the assembler writes
the source filename with a `.bin` extension. The output is always a zero-filled
64 KiB memory image, with assembled sections placed at their `.org` addresses,
ready to load into the emulator with `Ctrl+L`.

Mnemonics and directives are case-insensitive; labels and `.define` names are
case-sensitive. Supported directives are `.org`, `.define`, `.include`,
`.byte`, `.word`, and `.text`. Includes are resolved relative to the including
file. Numeric literals may be decimal (`42`), hexadecimal (`$2A` or `0x2A`),
binary (`%00101010`), or quoted characters (`'A'`). Standard 6502 immediate,
zero-page, absolute, indexed, indirect, and relative addressing forms are
supported; zero-page versus absolute is selected from the resolved operand
value. For example, `LDA #$2A`, `LDA $20,X`, `LDA ($20),Y`, and `BNE loop`.

## Terminal debugger

![Manually writing into memory and resettnig the program counter](./docs/media/memory_manip.gif)

The ncurses frontend shows separate zero-page, stack, program, and vector views,
CPU registers with centered hexadecimal values and boxes (plus centered decimal
values after the boxes for AC, X, and Y), and the 32x32 monitor backed
by `0x0200-0x05FF`. The CPU panel also shows the mnemonic for the instruction
at the current PC along with its addressing mode. A terminal of at least
128 columns by 40 rows is recommended to show the complete double-width monitor;
192 columns lets the memory panel use 16-byte rows. The CPU panel stays compact
so additional terminal width goes to memory. Memory rows adapt to 4-, 8-, or
16-byte widths and stay aligned from address `0x0000`. The zero-page view shows
four rows centered around the CPU's most recent zero-page read or write, with
that address highlighted. Memory rows include byte offsets above the values and
show printable ASCII alongside them whenever the panel is wide enough.

Controls are activated with Ctrl held:

- `Ctrl+Space`: start or pause the emulated clock.
- `Ctrl+N`: execute one instruction while paused.
- `Ctrl+T`: reset the CPU registers and load the program counter from the reset
  vector. Loading a memory file also resets the CPU after a successful load.
- `Ctrl+U` / `Ctrl+D`: increase or decrease the clock frequency by a factor of
  10.
- `Ctrl+L`: load a binary or assembly file. Binary files are loaded starting at
  `0x0000`; files larger than 64 KiB are rejected, and shorter files replace
  only their corresponding initial memory bytes. Assembly files are assembled
  as full memory images. A successful load resets the CPU from the reset vector.
- `Ctrl+B`: dump the complete 64 KiB memory address space to a binary file.
  Enter a path to load or dump; Escape cancels.
- `Ctrl+W`: write a byte to memory. Enter a value to write it at the PC captured
  when the prompt opened, or enter `ADDRESS VALUE` to choose another address.
  Values accept 1-2 hex digits; addresses accept 1-4.
- `Ctrl+A`, `Ctrl+X`, `Ctrl+Y`, `Ctrl+S`, `Ctrl+R`, `Ctrl+P`: edit AC, X, Y,
  SP, SR, or PC in hexadecimal;
  byte registers (including SP) accept up to 2 hex digits, while PC accepts up
  to 4; press Enter to apply or Escape to cancel. Overlong input cancels the edit.
- `Ctrl+M`: enter an address (for a centered neighboring-memory view) or a
  `START-END` range, such as `0x0200-0x05FF`; oversized ranges are clipped.
- `Ctrl+O`: return to the overview with zero-page, stack, heap, and vector sections.
- `Ctrl+Q`: quit.

Other key events are written once per input event to `0xFFF0` as a byte.
Printable keys and ASCII control characters use their ASCII values. Arrow keys
map to `0x80`-`0x83` (up, down, left, right), Home/End/Page Up/Page Down/Insert/
Delete map to `0x84`-`0x89`, and F1-F12 map to `0x90`-`0x9B`. Unknown terminal
key codes map to `0xFF`. Keys typed into active memory, register, load, or dump
prompts are consumed by that prompt.

At `0xFFF1`, bit 7 draws the framebuffer at `0x0200-0x05FF`, bit 6 clears that
source buffer, and bit 0 selects the display mode on draw (`0` for the
`rrrgggbb` color palette, `1` for ASCII text). Clearing happens before drawing:
`0xC0` clears the buffer and presents a blank frame, while `0x40` clears the
buffer without changing the currently displayed frame or its mode. A draw
without bit 6 preserves the source buffer. In text mode, printable ASCII bytes
(`0x20-0x7E`) are shown and other values appear as spaces. For example, write
`0x80` to draw in color mode or `0x81` to draw in text mode.

## Memory layout for the emulator architecture

CPU writes to the ROM range (`0x0600-0x0FFF`) raise a memory-protection fault
and stop execution with an error message. The emulator does not currently have
a dedicated memory-fault interrupt, so the fault does not use the IRQ vector.
Host-side memory loading and debugger edits can still modify ROM.

Each page is used differently by the processor, here is a comprehensive list of them.

```text
 Width    Page   Usage                                  
      ┌─ ┌──────┬─────────────┐                         
  256 │  │0x0000│Zero Page    │                         
      ├─ ├──────┼─────────────┤                         
  256 │  │0x0100│Stack        │                         
      ├─ ├──────┼─────────────┤                         
      │  │0x0200│PPU          │                         
 1024 │  │0x0300│image buffer │                         
      │  │0x0400│(32x32 pixels│                         
      │  │0x0500│in row order)│                         
      ├─ ├──────┼─────────────┤                         
      │  │0x0600│ROM          │                         
      │  │0x0700│             │                         
 2560 │  │0x0800│ (loadable)  │                         
      │  │ ...  │             │                         
      │  │0x0E00│             │                         
      │  │0x0F00│             │                         
      ├─ ├──────┼─────────────┤                         
      │  │0x1000│RAM          │                         
      │  │0x1100│             │                         
61184 │  │0x1200│ (loadable   │                         
      │  │ ...  │ +writable)  │                         
      │  │0xFD00│             │                         
      │  │0xFE00│             │                         
      ├─ ├──────┼─────────────┘                         
  256 │  │0xFF00│Aux ┌──────┬──────────────────┐ ─┐     
      └─ └──────┴─── │0xFF00│Last key pressed  │  │ 2   
                     │0xFF01│Draw-call register│  │     
                     ├──────┼──────────────────┤ ─┤     
                     │ ...  │Unused            │  │ 248 
                     ├──────┼──────────────────┤ ─┤     
         Vector space│0xFFFA│NMI low byte      │  │     
                     │0xFFFB│NMI high byte     │  │     
                     │0xFFFC│RES low byte      │  │ 6   
                     │0xFFFD│RES high byte     │  │     
                     │0xFFFE│IRQ low byte      │  │     
                     │0xFFFF│IRQ high byte     │  │     
                     └──────┴──────────────────┘ ─┘     
```
