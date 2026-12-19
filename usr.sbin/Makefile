#
# Public domain - 1996/10/24 - sms
#
#	@(#)Makefile	1.2 (2.11BSD) 1997/6/27
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

# GBA-only: slipd needs the link-cable UART's /dev/sio.
MDSUBDIR!=if [ x"${MACHINE}" = x"gba" ] ; then \
		echo "slipd" ; \
	else \
		echo "" ; \
	fi

SUBDIR=	chroot cron disktool iostat mkpasswd pstat talloc \
	update vipw ${MDSUBDIR}

# TODO: devupdate

all:	${SUBDIR}

${SUBDIR}: FRC
	d=$@; ${SUBDIR_MAKE} all

FRC:

install: FRC
	for d in ${SUBDIR}; do \
		${SUBDIR_MAKE} DESTDIR=${DESTDIR} install || exit 1; done

clean:
	/bin/rm -f a.out core *.s *.o *.dis *.elf *~ errs
	for d in ${SUBDIR}; do ${SUBDIR_MAKE} clean; done
