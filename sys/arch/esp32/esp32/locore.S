
	.text
	.align	4
	.global	window_spill
	.type	window_spill, @function
window_spill:
	entry	sp, 48		/* 16 base + 32 extra save (call12) */
	movi	a14, 4		/* callee's a2: levels left */
	call12	.Lspill
	retw

	.align	4
.Lspill:
	entry	sp, 48
	mov	a15, a15	/* touch the top group of this window */
	addi	a2, a2, -1
	beqz	a2, 1f
	mov	a14, a2
	call12	.Lspill
1:	retw

/* setjmp/longjmp functions for Xtensa.

   Copyright (c) 2001-2006 by Tensilica Inc.

   Permission is hereby granted, free of charge, to any person obtaining
   a copy of this software and associated documentation files (the
   "Software"), to deal in the Software without restriction, including
   without limitation the rights to use, copy, modify, merge, publish,
   distribute, sublicense, and/or sell copies of the Software, and to
   permit persons to whom the Software is furnished to do so, subject to
   the following conditions:

   The above copyright notice and this permission notice shall be included
   in all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
   IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
   CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
   TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
   SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.  */

/* Windowed ABI:

   This implementation relies heavily on the Xtensa register window
   mechanism.  Setjmp flushes all the windows except its own to the
   stack and then copies registers from the save areas on the stack
   into the jmp_buf structure, along with the return address of the call
   to setjmp.  Longjmp invalidates all the windows except its own, and
   then sets things up so that it will return to the right place,
   using a window underflow to automatically restore the registers.

   Note that it would probably be sufficient to only copy the
   registers from setjmp's caller into jmp_buf.  However, we also copy
   the save area located at the stack pointer of setjmp's caller.
   This save area will typically remain intact until the longjmp call.
   The one exception is when there is an intervening alloca in
   setjmp's caller.  This is certainly an unusual situation and is
   likely to cause problems in any case (the storage allocated on the
   stack cannot be safely accessed following the longjmp).  As bad as
   it is, on most systems this situation would not necessarily lead to
   a catastrophic failure.  If we did not preserve the extra save area
   on Xtensa, however, it would.  When setjmp's caller returns after a
   longjmp, there will be a window underflow; an invalid return
   address or stack pointer in the save area will almost certainly
   lead to a crash.  Keeping a copy of the extra save area in the
   jmp_buf avoids this with only a small additional cost.  If setjmp
   and longjmp are ever time-critical, this could be removed.


   Call0 ABI:

   Much like other ABIs, this version just saves the necessary registers
   to the stack and restores them later.  Much less needs to be done.  */

#define USIZE 4096	/* must match machparam.h */
#define U_PROCP 0	/* offsetof(struct user, u_procp) */
#define P_ADDR 60	/* offsetof(struct proc, p_addr) */

/* int setjmp (jmp_buf env) */

	.align	4
	.literal_position
	.global	setjmp
	.type	setjmp, @function
setjmp:
	entry	sp, 16

	// Flush registers.
	call4	window_spill	// was: mov a4,a2; movi a2,SYS_nop; syscall; mov a2,a4

	// Copy the register save area at (sp - 16).
	addi	a5, a1, -16
	l32i	a3, a5, 0
	l32i	a4, a5, 4
	s32i	a3, a2, 0
	s32i	a4, a2, 4
	l32i	a3, a5, 8
	l32i	a4, a5, 12
	s32i	a3, a2, 8
	s32i	a4, a2, 12

	// Copy 0-8 words from the register overflow area.
	extui	a3, a0, 30, 2
	blti	a3, 2, .Lendsj
	l32i	a7, a1, 4
	slli	a4, a3, 4
	sub	a5, a7, a4
	addi	a6, a2, 16
	addi	a7, a7, -16		// a7 = end of register overflow area
.Lsjloop:
	l32i	a3, a5, 0
	l32i	a4, a5, 4
	s32i	a3, a6, 0
	s32i	a4, a6, 4
	l32i	a3, a5, 8
	l32i	a4, a5, 12
	s32i	a3, a6, 8
	s32i	a4, a6, 12
	addi	a5, a5, 16
	addi	a6, a6, 16
	blt	a5, a7, .Lsjloop
.Lendsj:

	// Copy the register save area at sp.
	l32i	a3, a1, 0
	l32i	a4, a1, 4
	s32i	a3, a2, 48
	s32i	a4, a2, 52
	l32i	a3, a1, 8
	l32i	a4, a1, 12
	s32i	a3, a2, 56
	s32i	a4, a2, 60

	// Save the return address, including the window size bits.
	s32i	a0, a2, 64
	rsr	a3, PS
	s32i	a3, a2, 68

	movi	a2, 0
	retw
	.size	setjmp, . - setjmp


/* void longjmp (unew, env) */

	.align	4
	.literal_position
	.global	longjmp
	.type	longjmp, @function
