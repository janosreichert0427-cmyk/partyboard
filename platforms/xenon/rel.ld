SECTIONS {
  rel_data : { *(.data .data.* .sdata .sdata.*) }
  rel_bss  : { *(.sbss .sbss.* .bss .bss.*) }
}
