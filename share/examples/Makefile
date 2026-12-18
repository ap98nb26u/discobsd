# Public Domain.  2023/02/21 - Christopher Hettrick
TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

all cleandir depend lint tags:

# A port's examples (share/examples/${MACHINE}, esp32 and gba so far) are
# cross-built by that port's image rules (sys/arch/*/conf/Makefile.inc),
# not by this directory's all, but their objects still have to go on
# "make clean".
clean:
	if [ -f ${SRCDIR}/${MACHINE}/Makefile ]; then ${MAKE} -C ${SRCDIR}/${MACHINE} clean; fi

install:
	${INSTALL} -d ${DESTDIR}/usr/share/examples
	(cd ${SRCDIR} && tar cf - --exclude=.machine .) | (cd ${DESTDIR}/usr/share/examples && tar xpf -)
