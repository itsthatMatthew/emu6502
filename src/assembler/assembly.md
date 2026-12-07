# 6502 assembler syntax

The assembler accepts source text with any file extension. Semicolons begin
comments, and labels are written as `name:`. Instruction mnemonics and
directives are case-insensitive. Labels and names defined with `.define` are
case-sensitive.

## Directives

- `.org address` sets the address for the following output.
- `.define NAME value` defines a case-sensitive constant. A comma after the
  name is optional.
- `.include "path"` inserts another source file. Relative paths are resolved
  from the including file.
- `.byte value, ...`, `.word value, ...`, and `.text "string"` emit data.
  `.byte` also accepts quoted strings and character literals.

## Values and addressing

Values may be decimal (`42`), hexadecimal (`$2A` or `0x2A`), binary
(`%00101010`), or a single-quoted character (`'A'`). Strings and characters
support `\\`, `\'`, `\"`, `\n`, `\r`, `\t`, and `\0` escapes.

The assembler supports the official 6502 instructions and their implemented
addressing modes: implied (`NOP`), accumulator (`ASL A` or `ASL`), immediate
(`#value`), zero-page and absolute (selected from the resolved address),
zero-page/absolute indexed with `,X` or `,Y`, indirect (`JMP (address)`),
indexed-indirect (`LDA (address,X)`), indirect-indexed (`LDA (address),Y`),
and relative branches to a target address or label. Branches are range-checked.

The CLI emits a zero-filled 64 KiB image and places each section at its
`.org` address. To make a program start after loading into the emulator, point
the reset vector at its entry label:

```asm
.org $0600
start:
  LDA #$2A
  JMP start

.org $FFFC
.word start
```
