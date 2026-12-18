#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

SUBDIR          = adventure atc backgammon battlestar boggle btlgammon \
                  caesar cribbage fortune hangman mille monop pom pig quiz \
                  robots rogue sail snake trek \
                  banner aclock arithmetic bcd factor fish morse \
                  number ppt wump primes rain worm worms canfield

all:            $(SUBDIR)

$(SUBDIR):      FRC
		d=$@; ${SUBDIR_MAKE}

FRC:

install:
		for d in $(SUBDIR); do \
			${SUBDIR_MAKE} DESTDIR=$(DESTDIR) install || exit 1; done

clean:
		rm -f a.out core *.s *.o *.dis *.elf
		-for d in $(SUBDIR); do ${SUBDIR_MAKE} clean; done
