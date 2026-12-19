# Copyright (c) 1986 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
# This makefile is designed to be run as:
#	make
#
# The `make' will compile everything, including a kernel, utilities
# and a root filesystem image.

TOPSRC!=	pwd

# Override the default port with:
# $ make MACHINE=pic32 MACHINE_ARCH=mips
#
MACHINE		?= stm32
MACHINE_ARCH	?= $(strip $(if $(filter pic32,$(MACHINE)),mips,\
    $(if $(filter esp32 esp32s3,$(MACHINE)),xtensa,arm)))

DESTDIR?=	${TOPSRC}/distrib/obj/destdir.${MACHINE}
RELEASEDIR?=	${TOPSRC}/distrib/obj/releasedir

# /etc/localtime target: which zone the etc distribution symlinks it to,
# under /usr/share/zoneinfo. Override at make time, e.g. LOCALTIME=Japan;
# unset it keeps the historical default so existing builds are unchanged.
LOCALTIME?=	Canada/Mountain

# Per-port build configuration and debug/load targets live in the port's
# own include (sys/arch/${MACHINE}/conf/Makefile.inc). It is read HERE,
# near the top, so a port can override the generic filesystem knobs below
# (and define its own ${FSIMG}: rule) before anything lists $(FSIMG) as a
# prerequisite. A port that supplies its own root-image rule and installfs
# sets PORT_CUSTOM_FSIMAGE (see gba). Keep `all' the default goal even
# though the include may define other targets (help, mgba, ...) first.
.DEFAULT_GOAL := all
-include sys/arch/${MACHINE}/conf/Makefile.inc

# Filesystem and swap sizes (generic default; a port may override these
# in its conf/Makefile.inc).
FS_MBYTES	?= 200
U_MBYTES	?= 200
SWAP_MBYTES	?= 2

# Root filesystem image. Generic ports build a full disk image WITH an MBR
# partition table (root=#1, swap=#2, optional /home=#3), written to the SD
# card from sector 0. A port needing a different layout sets FSIMG and
# PORT_CUSTOM_FSIMAGE and provides its own ${FSIMG}: rule in its
# conf/Makefile.inc (e.g. gba's bare, ROM-embedded image).
FSIMG		?= ${TOPSRC}/distrib/${MACHINE}/sdcard.img

# Set this to the device name for your SD card.  With this
# enabled you can use "make installfs" to copy the sdcard.img
# to the SD card.

#SDCARD          = /dev/sdb

#
# C library options: passed to libc makefile.
# See lib/libc/Makefile for explanation.
#
DEFS		=

FSUTIL=		${TOPSRC}/tools/bin/fsutil

# Where share/mk/sys.mk puts this MACHINE's objects. EXAMPLES_MAKE runs a
# make in the object directory of the port's examples (share/examples/
# ${MACHINE}), which its image rules build and install.
OBJTOP?=	${TOPSRC}/obj/${MACHINE}
EXAMPLES_MAKE=	mkdir -p ${OBJTOP}/share/examples/${MACHINE} && \
		${MAKE} -C ${OBJTOP}/share/examples/${MACHINE} \
		    -f ${TOPSRC}/share/examples/${MACHINE}/Makefile TOPSRC=${TOPSRC}

-include Makefile.user

SUBDIR=		share lib bin sbin libexec usr.bin usr.sbin games

all:		build
		$(POST_ALL)

build:		symlinks tools
		$(MAKE) kernel
		$(MAKE) -C etc DESTDIR=${DESTDIR} distrib-dirs
		$(MAKE) -C include includes
		for dir in ${SUBDIR} ; do \
			${MAKE} -C $$dir || exit 1; done
		for dir in ${SUBDIR} ; do \
			${MAKE} -C $$dir DESTDIR=${DESTDIR} install || exit 1; done

distribution:	build
		${MAKE} -C etc MACHINE=${MACHINE} DESTDIR=${DESTDIR} LOCALTIME=${LOCALTIME} distribution
		$(MAKE) fs

tools:
		${MAKE} -C tools MACHINE=${MACHINE} install

kernel:		tools
		${MAKE} -C sys/arch/${MACHINE}/compile all

