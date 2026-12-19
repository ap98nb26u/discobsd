# GCC xtensa-esp32-elf toolchain
# ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

_HOST_OSNAME!=	uname -s

XTENSA_GCC_PREFIX!=if [ x"${_HOST_OSNAME}" = x"Linux" ] ; then \
			echo "/opt/xtensa-esp-elf/bin/xtensa-esp32-elf" ; \
		else \
			echo "/does/not/exist" ; \
		fi

_AS=		-gcc
_CC=		-gcc
_CPP=		-cpp
_LD=		-ld
_SIZE=		-size
_OBJCOPY=	-objcopy
_OBJDUMP=	-objdump

AS=		${XTENSA_GCC_PREFIX}${_AS}
CC=		${XTENSA_GCC_PREFIX}${_CC}
CPP=		${XTENSA_GCC_PREFIX}${_CPP}
LD=		${XTENSA_GCC_PREFIX}${_LD}
SIZE=		${XTENSA_GCC_PREFIX}${_SIZE}
OBJCOPY=	${XTENSA_GCC_PREFIX}${_OBJCOPY}
OBJDUMP=	${XTENSA_GCC_PREFIX}${_OBJDUMP}
