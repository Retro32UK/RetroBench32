SECTIONS {
  .text : SUBALIGN(4) { *load_s.o(.text) *(.text .text.* .rodata .rodata.* .data .data.*) }
  .bss : SUBALIGN(4) { *(.bss .bss.* COMMON) }
  _end = .;
}
