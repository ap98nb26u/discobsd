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

#ifndef _MACHINE_SETJMP_H_
#define _MACHINE_SETJMP_H_

/*
 * Total 19 words:
 *	env[0]:		savesigs
 *	env[1]:		signal mask
 * then newlib's windowed Xtensa jmp_buf (lib/libc/xtensa/gen/_setjmp.S):
 *	env[2-5]:	the caller's a0-a3
 *	env[6-13]:	the caller's a4-a11, as many as its window holds
 *	env[14-17]:	the save area below the caller's sp, in case an
 *			alloca overwrites it before the longjmp
 *	env[18]:	the return address, with its window size bits
 */
#define _JBLEN 19

#endif /* !_MACHINE_SETJMP_H_ */
