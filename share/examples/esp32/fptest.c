/*
 * fptest - check that the kernel keeps each process's FPU state.
 *
 * Forks NCHILD children that each run the same single-precision
 * recurrence for many rounds and compare every round's result, bit for
 * bit, with the value calculated by the parent before the fork.
 * Child 0 switches FCR to round toward zero, so its results differ
 * from the others' and a leak of FCR or of the f registers through a
 * context switch shows up as a mismatch.
 * Child 1 also takes SIGALRM, whose handler clobbers the f registers
 * and FCR, so sigreturn must give them back.
 *
 *   fptest [rounds [iterations]]
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/wait.h>

#define NCHILD	3

static float expect[NCHILD];

static unsigned
rur_fcr(void)
{
	unsigned v;

	__asm__ volatile ("rur.fcr %0" : "=r" (v));
	return v;
}

static void
wur_fcr(unsigned v)
{
	__asm__ volatile ("wur.fcr %0" : : "r" (v));
}

/*
 * Four chains keep several f registers live across the whole loop.
 * s remembers all the steps.
 */
static float
run(int id, long n)
{
	float a = 0.999f - id * 0.0001f, b = 0.001f * (id + 1);
	float x0 = 1.0f, x1 = 2.0f, x2 = 3.0f, x3 = 4.0f, s = 0.0f;
	long i;

	for (i = 0; i < n; i++) {
		x0 = x0 * a + b;
		x1 = x1 * a - b;
		x2 = x2 * b + a;
		x3 = x3 * a + x0;
		s += x0 + x1 + x2 + x3;	/* remembers every step */
	}
	return s;
}

static volatile int nsig;

/*
 * Clobbers the f registers and FCR of whatever it interrupts; the
 * kernel must give both back after the handler returns.
 */
static void
onalrm(int sig)
{
	volatile float r;

	wur_fcr(2);		/* RM = round toward +infinity */
	r = run(7, 200);
	(void)r;
	nsig++;
}

static int
child(int id, int rounds, long n)
{
	union { float f; unsigned u; } ref, r;
	struct itimerval it = { { 0, 20000 }, { 0, 20000 } };
	int k, bad = 0;

	if (id == 0)
		wur_fcr(1);		/* RM = round toward zero */
	if (id == 1) {
		signal(SIGALRM, onalrm);
		setitimer(ITIMER_REAL, &it, NULL);
	}
	ref.f = expect[id];
	for (k = 0; k < rounds; k++) {
		r.f = run(id, n);
		if (r.u != ref.u) {
			printf("child %d round %d: %08x != %08x\n",
			    id, k, r.u, ref.u);
			bad++;
		}
	}
	if (id == 1) {
		timerclear(&it.it_interval);
		timerclear(&it.it_value);
		setitimer(ITIMER_REAL, &it, NULL);
		printf("child 1: %d signals\n", nsig);
	}
	if (rur_fcr() != (id == 0 ? 1 : 0)) {
		printf("child %d: fcr %x\n", id, rur_fcr());
		bad++;
	}
	printf("child %d: result %f (%08x), %d/%d bad\n", id,
	    (double)ref.f, ref.u, bad, rounds+1);
	return bad != 0;
}

int
main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 50;
	long n = argc > 2 ? atol(argv[2]) : 1000000;
	int i, status, fail = 0, pid;

	printf("fcr at start: %x\n", rur_fcr());
	for (i = 0; i < NCHILD; i++) {
		wur_fcr(i == 0 ? 1 : 0);
		expect[i] = run(i, n);
	}
	wur_fcr(0);

	fflush(stdout);
	for (i = 0; i < NCHILD; i++) {
		switch (fork()) {
		case -1:
			perror("fork");
			exit(2);
		case 0:
			exit(child(i, rounds, n));
		}
	}
	while ((pid = wait(&status)) > 0) {
		if (WIFSIGNALED(status))
			printf("pid %d: killed by signal %d\n", pid,
			    WTERMSIG(status));
		if (status != 0)
			fail = 1;
	}
	printf("fptest: %s\n", fail ? "FAILED" : "ok");
	return fail;
}
