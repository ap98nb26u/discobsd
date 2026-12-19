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
/*
 * The window overflow/underflow handlers and _alloca_exc below are
 * derived from components/xtensa/xtensa_vectors.S in ESP-IDF
 * (https://github.com/espressif/esp-idf), which carries this notice:
 *
 * SPDX-FileCopyrightText: 2015-2019 Cadence Design Systems, Inc.
 *
 * SPDX-License-Identifier: MIT
 *
 * SPDX-FileContributor: 2016-2026 Espressif Systems (Shanghai) CO LTD
 *
 * Copyright (c) 2015-2019 Cadence Design Systems, Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
/*
 * Low-level startup and exception entry for ESP32 (Xtensa LX6,
 * windowed ABI).
 *
 * The mask ROM loads this image from flash 0x1000 and jumps to _start.
 * We reset the register window state, install our own vector table
 * (VECBASE), switch to the proc0 kernel stack in the u area, clear
 * .bss and call main().
 */
#include <machine/frame.h>

	.section .vectors, "ax"
	.global	_vector_table
	.align	1024
_vector_table:

/*
 * Window overflow/underflow handlers, from ESP-IDF xtensa_vectors.S
 * (Cadence, MIT; see the notice at the top of this file).  They follow
 * the canonical sequences in the Xtensa ISA Reference Manual,
 * "Windowed Register Option".  Each must fit in its 64-byte slot.
 */
	.org	0x000
_WindowOverflow4:
	s32e	a0, a5, -16
	s32e	a1, a5, -12
	s32e	a2, a5, -8
	s32e	a3, a5, -4
	rfwo

	.org	0x040
_WindowUnderflow4:
	l32e	a0, a5, -16
	l32e	a1, a5, -12
	l32e	a2, a5, -8
	l32e	a3, a5, -4
	rfwu

/*
 * MOVSP (alloca) exception, from ESP-IDF xtensa_vectors.S (_xt_alloca_exc).
 * Placed right after _WindowUnderflow4 so that the bbci.l branches can
 * reach the underflow handlers.  Reloads the caller's spilled window so
 * that the faulting MOVSP can be retried.
 */
	.align	4
_alloca_exc:
	rsr	a0, WINDOWBASE		/* before rotw changes it */
	rotw	-1			/* old a0 is now a4; a0-a3 scratch */
	rsr	a2, PS
	extui	a3, a2, 8, 4		/* PS.OWB */
	xor	a3, a3, a4		/* bits that differ from WINDOWBASE */
	rsr	a4, EXCSAVE1		/* interruptee's a0 */
	slli	a3, a3, 8
	xor	a2, a2, a3		/* PS.OWB := current WINDOWBASE */
	wsr	a2, PS
	rsync
	bbci.l	a4, 31, _WindowUnderflow4
	rotw    -1			/* interruptee's a0 is now a8 */
	bbci.l	a8, 30, _WindowUnderflow8
	rotw	-1
	j	_WindowUnderflow12

	.org	0x080
_WindowOverflow8:
	s32e	a0, a9, -16
	l32e	a0, a1, -12
	s32e	a1, a9, -12
	s32e	a2, a9, -8
	s32e	a3, a9, -4
	s32e	a4, a0, -32
	s32e	a5, a0, -28
	s32e	a6, a0, -24
	s32e	a7, a0, -20
	rfwo

	.org	0x0c0
_WindowUnderflow8:
	l32e	a1, a9, -12
	l32e	a0, a9, -16
	l32e	a7, a1, -12
	l32e	a2, a9, -8
	l32e	a4, a7, -32
	l32e	a3, a9, -4
	l32e	a5, a7, -28
	l32e	a6, a7, -24
	l32e	a7, a7, -20
	rfwu

	.org	0x100
_WindowOverflow12:
	s32e	a0, a13, -16
	l32e	a0, a1, -12
	s32e	a1, a13, -12
	s32e	a2, a13, -8
	s32e	a3, a13, -4
	s32e	a4, a0, -48
	s32e	a5, a0, -44
	s32e	a6, a0, -40
	s32e	a7, a0, -36
	s32e	a8, a0, -32
	s32e	a9, a0, -28
	s32e	a10, a0, -24
	s32e	a11, a0, -20
	rfwo

	.org	0x140
_WindowUnderflow12:
	l32e	a1, a13, -12
	l32e	a0, a13, -16
	l32e	a11, a1, -12
	l32e	a2, a13, -8
	l32e	a4, a11, -48
	l32e	a8, a11, -32
	l32e	a3, a13, -4
	l32e	a5, a11, -44
	l32e	a6, a11, -40
	l32e	a7, a11, -36
	l32e	a9, a11, -28
	l32e	a10, a11, -24
	l32e	a11, a11, -20
	rfwu

