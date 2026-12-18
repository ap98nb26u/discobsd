#
# Public domain - 1996/10/26 - sms
#
#	@(#)Makefile	1.3 (2.11BSD) 1999/7/21
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

SUBDIR=	chown fdisk fsck init mkfs mknod mount \
	reboot shutdown sysctl umount

all:	${SUBDIR}

${SUBDIR}: FRC
	d=$@; ${SUBDIR_MAKE} all

FRC:

install: FRC
	for d in ${SUBDIR}; do \
		${SUBDIR_MAKE} DESTDIR=${DESTDIR} install || exit 1; done

clean:
	for d in ${SUBDIR}; do ${SUBDIR_MAKE} clean; done
	rm -f *~
