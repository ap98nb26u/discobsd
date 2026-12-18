#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

SUBDIR=	libc_aout \
	startup-${MACHINE_ARCH} libc libm libcurses libtermlib \
	libutil libvmf libtcl libreadline libgpanel libwiznet

all:		$(SUBDIR)

$(SUBDIR):	FRC
		d=$@; ${SUBDIR_MAKE}

FRC:

install:
		for d in $(SUBDIR); do \
			${SUBDIR_MAKE} DESTDIR=${DESTDIR} install || exit 1; done

clean:
		rm -f a.out core *.s *.o *.a *~
		-for d in $(SUBDIR); do ${SUBDIR_MAKE} clean; done
