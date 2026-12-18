TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

all:
	d=retro; ${SUBDIR_MAKE}
	d=linux; ${SUBDIR_MAKE}

install:
	d=retro; ${SUBDIR_MAKE} install

clean:
	d=retro; ${SUBDIR_MAKE} clean
	d=linux; ${SUBDIR_MAKE} clean