fs:		$(FSIMG)

# Generic (MBR full-disk) root filesystem image. A port with its own image
# layout defines ${FSIMG}: in its conf/Makefile.inc and sets
# PORT_CUSTOM_FSIMAGE, which switches this generic rule off.
ifndef PORT_CUSTOM_FSIMAGE
${FSIMG}:	distrib/${MACHINE}/md.${MACHINE} distrib/base/mi.home
		rm -f $@ distrib/$(MACHINE)/_manifest
		cat distrib/base/mi distrib/$(MACHINE)/md.$(MACHINE) > distrib/$(MACHINE)/_manifest
		$(FSUTIL) --repartition=fs=$(FS_MBYTES)M:swap=$(SWAP_MBYTES)M:fs=$(U_MBYTES)M $@
		${FSUTIL} --new --partition=1 --manifest=distrib/${MACHINE}/_manifest $@ ${DESTDIR}
# In case you need a separate /home partition,
# uncomment the following line.
		$(FSUTIL) --new --partition=3 --manifest=distrib/base/mi.home $@ distrib/home
endif

# A port whose kernels link the root filesystem image for the memory disk's
# md0a (options MD_ROOTIMAGE, see sys/conf/mdroot.mk) names those kernels
# (compile directories) in MDROOT_KERNELS in its conf/Makefile.inc.
# `make fs' then puts ${MDROOT_SRC} - ${FSIMG} unless the port builds a
# separate, smaller root image for this - where they link it, with
# distrib/${MACHINE}/fstab.md as its /etc/fstab, if that file exists, since
# that copy roots on md0a - and relinks them.
ifdef MDROOT_KERNELS
MDROOT_IMG?=	${TOPSRC}/sys/arch/${MACHINE}/dev/rootfs.img
MDROOT_SRC?=	$(FSIMG)

fs:		mdroot

mdroot:		$(MDROOT_SRC)
		cp $(MDROOT_SRC) $(MDROOT_IMG)
		if [ -f distrib/${MACHINE}/fstab.md ]; then \
			d=`mktemp -d`; mkdir -p $$d/etc; \
			cp distrib/${MACHINE}/fstab.md $$d/etc/fstab; \
			( cd $$d && $(FSUTIL) --add $(MDROOT_IMG) etc/fstab ); \
			rm -rf $$d; \
		fi
		for k in $(MDROOT_KERNELS); do \
			$(MAKE) -C sys/arch/${MACHINE}/compile/$$k all || exit 1; \
		done

.PHONY:		mdroot
endif

release:
		${MAKE} -C etc MACHINE=${MACHINE} RELEASEDIR=${RELEASEDIR} release

# Every object of the SUBDIRs is in ${OBJTOP}, together with the
# include/machine link; "make clean" in one of them leaves its *.d.
clean:
		rm -f *~
		rm -f include/machine
		rm -rf ${OBJTOP}

cleantools:
		${MAKE} -C tools clean

cleankernel:
		${MAKE} -C sys/arch/${MACHINE}/compile -k clean

cleanfs:
		rm -f distrib/$(MACHINE)/_manifest
		rm -f $(FSIMG)
ifdef MDROOT_KERNELS
		rm -f $(MDROOT_SRC) $(MDROOT_IMG)
endif
		$(POST_CLEANFS)

cleanall:	cleantools clean cleankernel

symlinks:
		rm -f include/machine
		${MAKE} -C include machine-link

# Generic installfs (dd a full-disk image to the SD card). A port without a
# full-disk image overrides installfs in its conf/Makefile.inc and sets
# PORT_CUSTOM_FSIMAGE, which switches this generic rule off.
ifndef PORT_CUSTOM_FSIMAGE
installfs:
		@[ -n "${SDCARD}" ] || (echo "SDCARD not defined." && exit 1)
		@[ -f $(FSIMG) ] || $(MAKE) $(FSIMG)
		sudo dd bs=1M if=${FSIMG} of=${SDCARD}
endif

.PHONY:		all build distribution release tools kernel symlinks \
		${FSIMG} fs installfs \
		clean cleantools cleanfs cleanall
