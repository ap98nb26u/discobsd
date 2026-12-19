/*
 * Kernel linker script for the ESP32 (LX6) build.
 */

MEMORY {
    IRAM    (rx)   : ORIGIN = 0x40080000, LENGTH = 128K	/* vectors + kernel text */
    KDRAM   (rw!x) : ORIGIN = 0x3FFB0000, LENGTH = 56K	/* kernel rodata/data/bss */
    U0AREA  (rw!x) : ORIGIN = 0x3FFBE000, LENGTH = 4K	/* u0: USIZE */
    UAREA   (rw!x) : ORIGIN = 0x3FFBF000, LENGTH = 4K	/* u: USIZE, kernel stack */
    USERRAM (rw!x) : ORIGIN = 0x3FFE8000, LENGTH = 96K	/* user window, D view */
}

u0			= ORIGIN(U0AREA);
u			= ORIGIN(UAREA);
u_end			= ORIGIN(UAREA) + LENGTH(UAREA);
_kstack_top		= u_end;

__user_data_start	= ORIGIN(USERRAM);
__user_data_end		= ORIGIN(USERRAM) + LENGTH(USERRAM);
/* The same window seen through the instruction bus (word-reversed). */
__user_text_start	= 0x400A0000;
__user_text_end		= 0x400B8000;

ENTRY(_start)

SECTIONS {
    .vectors : {
        KEEP(*(.vectors))
    } > IRAM

    .text : {
        *(.literal .literal.* .text .text.*)
        *(.vectors.literal)
    } > IRAM

    .rodata : {
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } > KDRAM

    .data : {
        *(.data .data.*)
        . = ALIGN(4);
    } > KDRAM

    .bss (NOLOAD) : {
        . = ALIGN(4);
        _bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > KDRAM
}

ASSERT(_vector_table == ORIGIN(IRAM), "vector table must be at the start of IRAM")
ASSERT(LENGTH(U0AREA) == 4096 && LENGTH(UAREA) == 4096, "u/u0 size must match USIZE in machparam.h")