/* Level 2..6, NMI: not used yet; spin so a debugger can see where. */
	.org	0x180
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, '2'		/* Level 2 */
	s32i	a1, a0, 0
	j	.
	.org	0x1c0
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, '3'		/* Level 3 */
	s32i	a1, a0, 0
	j	.
	.org	0x200
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, '4'		/* Level 4 */
	s32i	a1, a0, 0
	j	.
	.org	0x240
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, '5'		/* Level 5 */
	s32i	a1, a0, 0
	j	.
	.org	0x280
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, '6'		/* Level 6 */
	s32i	a1, a0, 0
	j	.
	.org	0x2c0
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, 'N'		/* NMI */
	s32i	a1, a0, 0
	j	.

	.org	0x300
_KernelExceptionVector:		/* PS.UM=0: kernel was running */
	wsr	a0, EXCSAVE1
	call0	_kernel_exc

	.org	0x340
_UserExceptionVector:
	wsr	a0, EXCSAVE1
	call0	_user_exc	/* PS.UM=1: user was running */

	.org	0x3c0
_DoubleExceptionVector:
	movi	a0, 0x600
	slli	a0, a0, 20	/* 0x60000000: UART0 FIFO */
	movi	a1, 'D'		/* Double Exception */
	s32i	a1, a0, 0
	j	.

	.org	0x400
/* ------------------------------------------------------------------ */

	.text
	.literal_position

/* Nested: build the frame on the current kernel stack. */
	.align	4
_kernel_exc:
	rsr	a0, EXCCAUSE
	bnei	a0, 5, 1f
	call0	_alloca_exc	/* does not come back here */
1:	addi	a0, a1, -(16 + TF_FRAMESZ) /* a0 = frame; a1 untouched */
	j	_exc_save

/* From user: switch to the empty kernel stack at the top of u. */
	.align	4
_user_exc:
	rsr	a0, EXCCAUSE
	bnei	a0, 5, 1f
	call0	_alloca_exc
1:	movi	a0, _kstack_top - TF_FRAMESZ /* a literal; use only a0 */

/*
 * a0 = frame, a1..a15 as interrupted.  This window's a1 stays the
 * interrupted sp: the overflow handlers store its callers' registers
 * relative to it.  The kernel stack starts in _exc_call.
 */
_exc_save:
	s32i	a1, a0, TF_A(1)
	s32i	a2, a0, TF_A(2)
	s32i	a3, a0, TF_A(3)
	s32i	a4, a0, TF_A(4)
	s32i	a5, a0, TF_A(5)
	s32i	a6, a0, TF_A(6)
	s32i	a7, a0, TF_A(7)
	s32i	a8, a0, TF_A(8)
	s32i	a9, a0, TF_A(9)
	s32i	a10, a0, TF_A(10)
	s32i	a11, a0, TF_A(11)
	s32i	a12, a0, TF_A(12)
	s32i	a13, a0, TF_A(13)
	s32i	a14, a0, TF_A(14)
	s32i	a15, a0, TF_A(15)
	mov	a2, a0		/* a2 = frame from here on */
	rsr	a0, EXCSAVE1
	s32i	a0, a2, TF_A(0)
	rsr	a0, EPC1
	s32i	a0, a2, TF_PC
	rsr	a0, PS
	s32i	a0, a2, TF_PS
	bbci	a0, 5, 1f	/* PS.UM clear: kernel frame, no FP */
	ssi	f0, a2, TF_F(0)
	ssi	f1, a2, TF_F(1)
	ssi	f2, a2, TF_F(2)
	ssi	f3, a2, TF_F(3)
	ssi	f4, a2, TF_F(4)
	ssi	f5, a2, TF_F(5)
	ssi	f6, a2, TF_F(6)
	ssi	f7, a2, TF_F(7)
	ssi	f8, a2, TF_F(8)
	ssi	f9, a2, TF_F(9)
	ssi	f10, a2, TF_F(10)
	ssi	f11, a2, TF_F(11)
	ssi	f12, a2, TF_F(12)
	ssi	f13, a2, TF_F(13)
	ssi	f14, a2, TF_F(14)
	ssi	f15, a2, TF_F(15)
	rur.fcr	a0
	s32i	a0, a2, TF_FCR
	rur.fsr	a0
	s32i	a0, a2, TF_FSR
1:	rsr	a0, SAR
	s32i	a0, a2, TF_SAR
	rsr	a0, LBEG
	s32i	a0, a2, TF_LBEG
	rsr	a0, LEND
	s32i	a0, a2, TF_LEND
	rsr	a0, LCOUNT
	s32i	a0, a2, TF_LCOUNT
	rsr	a0, EXCCAUSE
	s32i	a0, a2, TF_CAUSE
	rsr	a0, EXCVADDR
	s32i	a0, a2, TF_VADDR

	/* C may run now: EXCM off, window exceptions on, level 1 masked. */
	movi	a0, PS_INTLEVEL(1) | PS_WOE
	wsr	a0, PS
	rsync
	mov	a6, a2
	call4	_exc_call		/* our a2 (the frame) survives */

