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
 * sigtramp has no caller, so it must call the handler with callx4:
 * a call8 overflow would read the caller's sp at sfp-12 to find
 * where a4..a7 go.  A call4 overflow saves only a0..a3, below the
 * handler's sp, which needs no caller.
 */
	.text
	.align	4
	.globl	sigtramp
	.type	sigtramp, @function
sigtramp:
	mov	a6, a2		/* handler's a2 = sig */
	mov	a7, a3		/* handler's a3 = code */
	mov	a8, a4		/* handler's a4 = &sc */
	mov	a3, a4		/* keep &sc; callx4 preserves a0..a3 */
	callx4	a5		/* handler(sig, code, scp) */
	mov	a6, a3		/* sigreturn(scp) */
	movi	a2, SYS_sigreturn
	syscall
	movi	a6, 1		/* not reached; exit(1) if sigreturn fails */
	movi	a2, SYS_exit
	syscall
END(sigtramp)
