/*
 * System clock: CCOMPARE0 against CCOUNT gives the HZ tick.
 * CCOMPARE0 raises CPU interrupt 6 (level 1, EXCCAUSE 4).
 */
#include <sys/param.h>
#include <sys/user.h>		/* brings in <sys/resource.h> for proc.h */
#include <sys/proc.h>
#include <sys/systm.h>
#include <sys/kernel.h>

#include <machine/frame.h>

extern int cpu_khz;	/* machdep.c */

#define CPU_INT_TIMER0	6		/* CCOMPARE0 */

static unsigned tick_cycles;		/* CCOUNT cycles per tick */

static inline unsigned
rsr_ccount(void)
{
	unsigned v;

	__asm__ volatile("rsr %0, ccount" : "=a"(v));
	return v;
}

static inline unsigned
rsr_ccompare0(void)
{
	unsigned v;

	__asm__ volatile("rsr %0, ccompare0" : "=a"(v));
	return v;
}

static inline void
wsr_ccompare0(unsigned v)
{
	__asm__ volatile("wsr %0, ccompare0; esync" :: "a"(v));
}

static inline void
intenable_set(unsigned mask)
{
	unsigned v;

	__asm__ volatile("rsr %0, intenable" : "=a"(v));
	v |= mask;
	__asm__ volatile("wsr %0, intenable; rsync" :: "a"(v));
}

/*
 * Start the tick.  Called once from main(); interrupts are still
 * masked here, they come on later with spl0().
 */
void
clkstart(void)
{
	tick_cycles = cpu_khz * 1000 / HZ;
	wsr_ccompare0(rsr_ccount() + tick_cycles);
	intenable_set(1 << CPU_INT_TIMER0);
}

/*
 * Tick interrupt.  Writing CCOMPARE0 clears the interrupt, so it must
 * come before hardclock(): hardclock() drops to spl0 for softclock(),
 * and a still-pending tick would come straight back in.
 */
void
clock_intr(struct trapframe *f)
{
	unsigned c = rsr_ccompare0() + tick_cycles;

	/*
	 * A compare value already in the past would not fire until CCOUNT
	 * wraps (~107 s at 40 MHz): if we fell behind, rearm from now.
	 */
	if ((int)(c - rsr_ccount()) <= 0)
		c = rsr_ccount() + tick_cycles;
	wsr_ccompare0(c);

	hardclock((caddr_t)f->tf_pc, f->tf_ps);
}
