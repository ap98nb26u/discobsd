#
# ESP32 userland build settings, read at the end of share/mk/sys.mk.
#
# User programs link for the user window in SRAM1 (USERRAM in
# kern_esp32.ldscript): text at its bottom, run through the instruction
# view, then data, bss, heap and the stack, through the data view.
# Same flags as sys.mk, own script.
#
LDFLAGS=-N -nostartfiles -fno-dwarf2-cfi-asm \
	${LDWARN} \
	-T${TOPSRC}/sys/arch/esp32/conf/elf32-esp32.ld \
	${TOPSRC}/lib/crt0.o -L${TOPSRC}/lib
