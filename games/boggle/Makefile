#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
#	@(#)Makefile	5.3 (Berkeley) 9/7/85
#
TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

CFLAGS  	+= -O -Wall
OBJS    	= boggle.o
MAN             = boggle.0
MANSRC          = boggle.6

all:            boggle bogdict ${MAN}

boggle:         ${OBJS}
		${CC} ${CFLAGS} ${LDFLAGS} -o $@.elf ${OBJS} ${LIBS}
		$(OBJDUMP) -S $@.elf > $@.dis
		$(SIZE) $@.elf
		$(ELF2AOUT) $@.elf $@ && rm $@.elf

bogdict:        comp ${SRCDIR}/sfile
		sed -f ${SRCDIR}/sfile ${TOPSRC}/share/dict/words | uniq | ./comp > bogdict

comp:           comp.c
		${HOST_CC} -O $< -o $@

${MAN}:         ${MANSRC}
		${MANROFF} $< > $@

clean:
		rm -f *.o *.0 *.dis core boggle comp bogdict

install:
		${INSTALL} boggle ${DESTDIR}/usr/games/
		${INSTALL} -m 644 bogdict ${DESTDIR}/usr/games/lib/bogdict
		cp ${MAN} ${DESTDIR}/usr/share/man/cat6/

# --- auto-added: force relink when crt0.o/libc.a change ---
boggle: $(OBJTOP)/lib/crt0.o $(OBJTOP)/lib/libc.a
