# Override the default port with:
# $ make MACHINE=pic32 MACHINE_ARCH=mips
#
MACHINE		?= stm32
MACHINE_ARCH	?= $(strip $(if $(filter pic32,$(MACHINE)),mips,\
    $(if $(filter esp32 esp32s3,$(MACHINE)),xtensa,arm)))

# --- Object directories ---------------------------------------------------
# SRCDIR is the directory of the Makefile that included this file. OBJDIR
# is where its objects go when it builds out of the source tree: the same
# relative path under ${OBJTOP}. A make running in OBJDIR (started by
# SUBDIR_MAKE as "make -C ${OBJDIR} -f ${SRCDIR}/Makefile") finds its
# sources through VPATH. realpath keeps the two trees comparable when
# TOPSRC was reached through a symbolic link.
SRCDIR:=	$(realpath $(dir $(firstword $(MAKEFILE_LIST))))
_TOPSRC:=	$(realpath ${TOPSRC})
OBJTOP?=	${_TOPSRC}/obj/${MACHINE}
OBJDIR:=	${OBJTOP}$(patsubst ${_TOPSRC}%,%,${SRCDIR})
ifneq (${CURDIR},${SRCDIR})
# Look up only sources in SRCDIR: a general VPATH would also find
# stale objects and archives left in the source tree by an in-place
# build and link them - exactly the mix this is meant to prevent.
SRC_SUFFIXES=	c h S s y l ex 1 2 3 4 5 6 7 8 9
$(foreach s,${SRC_SUFFIXES},$(eval vpath %.$s ${SRCDIR}))
# Some Makefiles list themselves as a prerequisite (cron, tip).
vpath Makefile ${SRCDIR}
# Sources reached through vpath are compiled by their full path, which
# would put the build machine's directory into every __FILE__ (assert,
# tcl's panics) and grow the binary. Keep it the bare file name, as an
# in-place build has it. (-fmacro-prefix-map would do, but pic32's
# gcc 4.8 lacks it.)
# -I${SRCDIR} stands in for the -I. a Makefile meant for its sources.
%.o: CFLAGS += -I. -I${SRCDIR} -Wno-builtin-macro-redefined -D__FILE__='"$(notdir $<)"'
endif

# Run make for subdirectory $$d - a shell variable of the calling loop -
# in its object directory. TOPSRC goes on the command line so that it
# beats each Makefile's own "TOPSRC!=cd ../..; pwd" (which would point
# into the object tree there) and reaches every make below through
# MAKEFLAGS.
SUBDIR_MAKE=	mkdir -p ${OBJDIR}/$$d && \
		${MAKE} -C ${OBJDIR}/$$d -f ${SRCDIR}/$$d/Makefile TOPSRC=${_TOPSRC}

