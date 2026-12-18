TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

CFLAGS		+= -Wall -O0

SRCS		= retro.c
OBJS		= retro.o
BIN             = retroforth
LIBS            += -ltermcap

all:            $(BIN)

$(BIN):         ${SRCS}
		${CC} ${CFLAGS} ${LDFLAGS} -o ${BIN}.elf $< ${LIBS}
		${SIZE} $(BIN).elf
		${OBJDUMP} -S $(BIN).elf > $(BIN).dis
		${ELF2AOUT} $(BIN).elf $@ && rm $(BIN).elf

clean:
		rm -f *.o *.elf $(BIN) *.elf *.dis *~

install:        all
		${INSTALL} ${BIN} ${DESTDIR}/usr/bin/
		cp ${SRCDIR}/retroImage $(DESTDIR)/usr/lib/

image:          $(BIN)
		cat image/meta.rx image/kernel.rx > core.rx
		./$(BIN) --shrink --image retroImage --with core.rx
		rm core.rx

# --- auto-added: force relink when crt0.o/libc.a change ---
$(BIN): $(OBJTOP)/lib/crt0.o $(OBJTOP)/lib/libc.a