longjmp:
	entry	sp, 16	// must be first instruction
	rsil	a8, 15	// a8 = original PS, set interrupt level to 15
	//  a2 == unew (uarea to switching), a3 == env

	rsr	a5, WINDOWBASE
	movi	a4, 1
	ssl	a5
	sll	a4, a4
	wsr	a4, WINDOWSTART
	rsync

	movi	a4, u
	beq	a2, a4, 2f	// unew == &u: nothing to exchange

	movi	a5, u0
	l32i	a6, a4, U_PROCP	// a6 = u.u_procp (outgoing proc)
	s32i	a5, a6, P_ADDR	// its u area is about to be in u0

	movi	a6, USIZE / 16	// 16 bytes per round
1:	l32i	a8, a4, 0	// a8..a11 = 4 words of u
	l32i	a9, a4, 4
	l32i	a10, a4, 8
	l32i	a11, a4, 12
	l32i	a12, a5, 0	// a12..a15 = 4 words of u0
	l32i	a13, a5, 4
	l32i	a14, a5, 8
	l32i	a15, a5, 12
	s32i	a8, a5, 0	// u -> u0
	s32i	a9, a5, 4
	s32i	a10, a5, 8
	s32i	a11, a5, 12
	s32i	a12, a4, 0	// u0 -> u
	s32i	a13, a4, 4
	s32i	a14, a4, 8
	s32i	a15, a4, 12
	addi	a4, a4, 16
	addi	a5, a5, 16
	addi	a6, a6, -1
	bnez	a6, 1b

	movi	a4, u
	l32i	a6, a4, U_PROCP	// a6 = u.u_procp: now the incoming proc
	s32i	a4, a6, P_ADDR	// its u area is u
2:
	l32i	a9, a3, 4	// a9 = C: sp of setjmp's caller
	addi	a1, a9, -16	// our sp := c - 16
	l32i	a0, a3, 64	// return address into setjmp's caller
	
	// caller's a0..a3 -> [sp-16, sp): the underflow on retw reads them
	addi	a7, a1, -16
	l32i	a4, a3, 0
	l32i	a5, a3, 4
	s32i	a4, a7, 0
	s32i	a5, a7, 4
	l32i	a4, a3, 8
	l32i	a5, a3, 12
	s32i	a4, a7, 8
	s32i	a5, a7, 12

	// call8/call12 caller: its extra save area (0-8 words)
	extui	a7, a0, 30, 2
	blti	a7, 2, .Lendlj
	l32i	a8, a3, 52	// caller's caller sp
	slli	a4, a7, 4
	sub	a6, a8, a4
	addi	a5, a3, 16
	addi	a8, a8, -16	// a8 = end of the extra save area
.Lljloop:
	l32i	a7, a5, 0
	l32i	a4, a5, 4
	s32i	a7, a6, 0
	s32i	a4, a6, 4
	l32i	a7, a5, 8
	l32i	a4, a5, 12
	s32i	a7, a6, 8
	s32i	a4, a6, 12
	addi	a5, a5, 16
	addi	a6, a6, 16
	blt	a6, a8, .Lljloop
.Lendlj:

	// save area at the caller's sp: [C-16, C) <- env[12..15]
	addi	a7, a9, -16
	l32i	a4, a3, 48
	l32i	a5, a3, 52
	s32i	a4, a7, 0
	s32i	a5, a7, 4
	l32i	a4, a3, 56
	l32i	a5, a3, 60
	s32i	a4, a7, 8
	s32i	a5, a7, 12

	// back to the incoming process's interrupt level
	l32i	a4, a3, 68
	wsr	a4, PS
	rsync

	// setjmp returns 1
	movi	a2, 1
	retw
	.size	longjmp, . - longjmp

/*
 * icode: copied into the user window as process 1 to exec /sbin/init.
 * The text part (icode .. icodetext_end) runs from the instruction view
 * of SRAM1, so the kernel reverses its words after the copy (see
 * init_usermode()); the data part after it is read through the data view.
 * Addresses handed to the kernel are data-view addresses: ICODE_D().
 */
#define ICODE_D(x)	(__user_data_start + ((x) - icode))

	.section .rodata
	.align	4
	.global	icode, icodetext_end, icodeend, initflags
	.begin	no-transform
icode:
	j	1f			/* skip the literals: l32r looks backwards */
	.align	4
2:	.word	ICODE_D(etcinit)
3:	.word	ICODE_D(argv)
1:	l32r	a6, 2b			/* execv(path, */
	l32r	a3, 3b			/*       argv) */
	movi	a2, 11			/* SYS_execv */
	syscall
	mov	a6, a2			/* exit(-errno) if it failed */
	movi	a2, 1			/* SYS_exit */
	syscall
4:	j	4b
	.align	4
icodetext_end:
	.end	no-transform
etcinit:
	.asciz	"/sbin/init"
initflags:
	.ascii	"-\0\0\0\0\0\0\0\0\0\0"	/* space for options */
	.align	4
argv:
	.word	ICODE_D(etcinit + 6), ICODE_D(initflags), 0
icodeend:
	.text
