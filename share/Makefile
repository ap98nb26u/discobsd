#
# Public domain - 1996/10/21 - sms
#
#	@(#)Makefile	1.1 (2.11BSD) 1996/11/29
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

SUBDIR		= dict examples man misc zoneinfo

all:		${SUBDIR}

${SUBDIR}: 	FRC
		d=$@; ${SUBDIR_MAKE}

FRC:

install: 	FRC
		for d in ${SUBDIR}; do \
			${SUBDIR_MAKE} DESTDIR=${DESTDIR} install || exit 1; done

clean:
		rm -f *~
		for d in ${SUBDIR}; do ${SUBDIR_MAKE} clean; done
