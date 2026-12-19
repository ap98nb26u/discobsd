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

extern void userret(int, time_t);
extern void window_spill(void);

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

/*
 * On the way back to user mode, as at the end of syscall():
 * deliver signals and switch to another process if one is due.
 */
static void
user_return(struct trapframe *f, time_t syst)
{
	u.u_frame = f;	/* sendsig uses it */
	window_spill();	/* sendsig and swtch need the user windows on the stack */
	spl0();
	userret(f->tf_pc, syst);
}

void
trap(struct trapframe *f)
{
	time_t syst = u.u_ru.ru_stime;
	unsigned pending, enabled;
	int sig;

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
		if (USERMODE(f->tf_ps))
			user_return(f, syst);
		break;

	case EXCCAUSE_SYSCALL:	/* 1 */
		if (!USERMODE(f->tf_ps)) {
			dumpregs(f);
			panic("kernel syscall");
		}
		syscall(f);
		break;

	default:
		if (!USERMODE(f->tf_ps)) {
			dumpregs(f);
			panic("kernel trap");
		}
		switch (f->tf_cause) {
		case 0:		/* IllegalInstruction */
			sig = SIGILL; break;
		case 6:		/* IntegerDivideByZero */
			sig = SIGFPE; break;
		case 3: case 9:	/* LoadStoreError, LoadStoreAlignment */
			sig = SIGBUS; break;
		case 2: case 20: case 28: case 29:
			/* InstFetchError/Prohibited, Load/StoreProhibited */
			sig = SIGSEGV; break;
		default:	/* coprocessor disabled (32..39) etc. */
			sig = SIGILL; break;
		}
		u.u_code = f->tf_vaddr;
		psignal(u.u_procp, sig);
		user_return(f, syst);
		break;
	}
}
