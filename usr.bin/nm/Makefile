TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

CFLAGS		+= -Wall -I${SRCDIR}/../ar

SRCS		= nm.c
OBJS		= nm.o

all:            nm

nm:          	${OBJS}
		${CC} ${CFLAGS} ${LDFLAGS} -o nm.elf ${OBJS} ${LIBS}
		${OBJDUMP} -S nm.elf > nm.dis
		${SIZE} nm.elf
		${ELF2AOUT} nm.elf $@ && rm nm.elf

clean:
		rm -f *.o *.elf ${MAN} nm *.elf *.dis tags *~

install:        all
		${INSTALL} nm ${DESTDIR}/usr/bin/nm

lint:
		lint -havx -I../ar ${SRCS}

# --- auto-added: force relink when crt0.o/libc.a change ---
nm: $(OBJTOP)/lib/crt0.o $(OBJTOP)/lib/libc.a
