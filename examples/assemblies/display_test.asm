.include "emulator_common.asm"

.org PROGRAM_START

init:
  lda #$00 ; start_address := zero_page[0] + zero_page[1] = 0x0200
  sta $00
  lda #$02
  sta $01
  ldx #4   ; x = 4

page_loop:
  ldy #0   ; y = 0

fill_loop:
  tya           ; a = y
  sta ($00),y   ; display[start_address + y] = a
  iny           ; y++
  bne fill_loop ; if (y != 0) jump fill_loop

  inc $01       ; zero_page[1]++ := start_address += 0x0100
  dex           ; x--
  bne page_loop ; if (x != 0) jump page_loop

  ; draw call
  lda #DRAW_CALL
  sta DISPLAY_REGISTER

finish:
  JMP finish

.org VECTOR_SPACE_START
.word $0600 ; NMI
.word $0600 ; RES
.word $0600 ; IRQ
