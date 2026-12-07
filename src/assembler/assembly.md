# 6502 Assembler dialect

1. § The assembler has the following passes:
    1. Lexer;
    0. Preprocessor;
    0. Label/address resolution;
    0. Binary bytecode emission.

0. § A newline character marks a new line, in which a new expression will be evaluated separately from the previous one. There is no way to escape newline characters.

0. § Space (a32) and tab (a09) characters are considered whitespaces. There is no way to escape whitespace characters.

0. § In each line, characters after the first ';' character are considered comments, and hence will be omitted.

0. § All lines after the pre-processor run are considered to be comprised of tokens. Tokens can be exactly one of the following:
    1. A label
    0. An insturcion, containing:
        1. A mnemonic
        0. A label reference, or
        0. A value, which encodes its addressing mode.

0. § .byte
0. § .word
0. § .text