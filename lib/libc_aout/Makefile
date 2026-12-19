#
# libc_aout - a.out libraries, built with a.out utilities
#
TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

SUBDIR=	startup libc libm libcurses libtermlib \
	libreadline libgpanel libwiznet

all install:
	for d in ${SUBDIR}; do \
		${SUBDIR_MAKE} $@ || exit 1; \
	done

clean:
	rm -f *~ *.o *.a
	for d in ${SUBDIR}; do \
		${SUBDIR_MAKE} clean; \
	done