_exc_restore:	/* a2 = frame */
	/*
	 * syscall() spilled the user windows, so only this one is live.
	 * Make WINDOWSTART say so (also clears stale bits after exec).
	 */
	l32i	a0, a2, TF_CAUSE
	bnei	a0, 1, 1f		/* not a syscall: leave the live window. */
	rsr	a0, WINDOWBASE
	movi	a3, 1
	ssl	a0
	sll	a3, a3			/* a3 <- 1 << WINDOWBASE */
	wsr	a3, WINDOWSTART
	rsync
1:
	/* Back with EXCM set so nothing can interrupt the restore. */
	l32i	a0, a2, TF_PS
	wsr	a0, PS
	rsync
	bbci	a0, 5, 2f	/* returning to the kernel: no FP */
	l32i	a0, a2, TF_FCR
	wur.fcr	a0
	l32i	a0, a2, TF_FSR
	wur.fsr	a0
	lsi	f0, a2, TF_F(0)
	lsi	f1, a2, TF_F(1)
	lsi	f2, a2, TF_F(2)
	lsi	f3, a2, TF_F(3)
	lsi	f4, a2, TF_F(4)
	lsi	f5, a2, TF_F(5)
	lsi	f6, a2, TF_F(6)
	lsi	f7, a2, TF_F(7)
	lsi	f8, a2, TF_F(8)
	lsi	f9, a2, TF_F(9)
	lsi	f10, a2, TF_F(10)
	lsi	f11, a2, TF_F(11)
	lsi	f12, a2, TF_F(12)
	lsi	f13, a2, TF_F(13)
	lsi	f14, a2, TF_F(14)
	lsi	f15, a2, TF_F(15)
2:	l32i	a0, a2, TF_PC
	wsr	a0, EPC1
	l32i	a0, a2, TF_SAR
	wsr	a0, SAR
	l32i	a0, a2, TF_LBEG
	wsr	a0, LBEG
	l32i	a0, a2, TF_LEND
	wsr	a0, LEND
	l32i	a0, a2, TF_LCOUNT
	wsr	a0, LCOUNT
	l32i	a1, a2, TF_A(1)
	l32i	a3, a2, TF_A(3)
	l32i	a4, a2, TF_A(4)
	l32i	a5, a2, TF_A(5)
	l32i	a6, a2, TF_A(6)
	l32i	a7, a2, TF_A(7)
	l32i	a8, a2, TF_A(8)
	l32i	a9, a2, TF_A(9)
	l32i	a10, a2, TF_A(10)
	l32i	a11, a2, TF_A(11)
	l32i	a12, a2, TF_A(12)
	l32i	a13, a2, TF_A(13)
	l32i	a14, a2, TF_A(14)
	l32i	a15, a2, TF_A(15)
	l32i	a0, a2, TF_A(0)
	l32i	a2, a2, TF_A(2)		/* the base, last */
	rfe

	.align	4
_exc_call:	/* a2 = frame */
	entry	a1, 16
	mov	a1, a2		/* the kernel stack grows below the frame */
	mov	a6, a2
	call4	trap
	retw

/*
 * void _exc_return(struct trapframe *f): leave the kernel through the
 * restore path of _exc_save, with the registers in *f.  For the first
 * entry to user mode (init); never returns.
 */
	.global	_exc_return
	.type	_exc_return, @function
	.align	4
_exc_return:
	entry	a1, 16
	j	_exc_restore

/*
 * Entry point.  The ROM jumps here; nothing of its state is kept.
 */
	.global	_start
	.align	4
_start:
	/* All interrupts masked, EXCM set, window exceptions off. */
	movi	a0, PS_INTLEVEL(15) | PS_EXCM
	wsr	a0, PS
	movi	a0, 0
	wsr	a0, INTENABLE
	rsync

	/* One live window: WINDOWBASE=0, WINDOWSTART=1. */
	movi	a0, 1
	wsr	a0, WINDOWSTART
	movi	a0, 0
	wsr	a0, WINDOWBASE
	rsync

	/* Our vector table. */
	movi	a0, _vector_table
	wsr	a0, VECBASE

	/* Coprocessor 0 (FPU) for user code; the kernel never uses it. */
	movi	a0, 1
	wsr	a0, CPENABLE
	rsync

	/* Our stack; a0=0 terminates backtraces. */
	movi	a1, _kstack_top
	movi	a0, 0

	/* Clear .bss (word aligned by the linker script). */
	movi	a2, _bss_start
	movi	a3, _bss_end
1:	bgeu	a2, a3, 2f
	s32i	a0, a2, 0
	addi	a2, a2, 4
	j	1b
2:

	/*
	 * Clear u0 and u as well: they are outside .bss, and the MI boot
	 * path relies on u starting zeroed (u_signal, u_dsize, the uids...).
	 */
	movi	a2, u0
	movi	a3, u_end
3:	bgeu	a2, a3, 4f
	s32i	a0, a2, 0
	addi	a2, a2, 4
	j	3b
4:

	/* C environment: level 0 later from main(), WOE=1. */
	movi	a2, PS_INTLEVEL(15) | PS_WOE
	wsr	a2, PS
	rsync

	call4	main
	call4	init_usermode		/* never return */
