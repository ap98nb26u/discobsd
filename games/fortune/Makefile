TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

CFLAGS		+= -O -Wall
LIBS            = -lc

OBJS            = fortune.o
MAN		= fortune.0
MANSRC		= fortune.6

all:            fortune $(MAN) fortunes.dat

fortune:        $(OBJS)
		${CC} ${CFLAGS} ${LDFLAGS} -o fortune.elf ${OBJS} ${LIBS}
		$(OBJDUMP) -S fortune.elf > fortune.dis
		$(SIZE) fortune.elf
		$(ELF2AOUT) fortune.elf $@ && rm fortune.elf

strfile:	strfile.c
		${HOST_CC} -o $@ $<

unstr:		unstr.c
		${HOST_CC} -ansi -o $@ $<

# Prebuilt and kept in the source directory.
vpath fortunes.dat ${SRCDIR}
fortunes.dat:   #fortunes strfile
		./strfile -r fortunes

fortunes:       scene obscene
		cp ${SRCDIR}/scene fortunes
		echo "%-" >> fortunes
		cat ${SRCDIR}/obscene >> fortunes

$(MAN):         $(MANSRC)
		$(MANROFF) $< > $@

clean:
		rm -f *.o *.0 *.elf $(MAN) fortune strfile unstr fortunes *.elf *.dis tags *~

install:        all
		${INSTALL} fortune ${DESTDIR}/usr/games/
		cp $(MAN) $(DESTDIR)/usr/share/man/cat6/
		cp ${SRCDIR}/fortunes.dat $(DESTDIR)/usr/games/lib/

#$(OBJS):        fortune.h

# --- auto-added: force relink when crt0.o/libc.a change ---
fortune: $(OBJTOP)/lib/crt0.o $(OBJTOP)/lib/libc.a
