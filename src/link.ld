SECTIONS {
  . = BASE;
  .text : { sys.o(.text) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); }
  .bss : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; }
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
