# ESP32 examples: test programs, cross-built with the tree toolchain
# and installed as a.out next to their sources in
# /usr/share/examples/esp32.  fptest checks that each process keeps
# its own FPU state.  The esp32 FSIMG and installfs rules
# (sys/arch/esp32/conf/Makefile.inc) run `make install` here, and
# distrib/esp32/mi.esp32 lists what goes into the image.
TOPSRC!=cd ../../..; pwd
include ${TOPSRC}/share/mk/sys.mk

EXDIR=		/usr/share/examples/esp32
PROG=		fptest nptest
DEPS=		$(TOPSRC)/lib/crt0.o $(TOPSRC)/lib/libc.a

all:		${PROG}

fptest:		fptest.o ${DEPS}
		${CC} ${CFLAGS} ${LDFLAGS} -o $@.elf fptest.o -lc
		${ELF2AOUT} $@.elf $@ && rm -f $@.elf

nptest:		nptest.o ${DEPS}
		${CC} ${CFLAGS} ${LDFLAGS} -o $@.elf nptest.o -lc
		${ELF2AOUT} $@.elf $@ && rm -f $@.elf

install:	all
		mkdir -p ${DESTDIR}${EXDIR}
		for p in ${PROG}; do \
			${INSTALL} $$p ${DESTDIR}${EXDIR}/$$p; \
			cp $$p.c ${DESTDIR}${EXDIR}/$$p.c; \
		done
		cp Makefile ${DESTDIR}${EXDIR}/Makefile

clean:
		rm -f ${PROG} *.o *.d *.elf

-include *.d