# --- Build-location guard ---------------------------------------------------
# Below the top of share, lib, bin, sbin, libexec, usr.bin, usr.sbin and
# games every directory builds in its object directory, whose path names
# the MACHINE: that is what keeps two ports' objects apart and lets them
# build at the same time. So stop a build in such a directory of the
# source tree, and stop one in an object directory whose source directory
# still holds objects of an earlier build in the source tree, for the
# files generated with them (y.tab.h, grammar.c, ...) would be found
# through vpath ahead of the ones generated here. "make clean" is always
# allowed, so that it can take such objects away.
_GUARD_ONLYCLEAN:= $(if ${MAKECMDGOALS},$(if $(filter-out clean,${MAKECMDGOALS}),,yes))
_OBJSUBTREES=	share lib bin sbin libexec usr.bin usr.sbin games
_RELDIR:=	$(patsubst ${_TOPSRC}/%,%,${SRCDIR})
ifneq (${_GUARD_ONLYCLEAN},yes)
ifeq (${CURDIR},${SRCDIR})
ifneq ($(filter $(addsuffix /%,${_OBJSUBTREES}),${_RELDIR}),)
$(error ${_RELDIR} builds in ${OBJDIR}, not in the source tree: run "make -C ${_TOPSRC}/$(patsubst %/,%,$(dir ${_RELDIR})) $(notdir ${_RELDIR})" instead)
endif
else ifneq ($(wildcard ${SRCDIR}/*.o ${SRCDIR}/*.a),)
$(error ${SRCDIR} holds objects built in the source tree: run "make -C ${SRCDIR} clean" first)
endif
endif

unix=		We run DiscoBSD.
OSMAJOR=	2
OSMINOR=	7
OSREV=		${OSMAJOR}.${OSMINOR}
OSRev=		${OSMAJOR}_${OSMINOR}
OSrev=		${OSMAJOR}${OSMINOR}

DESTDIR?=	${TOPSRC}/distrib/obj/destdir.${MACHINE}
RELEASE=	${OSREV}
BUILD!=		git rev-list HEAD --count
VERSION=	${RELEASE}-${BUILD}

TOOLDIR?=	${TOPSRC}/tools
TOOLBINDIR?=	${TOOLDIR}/bin

HOST_CC?=	cc

_HOST_OSNAME!=	uname -s

# libbsd-dev package on Linux in overlay mode.
_LIBBSD_CFLAGS!=if [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			pkg-config libbsd-overlay --cflags ; \
		else \
			echo "" ; \
		fi

_LIBBSD_LIBS!=	if [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			pkg-config libbsd-overlay --libs ; \
		else \
			echo "" ; \
		fi

GCCPREFIX!=if [ x"${MACHINE_ARCH}" = x"arm" ] ; then \
		if [ x"${_HOST_OSNAME}" = x"OpenBSD" ] ; then \
			echo "/usr/local/bin/arm-none-eabi" ; \
		elif [ x"${_HOST_OSNAME}" = x"FreeBSD" ] ; then \
			echo "/usr/local/gcc-arm-embedded/bin/arm-none-eabi" ; \
		elif [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			echo "/usr/bin/arm-none-eabi" ; \
		else \
			echo "/does/not/exist" ; \
		fi \
	elif [ x"${MACHINE_ARCH}" = x"mips" ] ; then \
		if [ x"${_HOST_OSNAME}" = x"OpenBSD" ] ; then \
			echo "/usr/local/bin/mips-elf" ; \
		elif [ x"${_HOST_OSNAME}" = x"FreeBSD" ] ; then \
			echo "/usr/local/mips-elf/bin/mips-elf" ; \
		elif [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			echo "/usr/local/mips-gcc-4.8.1/bin/mips-elf" ; \
		else \
			echo "/does/not/exist" ; \
		fi \
	elif [ x"${MACHINE_ARCH}" = x"xtensa" ] ; then \
		if [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			echo "/opt/xtensa-esp-elf/bin/xtensa-${MACHINE}-elf" ; \
		else \
			echo "/does/not/exist" ; \
		fi \
	else \
		echo "/does/not/exist" ; \
	fi

CC!=	if [ x"${MACHINE_ARCH}" = x"arm" ] ; then \
		echo "${GCCPREFIX}-gcc -mcpu=cortex-m4 -mabi=aapcs -mlittle-endian -mthumb -mfloat-abi=soft -nostdinc -I${OBJTOP}/include -I${TOPSRC}/include ${INCLUDES}" ; \
	elif [ x"${MACHINE_ARCH}" = x"mips" ] ; then \
		echo "${GCCPREFIX}-gcc -mips32r2 -EL -msoft-float -nostdinc -I${OBJTOP}/include -I${TOPSRC}/include ${INCLUDES}" ; \
	elif [ x"${MACHINE_ARCH}" = x"xtensa" ] ; then \
		echo "${GCCPREFIX}-gcc -std=gnu17 -mabi=windowed -mtext-section-literals -nostdinc -I${OBJTOP}/include -I${TOPSRC}/include ${INCLUDES}" ; \
	else \
		echo "/does/not/exist" ; \
	fi

# Enable mips16e instruction set by default
COPTS!=if [ x"${MACHINE_ARCH}" = x"arm" ] ; then \
		echo "-Os -fcommon" ; \
	elif [ x"${MACHINE_ARCH}" = x"mips" ] ; then \
		echo "-Os -fcommon -mips16" ; \
	elif [ x"${MACHINE_ARCH}" = x"xtensa" ] ; then \
		echo "-Os -fcommon" ; \
	else \
		echo "" ; \
	fi

LDWARN!=if [ x"${MACHINE_ARCH}" = x"arm" -o x"${MACHINE_ARCH}" = x"xtensa" ] ; then \
		if [ x"${_HOST_OSNAME}" = x"FreeBSD" ] ; then \
			echo "" ; \
		else \
			echo "-Wl,--no-warn-rwx-segments" ; \
		fi \
	else \
		echo "" ; \
	fi

# -MD -MP make every compile emit a ".d" of the headers it pulled in;
# the "-include" at the bottom of this file re-reads them so a changed
# header rebuilds the affected object. Without this, userland compiled
# via make's built-in .c.o rule with no dependency tracking at all (the
# kernel build already does -MP -MD), so an object only rebuilt when its
# own .c changed - a changed header, or a toolchain/interworking-veneer
# flag bump, silently left stale .o's, and lib/libc/Makefile then
# re-archived libc.a from them (that is how a broken libc member once
# survived until a full clean rebuild).
# -MD (not -MMD) tracks system headers too; harmless in link-only
# commands, which compile nothing and so emit no .d.
CFLAGS=	${COPTS} -MD -MP

AFLAGS=	${ASFLAGS}

LDFLAGS=-N -nostartfiles -fno-dwarf2-cfi-asm \
	${LDWARN} \
	-T${TOPSRC}/lib/elf32-${MACHINE_ARCH}.ld \
	${OBJTOP}/lib/crt0.o -L${OBJTOP}/lib

LIBS=	-lc
LDLIBS=	${LIBS}

OBJDUMP!=if [ x"${MACHINE_ARCH}" = x"arm" ] ; then \
		echo "${GCCPREFIX}-objdump -marm -M force-thumb" ; \
	elif [ x"${MACHINE_ARCH}" = x"mips" ] ; then \
		echo "${GCCPREFIX}-objdump -mmips:isa32r2" ; \
	elif [ x"${MACHINE_ARCH}" = x"xtensa" ] ; then \
		echo "${GCCPREFIX}-objdump -mxtensa" ; \
	else \
		echo "/does/not/exist" ; \
	fi

YACC!=	if [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
		echo "byacc" ; \
	else \
		echo "yacc" ; \
	fi

YFLAGS=	-d

LD=		${GCCPREFIX}-ld
AR=		${GCCPREFIX}-ar
RANLIB=		${GCCPREFIX}-ranlib
SIZE=		${GCCPREFIX}-size
AS=		${CC} -x assembler-with-cpp -c

LEX=		flex
INSTALL=	${TOOLBINDIR}/binstall -U

TAGSFILE=	tags

#MANROFF=	nroff -man -h -Tascii
MANROFF=	mandoc -Tascii -Ios="DiscoBSD ${OSREV}"

ELF2AOUT=	${TOOLBINDIR}/elf2aout

AOUT_AOUT=	${TOOLBINDIR}/aout
AOUT_AR=	${TOOLBINDIR}/ar
AOUT_AS=	${TOOLBINDIR}/as
AOUT_LD=	${TOOLBINDIR}/ld
AOUT_NM=	${TOOLBINDIR}/nm
AOUT_RANLIB=	${TOOLBINDIR}/ranlib
AOUT_SIZE=	${TOOLBINDIR}/size
AOUT_STRIP=	${TOOLBINDIR}/strip

# Per-port settings: a port whose CPU or userland needs differ from the
# generic ${MACHINE_ARCH} defaults above (gba: an ARM7TDMI, not a
# Cortex-M; esp32: its own user-window link script) overrides them in
# sys/arch/${MACHINE}/conf/sys.mk.inc.
-include ${TOPSRC}/sys/arch/${MACHINE}/conf/sys.mk.inc

# Pull in the per-object header dependencies emitted by -MD -MP (above)
# for whatever directory the including Makefile lives in. $(wildcard)
# yields nothing on a first build, so -include stays quiet then.
#
# sys.mk is included at the TOP of each Makefile, so the "foo.o: ..."
# rules these .d files carry would otherwise become the first target
# make sees and hijack the default goal (observed: `make` started
# building abort.o instead of the library). Save the default goal
# around the include and restore it - the real first target of the
# including Makefile (defined after this) then wins as before.
__SAVED_DEFAULT_GOAL := $(.DEFAULT_GOAL)
-include $(wildcard *.d)
.DEFAULT_GOAL := $(__SAVED_DEFAULT_GOAL)
