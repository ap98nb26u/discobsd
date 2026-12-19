/*
 * Copyright (c) 2026 <ap98nb26u@gmail.com>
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

#define SYS_nop 0

	.text
	.align	4
	.literal_position
	.global	sigsetjmp
	.type	sigsetjmp, @function
sigsetjmp:
	entry	sp, 16		/* must be 16: see __setjmp_body */
	beqz	a3, 1f		/* savesigs == 0: like _setjmp */
	movi	a4, 1
	s32i	a4, a2, 0	/* env[0] = 1: signal mask saved */
	movi	a6, 1		/* sigprocmask(SIG_BLOCK, */
	movi	a7, 0		/*     NULL, */
	addi	a8, a2, 4	/*     &env[1]) */
	call4	sigprocmask	/* call4: no extra save area in 16 frame */
	addi	a2, a2, 8
	j	__setjmp_body
1:	movi	a4, 0
	s32i	a4, a2, 0	/* env[0] = 0: no signal mask */
	s32i	a4, a2, 4	/* env[1] = 0 */
	addi	a2, a2, 8
	j	__setjmp_body

	.align	4
	.literal_position
	.global	siglongjmp
	.type	siglongjmp, @function
siglongjmp:
	entry	sp, 32
	l32i	a4, a2, 0	/* env[0]: was the mask saved? */
	beqz	a4, 1f
	movi	a10, 3		/* sigprocmask(SIG_SETMASK, */
	addi	a11, a2, 4	/*     &env[1], */
	movi	a12, 0		/*     NULL) */
	call8	sigprocmask
1:	addi	a2, a2, 8
	j	__longjmp_body
