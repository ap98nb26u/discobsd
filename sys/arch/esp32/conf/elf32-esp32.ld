/*
 * Linker script for ESP32 user executables (sys.mk.inc selects it).
 *
 * One process at a time runs in the user window, SRAM1 0x3FFE8000-
 * 0x3FFFFFFF as the data view sees it (USERRAM in kern_esp32.ldscript,
 * USER_DATA_START/END in machparam.h; change them together and rebuild
 * all of userland).  The instruction view reads the same RAM in reverse
 * word order, so the text sits at the bottom of the window and runs
 * from an instruction-view address that ends at 0x400B8000; the kernel
 * reverses its words when it loads it.  Its load address (LMA) is the
 * data-view one, so that elf2aout lays out text, then data.
 * PHDRS keeps the text in a segment of its own, read-only: linked with
 * -N it would be writable, and elf2aout would take it for data.
 */
OUTPUT_FORMAT("elf32-xtensa-le")
ENTRY(_start)

PHDRS
{
  text PT_LOAD FLAGS(5);  /* R X */
  data PT_LOAD FLAGS(6);  /* R W */
}

SECTIONS
{
  .text (0x400B8000 - SIZEOF(.text)) : AT(0x3FFE8000)
  {
    *(.literal .text .literal.* .text.* .stub .gnu.linkonce.t.*)
    . = ALIGN(4);
  } :text
  PROVIDE (_etext = .);
  PROVIDE (etext = .);

  .data (0x3FFE8000 + SIZEOF(.text)) : AT(0x3FFE8000 + SIZEOF(.text))
  {
    __data_start = . ;
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    *(.data .data.* .gnu.linkonce.d.*)
    . = ALIGN(4);
  } :data
  _edata = .; PROVIDE (edata = .);

  __bss_start = .;
  .bss :
  {
    *(.dynbss .bss .bss.* .gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(4);
  }
  _end = .; PROVIDE (end = .);

  .comment 0 : { *(.comment) }
  /DISCARD/ :
  {
    *(.note.GNU-stack) *(.gnu_debuglink) *(.gnu.lto_*)
    *(.eh_frame) *(.eh_frame_hdr) *(.gcc_except_table)
  }
}
