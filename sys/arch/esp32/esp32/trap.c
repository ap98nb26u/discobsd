/*
 * Exception and interrupt dispatch, called from _exc_save in locore0.S.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/tty.h>

#include <machine/frame.h>
#include <esp32/dev/uart.h>

#define EXCCAUSE_SYSCALL	1
#define EXCCAUSE_LEVEL1		4	/* level-1 interrupt */

#define CPU_INT_TIMER0		6	/* CCOMPARE0: see clock.c */

void clock_intr(struct trapframe *f);
void syscall(struct trapframe *f);

static void
dumpregs(struct trapframe *f)
{
	int i;

	printf("pc %08x ps %08x cause %d vaddr %08x\n",
	    f->tf_pc, f->tf_ps, f->tf_cause, f->tf_vaddr);
	for (i = 0; i < 16; i++)
		printf("a%d%s %08x%s", i, i < 10 ? " " : "", f->tf_a[i],
		    (i & 3) == 3 ? "\n" : "  ");
	printf("sar %08x lbeg %08x lend %08x lcount %08x\n",
	    f->tf_sar, f->tf_lbeg, f->tf_lend, f->tf_lcount);
}

void
trap(struct trapframe *f)
{
	unsigned pending, enabled;

	switch (f->tf_cause) {
	case EXCCAUSE_LEVEL1:
		__asm__ volatile("rsr %0, interrupt" : "=a"(pending));
		__asm__ volatile("rsr %0, intenable" : "=a"(enabled));
		pending &= enabled;
		if (pending & (1 << CPU_INT_TIMER0))
			clock_intr(f);
		if (pending & (1 << CPU_INT_UART))
			uartintr(makedev(UART_MAJOR, 0));
		pending &= ~((1 << CPU_INT_TIMER0) | (1 << CPU_INT_UART));
		if (pending) {
			/* A level interrupt nobody clears would loop forever. */
			printf("trap: stray interrupt %08x, masked\n", pending);
			enabled &= ~pending;
			__asm__ volatile("wsr %0, intenable; rsync" :: "a"(enabled));
		}
		break;

	case EXCCAUSE_SYSCALL:	/* 1 */
		if (!USERMODE(f->tf_ps)) {
			dumpregs(f);
			panic("kernel syscall");
		}
		syscall(f);
		break;

	default:
		dumpregs(f);
		panic(USERMODE(f->tf_ps) ? "user trap" : "kernel trap");
	}
}
