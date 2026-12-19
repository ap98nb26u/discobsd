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
#include <syscall.h>

#define	ENTRY(s)	.text; .align 4; .literal_position; \
			.globl s; .type s, @function; s: entry a1, 16

/* C arguments a2..a7 to the kernel's a6, a3, a4, a5, a8, a9. */
#define SYSARGS(n)	mov a8, a6; mov a9, a7; mov a6, a2; movi a2, n

/* a5 is the errno, or 0. */
#define	SYS(s)		ENTRY(s); SYSARGS(SYS_##s); syscall; \
			bnez a5, __cerror; retw

#define END(s)		.size s, . - s
