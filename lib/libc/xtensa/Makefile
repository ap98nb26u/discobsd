#
# Copyright (c) 1987 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
# Machine dependent routines for the Xtensa are located here
#
TOPSRC!=cd ../../..; pwd
include ${TOPSRC}/share/mk/sys.mk

ALL		= gen string sys

xtensa.a:	${ALL}
		-mkdir tmp
		for i in ${ALL}; do (cd tmp; $(AR) x ../$$i/$$i.a); done
		$(AR) cr $@ `ls tmp/*.o | sort`
		rm -rf tmp

${ALL}:	FRC
	d=$@; ${SUBDIR_MAKE} DEFS="${DEFS}"

FRC:

tags:
		for d in ${ALL}; do \
			${SUBDIR_MAKE} TAGSFILE=../${TAGSFILE} tags; \
		done

clean:
		for d in ${ALL}; do ${SUBDIR_MAKE} clean; done
		rm -rf *.a tmp *~

depend:
		for d in ${ALL}; do \
			${SUBDIR_MAKE} DEFS="${DEFS}" depend; done
