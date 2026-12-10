/*
 * A write to a null pointer by a user process results in a SIGSEGV,
 * not a kernel panic.
 */
int main(void) { *(volatile int *)0 = 1; return 0; }
