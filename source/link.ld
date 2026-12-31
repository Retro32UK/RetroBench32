ENTRY(_start)
SECTIONS {
  .image BASE : SUBALIGN(4) { _image = .; *glue.o(.text) *(.text .text.*) *(.rodata .rodata.*) _codeend = .; *(.data .data.*) }
  /* never needed at the same time: the MP3 decoder of either processor, and the memory of the other tests */
  .big : SUBALIGN(16) { *(.bss.big) }
  .bss00 ADDR(.big) : SUBALIGN(16) { *set00.o(.bss .bss.* COMMON) }
  .bss20 ADDR(.big) : SUBALIGN(16) { *set20.o(.bss .bss.* COMMON) }
  .bss MAX(ADDR(.big) + SIZEOF(.big), MAX(ADDR(.bss00) + SIZEOF(.bss00), ADDR(.bss20) + SIZEOF(.bss20))) : SUBALIGN(16) { *(.bss .bss.* COMMON) }
  _end = .;
}
