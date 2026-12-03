/*
 * Copyright (c) 1987 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#include "SYS.h"

ENTRY(sigaction)
	SYSARGS(SYS_sigaction)
	movi	a5, sigtramp
	syscall
	bnez	a5, __cerror
	retw
END(sigaction)

/*
 * sigtramp: where the kernel sends a process to run a signal handler.
 * XXX Not yet: sendsig() and sigreturn() (sig_machdep.c) are still to
 * be written, and they decide how sigtramp is entered.  Until then,
 * just exit.
 */
	.text
	.align	4
	.globl	sigtramp
	.type	sigtramp, @function
sigtramp:
	movi	a6, 1			/* exit(1) */
	movi	a2, SYS_exit
	syscall
END(sigtramp)
