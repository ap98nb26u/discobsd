TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

BINDIR=		/usr/bin

PROG=		bc

OBJS=		${PROG}.o

MAN=		${PROG}.0
MANSRC=		${PROG}.1

YFLAGS=

all:		${PROG} ${MAN}

${PROG}:	${OBJS}
		${CC} ${CFLAGS} ${LDFLAGS} -o $@.elf ${OBJS} ${LIBS}
		${OBJDUMP} -S $@.elf > $@.dis
		${SIZE} $@.elf
		${ELF2AOUT} $@.elf $@ && rm $@.elf

${MAN}:		${MANSRC}
		${MANROFF} $< > $@

clean:
		rm -f *.o *.elf ${MAN} ${PROG} *.dis tags *~ y.tab.[ch]

install:	all ${SRCDIR}/lib.b
		${INSTALL} -c -m 444 ${SRCDIR}/lib.b ${DESTDIR}/usr/share/misc
		${INSTALL} ${PROG} ${DESTDIR}${BINDIR}/${PROG}
		cp ${MAN} ${DESTDIR}/usr/share/man/cat1/

# --- auto-added: force relink when crt0.o/libc.a change ---
${PROG}: $(OBJTOP)/lib/crt0.o $(OBJTOP)/lib/libc.a
