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
 * __cerror - common error return of the system call stubs.
 *
 * The kernel reports a failed system call with a nonzero a5, the error
 * number (see sys/arch/esp32/esp32/syscall.c).  A stub that sees it
 * jumps here: __cerror stores a5 in errno and returns -1 to the stub's
 * caller, the C convention for a failed system call.
 *
 * It is not a function of its own: it is reached with j, not call, so
 * it runs in the stub's register window and its retw returns from the
 * stub.  Hence no entry instruction here.
 */
	.text
	.align	4
	.literal_position
	.globl	__cerror
	.type	__cerror, @function
__cerror:
	movi	a3, errno
	s32i	a5, a3, 0
	movi	a2, -1
	retw
