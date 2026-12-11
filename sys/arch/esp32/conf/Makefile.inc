BOARD?=		M5BASIC
KERNDIR=	${TOPSRC}/sys/arch/esp32/compile/${BOARD}
KERN=		unix
ROM=		${KERNDIR}/${KERN}.bin
QEMU?=		/opt/qemu-esp-9.2.2/bin/qemu-system-xtensa
# USB serial port of the board (CH9102F: ttyACM*, CP2104: ttyUSB*)
ESPPORT?=	/dev/ttyACM0

#
# Root filesystem: a bare filesystem (no MBR) built from distrib/base/mi
# plus md.esp32, for sd0b, the second partition of the TF card; swap is
# sd0c.  The generic full-disk image of the top-level Makefile does not
# fit this layout, so PORT_CUSTOM_FSIMAGE switches it off.
#
PORT_CUSTOM_FSIMAGE=	1
FS_MBYTES=	32
FSIMG=		${TOPSRC}/distrib/esp32/rootfs.img

distrib/esp32/_manifest: distrib/base/mi distrib/esp32/md.esp32
	cat distrib/base/mi distrib/esp32/md.esp32 > $@

${FSIMG}: distrib/esp32/_manifest
	rm -f $@
	$(MAKE) -C ${TOPSRC}/share/examples/esp32 DESTDIR=${DESTDIR} install
	$(FSUTIL) --new --size=`expr $(FS_MBYTES) \* 1024` \
	    --manifest=distrib/esp32/_manifest $@ ${DESTDIR}

# Build the root straight on the card's sd0b, filling the partition:
#   make MACHINE=esp32 MACHINE_ARCH=xtensa SDCARD=/dev/sdX installfs
installfs: distrib/esp32/_manifest
	@[ -n "${SDCARD}" ] || (echo "SDCARD not defined." && exit 1)
	$(MAKE) -C ${TOPSRC}/share/examples/esp32 DESTDIR=${DESTDIR} install
	sudo sfdisk --part-type ${SDCARD} 2 b7
	sudo sfdisk --part-type ${SDCARD} 3 b8
	sudo $(FSUTIL) --new --partition=2 \
	    --manifest=distrib/esp32/_manifest ${SDCARD} ${DESTDIR}
	sudo $(FSUTIL) --check --partition=2 ${SDCARD}
	sync

installflash:
	esptool --chip esp32 -p ${ESPPORT} write-flash \
	    0x1000 ${ROM}

# Build the kernel in ${KERNDIR} if needed and run it under
# Espressif's QEMU.
qemu:
	cd ${KERNDIR} && $(MAKE) flash.bin
	timeout --foreground 15 ${QEMU} -nographic -machine esp32 \
	    -drive file=${KERNDIR}/flash.bin,if=mtd,format=raw; true

.PHONY: installfs installflash qemu
