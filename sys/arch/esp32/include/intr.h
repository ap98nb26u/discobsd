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

#ifndef	_MACHINE_INTR_H_
#define	_MACHINE_INTR_H_

#ifdef	KERNEL

static inline int splhigh(void) { int s; asm volatile("rsil %0, 3" : "=a"(s) :: "memory"); return s; }
static inline int spl0(void)    { int s; asm volatile("rsil %0, 0" : "=a"(s) :: "memory"); return s; }
static inline void splx(int s)  { asm volatile("wsr %0, ps; rsync" :: "a"(s) : "memory"); }
/* for the time being, splbio/spltty/splclock is identical to splhigh (it only uses level 1) */
#define splbio()	splhigh()
#define spltty()	splhigh()
#define splclock()	splhigh()
#define splsoftclock()	spl0() /* callouts run with interrupts on, as on pic32 */
#define splnet()	spl0() /* no network interrupts yet; as on pic32 */

static inline void
intenable_set(unsigned mask)
{
	unsigned v;

	__asm__ volatile("rsr %0, intenable" : "=a"(v));
	v |= mask;
	__asm__ volatile("wsr %0, intenable; rsync" :: "a"(v));
}

#endif	/* KERNEL */

#endif	/* !_MACHINE_INTR_H_ */
