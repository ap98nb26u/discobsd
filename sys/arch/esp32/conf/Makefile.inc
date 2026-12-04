BOARD?=		M5BASIC
KERNDIR=	${TOPSRC}/sys/arch/esp32/compile/${BOARD}
KERN=		unix
ROM=		${KERNDIR}/${KERN}.bin
QEMU?=		/opt/qemu-esp-9.2.2/bin/qemu-system-xtensa
# USB serial port of the board (CH9102F: ttyACM*, CP2104: ttyUSB*)
ESPPORT?=	/dev/ttyACM0
FSIMG=		${TOPSRC}/distrib/esp32/rootfs.img

installflash:
	esptool --chip esp32 -p ${ESPPORT} write-flash \
	    0x1000 ${ROM} 0x100000 ${FSIMG}

# Build the kernel in ${KERNDIR} if needed and run it under
# Espressif's QEMU.
qemu:
	cd ${KERNDIR} && $(MAKE) flash.bin
	timeout --foreground 15 ${QEMU} -nographic -machine esp32 \
	    -drive file=${KERNDIR}/flash.bin,if=mtd,format=raw; true

.PHONY: installflash qemu
