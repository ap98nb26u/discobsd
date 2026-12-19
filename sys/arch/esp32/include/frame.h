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

#ifndef _MACHINE_FRAME_H_
#define _MACHINE_FRAME_H_

/* Special register numbers / PS bits (see the Xtensa ISA manual) */
#define PS_INTLEVEL(n)	((n) & 0xf)
#define PS_EXCM		0x00000010
#define PS_UM		0x00000020
#define PS_WOE		0x00040000

/* Offsets used by locore0.S. Must match struct trapframe below. */
#define TF_PC   0 /* EPC1 */
#define TF_PS   4 /* PS at the time of the exception */
#define TF_A0   8 /* a0..a15 of the interrupted window */
#define TF_A(n)   (TF_A0 + (n) * 4)
#define TF_SAR    TF_A(16)  /* 72 */
#define TF_LBEG   (TF_SAR + 4)
#define TF_LEND   (TF_SAR + 8)
#define TF_LCOUNT (TF_SAR + 12)
#define TF_CAUSE  (TF_SAR + 16) /* EXCCAUSE */
#define TF_VADDR  (TF_SAR + 20) /* EXCVADDR */
#define TF_F0     (TF_SAR + 24) /* 96: f0..f15, user frames only */
#define TF_F(n)   (TF_F0 + (n) * 4)
#define TF_FCR    TF_F(16)      /* 160 */
#define TF_FSR    (TF_FCR + 4)
#define TF_SIZE   (TF_FCR + 8)  /* 168 */

/*
 * Stack space taken by one exception frame.  The 32 bytes left on top
 * keep clear the base save area just below the interrupted sp, where a
 * window overflow stores the caller's a0..a3.
 */
#define TF_FRAMESZ  (((TF_SIZE + 15) & ~15) + 32) /* 128 */

#ifndef __ASSEMBLER__
struct	trapframe {
	unsigned tf_pc;
	unsigned tf_ps;
	unsigned tf_a[16];  /* a0..a15 as seen by the interrupted code */
	unsigned tf_sar;
	unsigned tf_lbeg;
	unsigned tf_lend;
	unsigned tf_lcount;
	unsigned tf_cause;
	unsigned tf_vaddr;
	unsigned tf_f[16];  /* f0..f15 for user code */
	unsigned tf_fcr;
	unsigned tf_fsr;
};

#define	tf_ra	tf_a[0]   /* return address (top 2 bits = call size) */
#define	tf_sp	tf_a[1]   /* stack pointer (user sp for a user frame) */

_Static_assert(__builtin_offsetof(struct trapframe, tf_f) == TF_F0, "TF_F0");
_Static_assert(__builtin_offsetof(struct trapframe, tf_fcr) == TF_FCR, "TF_FCR");
_Static_assert(__builtin_offsetof(struct trapframe, tf_sar) == TF_SAR, "TF_SAR");
_Static_assert(__builtin_offsetof(struct trapframe, tf_vaddr) == TF_VADDR, "TF_VADDR");
_Static_assert(sizeof(struct trapframe) == TF_SIZE, "TF_SIZE");
#endif

#endif
