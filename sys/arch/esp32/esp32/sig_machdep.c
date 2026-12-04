/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)machdep.c	2.4 (2.11BSD) 1999/9/13
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/signalvar.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/buf.h>
#include <sys/map.h>
#include <sys/syslog.h>

#include <machine/frame.h>

/*
 * Send an interrupt to process.
 *
 * Stack is set up to allow trampoline code stored at u.u_sigtramp (as
 * specified by the user process) to call the user's real signal catch
 * routine, followed by sys sigreturn to the sigreturn routine below
 * (see lib/libc/xtensa/sys/sigaction.S).  After sigreturn resets the
 * signal mask, the stack, and the frame pointer, it returns to the
 * user specified pc and regs.
 */
void
sendsig(sig_t p, int sig, long mask)
{
	struct sigframe {
		struct	sigcontext sf_sc;
	};

	struct trapframe *regs = u.u_frame;
	struct sigframe *sfp;
	int oonstack;

	oonstack = u.u_sigstk.ss_flags & SA_ONSTACK;

	/*
	 * Allocate and validate space for the signal frame.
	 */
	if ((u.u_psflags & SAS_ALTSTACK) &&
	    !(u.u_sigstk.ss_flags & SA_ONSTACK) &&
	    (u.u_sigonstack & sigmask(sig))) {
		sfp = (struct sigframe *)(u.u_sigstk.ss_base +
		    u.u_sigstk.ss_size);
		u.u_sigstk.ss_flags |= SA_ONSTACK;
	} else
		/* skip the caller's a0..a3 the spill stored below sp */
		sfp = (struct sigframe *)(regs->tf_a[1] - 16);

	/*
	 * Start the handler on a 16-byte aligned stack (windowed ABI).
	 */
	sfp = (struct sigframe *)((u_int)(sfp - 1) & ~15);
	if (!(u.u_sigstk.ss_flags & SA_ONSTACK)) {
		/* syscall() checks sp-16 when sigtramp calls sigreturn */
		u_int low = (u_int)sfp - 16;
		if (low < u.u_procp->p_daddr + u.u_dsize) {
			/*
			 * Process has trashed its stack; give it an illegal
			 * instruction violation to halt it in its tracks.
			 */
			fatalsig(SIGILL);
			return;
		}
		if (u.u_procp->p_ssize < USER_DATA_END - low) {
			u.u_procp->p_ssize = (size_t)USER_DATA_END - low;
			u.u_procp->p_saddr = low;
			u.u_ssize = u.u_procp->p_ssize;
		}
	}

	/*
	 * Build the signal context to be used by sigreturn.
	 */
	sfp->sf_sc.sc_onstack = oonstack;
	sfp->sf_sc.sc_mask    = mask;
	sfp->sf_sc.sc_pc      = regs->tf_pc;
	sfp->sf_sc.sc_ps      = regs->tf_ps;
	sfp->sf_sc.sc_a[0]    = regs->tf_a[0];
	sfp->sf_sc.sc_a[1]    = regs->tf_a[1];
	sfp->sf_sc.sc_a[2]    = regs->tf_a[2];
	sfp->sf_sc.sc_a[3]    = regs->tf_a[3];
	sfp->sf_sc.sc_a[4]    = regs->tf_a[4];
	sfp->sf_sc.sc_a[5]    = regs->tf_a[5];
	sfp->sf_sc.sc_a[6]    = regs->tf_a[6];
	sfp->sf_sc.sc_a[7]    = regs->tf_a[7];
	sfp->sf_sc.sc_a[8]    = regs->tf_a[8];
	sfp->sf_sc.sc_a[9]    = regs->tf_a[9];
	sfp->sf_sc.sc_a[10]   = regs->tf_a[10];
	sfp->sf_sc.sc_a[11]   = regs->tf_a[11];
	sfp->sf_sc.sc_a[12]   = regs->tf_a[12];
	sfp->sf_sc.sc_a[13]   = regs->tf_a[13];
	sfp->sf_sc.sc_a[14]   = regs->tf_a[14];
	sfp->sf_sc.sc_a[15]   = regs->tf_a[15];
	sfp->sf_sc.sc_sar     = regs->tf_sar;
	sfp->sf_sc.sc_lbeg    = regs->tf_lbeg;
	sfp->sf_sc.sc_lend    = regs->tf_lend;
	sfp->sf_sc.sc_lcount  = regs->tf_lcount;

	/* Call signal handler. */
	regs->tf_a[0] = 0;
	regs->tf_a[1] = (u_int)sfp;
	regs->tf_a[2] = sig;
	regs->tf_a[3] = u.u_code;
	regs->tf_a[4] = (u_int)&sfp->sf_sc;
	regs->tf_a[5] = (u_int)p;
	regs->tf_pc = u.u_sigtramp;
	regs->tf_ps = PS_UM | PS_WOE | PS_EXCM;
	regs->tf_lcount = 0;
}

/*
 * System call to cleanup state after a signal
 * has been taken.  Reset signal mask and
 * stack state from context left by sendsig (above).
 * Return to previous pc and ps as specified by
 * context left by sendsig.  The sc_ps field which
 * is modifiable by the user is ignored and replaced
 * with a fixed "user PS" value.
 */
void
sigreturn(void)
{
	struct trapframe *regs = u.u_frame;
	struct sigcontext *scp =
	    (struct sigcontext *)u.u_arg[0];	/* a6 */
	int i;

	if (baduaddr((caddr_t)scp) ||
	    baduaddr((caddr_t)scp + sizeof(*scp) - 1)) {
		u.u_error = EFAULT;
		return;
	}
	u.u_error = EJUSTRETURN;
	if (scp->sc_onstack & SA_ONSTACK)
		u.u_sigstk.ss_flags |= SA_ONSTACK;
	else
		u.u_sigstk.ss_flags &= ~SA_ONSTACK;
	u.u_procp->p_sigmask = scp->sc_mask & ~sigcantmask;

	/* Return from signal handler. */
	for (i = 0; i < 16; i++)
		regs->tf_a[i] = scp->sc_a[i];
	regs->tf_pc     = scp->sc_pc;
	regs->tf_sar    = scp->sc_sar;
	regs->tf_lbeg   = scp->sc_lbeg;
	regs->tf_lend   = scp->sc_lend;
	regs->tf_lcount = scp->sc_lcount;

	regs->tf_ps = PS_UM | PS_WOE | PS_EXCM;
}
