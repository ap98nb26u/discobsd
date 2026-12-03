/*
 * Copyright (c) 1987 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include "SYS.h"

ENTRY(ptrace)
	movi	a10, errno	/* -1 is a legitimate result: */
	movi	a11, 0		/* clear errno so that the */
	s32i	a11, a10, 0	/* caller can tell */
	SYSARGS(SYS_ptrace)
	syscall
	bnez	a5, __cerror
	retw
END(ptrace)
