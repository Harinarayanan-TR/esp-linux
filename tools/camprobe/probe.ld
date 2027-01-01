ENTRY(entry)
MEMORY { iram (rx) : ORIGIN = 0x40380000, LENGTH = 32K  dram (rw) : ORIGIN = 0x3fca0000, LENGTH = 32K }
SECTIONS {
  .text : { *(.literal .literal.* .text .text.*) } > iram
  .data : { *(.rodata .rodata.* .data .data.*) . = ALIGN(4); } > dram
  .bss : { *(.bss .bss.* COMMON) } > dram
  /DISCARD/ : { *(.xt.* .comment .eh_frame*) }
}
