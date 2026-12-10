/*
 * fptest - check that the kernel keeps each process's FPU state.
 *
 * Forks NCHILD children that each run the same single-precision
 * recurrence for many rounds and compare every round's result, bit for
 * bit, with the first.  Child 0 switches FCR to round toward zero, so
 * its results differ from the others' and a leak of FCR or of the
 * f registers through a context switch shows up as a mismatch.
 *
 *   fptest [rounds [iterations]]
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define NCHILD	3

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

/* Four chains keep several f registers live across the whole loop. */
static float
run(int id, long n)
{
	float a = 0.999f - id * 0.0001f, b = 0.001f * (id + 1);
	float x0 = 1.0f, x1 = 2.0f, x2 = 3.0f, x3 = 4.0f;
	long i;

	for (i = 0; i < n; i++) {
		x0 = x0 * a + b;
		x1 = x1 * a - b;
		x2 = x2 * b + a;
		x3 = x3 * a + x0;
	}
	return x0 + x1 + x2 + x3;
}

static int
child(int id, int rounds, long n)
{
	union { float f; unsigned u; } ref, r;
	int k, bad = 0;

	if (id == 0)
		wur_fcr(1);		/* RM = round toward zero */
	ref.f = run(id, n);
	for (k = 1; k < rounds; k++) {
		r.f = run(id, n);
		if (r.u != ref.u) {
			printf("child %d round %d: %08x != %08x\n",
			    id, k, r.u, ref.u);
			bad++;
		}
	}
	printf("child %d: fcr %x result %f (%08x), %d/%d bad\n",
	    id, rur_fcr(), (double)ref.f, ref.u, bad, rounds - 1);
	return bad != 0;
}

int
main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 20;
	long n = argc > 2 ? atol(argv[2]) : 100000;
	int i, status, fail = 0;

	printf("fcr at start: %x\n", rur_fcr());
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
	while (wait(&status) > 0)
		if (status != 0)
			fail = 1;
	printf("fptest: %s\n", fail ? "FAILED" : "ok");
	return fail;
}
