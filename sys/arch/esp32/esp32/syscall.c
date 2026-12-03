/*
 * Copyright (c) 2022 Christopher Hettrick <chris@structfoo.com>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <sys/param.h>
#include <sys/signalvar.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/vm.h>

#include <machine/frame.h>

extern void window_spill(void);

/*
 * System call ABI: the number in a2, the arguments in a6, a3, a4, a5,
 * a8, a9.  On return a2 holds the result (and a3 the second one, for
 * pipe) and a5 is 0, or on error a2 is -1 and a5 the errno (a5, not a lower
 * register: a successful execve leaves argc, argv and envp in a2-a4), so that
 * any value can be a result (ptrace, getpriority), as with pic32's t0
 * and stm32's carry flag.  Number 0 only spills the register windows.
 */
void
syscall(struct trapframe *f)
{
	const struct sysent *callp;
	time_t syst;
	unsigned code, opc, npc, olcount, sp;

	syst = u.u_ru.ru_stime;

	/* Push every live user window out to the user stack. */
	window_spill();

	spl0();				/* _exc_save comes in at INTLEVEL 1 */
#ifdef UCB_METER
	cnt.v_syscall++;
#endif
	u.u_error = 0;
	u.u_frame = f;			/* used by sys_pipe (tf_a[3]) and sendsig */
	u.u_code = f->tf_pc;

	/*
	 * Check and grow the stack.  The spill stored the caller's a0..a3
	 * in the 16 bytes below sp, so they belong to the stack too.
	 */
	sp = f->tf_sp - 16;
	if (sp < u.u_procp->p_daddr + u.u_dsize) {
		psignal(u.u_procp, SIGSEGV);
		goto out;
	}
	if (u.u_procp->p_ssize < USER_DATA_END - sp) {
		u.u_procp->p_ssize = USER_DATA_END - sp;
		u.u_procp->p_saddr = sp;
		u.u_ssize = u.u_procp->p_ssize;
	}

	/* Return past the syscall insn; mind a zero-overhead loop end. */
	opc = f->tf_pc;
	olcount = f->tf_lcount;
	npc = opc + 3;
	if (npc == f->tf_lend && f->tf_lcount != 0) {
		f->tf_lcount--;
		npc = f->tf_lbeg;
	}
	f->tf_pc = npc;

	code = f->tf_a[2];
	if (code == 0)			/* window spill request: already done */
		goto out;
	callp = &sysent[0];		/* nosys */
	if (code < nsysent)
		callp = &sysent[code];

	u.u_arg[0] = f->tf_a[6];
	u.u_arg[1] = f->tf_a[3];
	u.u_arg[2] = f->tf_a[4];
	u.u_arg[3] = f->tf_a[5];
	u.u_arg[4] = f->tf_a[8];
	u.u_arg[5] = f->tf_a[9];

	u.u_rval = 0;
	if (setjmp(&u.u_qsave) == 0)	/* an interrupted sleep longjmps here. */
		(*callp->sy_call)();

	switch (u.u_error) {
	case 0:
		f->tf_a[2] = u.u_rval;
		f->tf_a[5] = 0;		/* no error */
		break;
	case ERESTART:			/* run the syscall insn again. */
		f->tf_pc = opc;
		f->tf_lcount = olcount;
		break;
	case EJUSTRETURN:
		break;			/* sigreturn and others rebuilt the frame. do nothing. */
	default:
		f->tf_a[2] = -1;
		f->tf_a[5] = u.u_error;	/* errno, as t0 on pic32 */
		break;
	}
out:
	userret(f->tf_pc, syst);	/* signal delivery, for runrun, use swtch(). */
}
