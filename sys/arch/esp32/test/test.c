// testmain.c: mimic swtch() and newproc() to test setjmp() and longjmp()

#include <stdint.h>

#define REG(a)  (*(volatile uint32_t *)(a))
#define USIZE   4096
#define HZ      100
#define NSWITCH 20000

struct tproc {
    uint32_t pad[15];
    uint32_t p_addr; // offset 60
    int started;
};
typedef struct { long val[18]; } label_t;
struct tuser {
    struct tproc *u_procp; // offset 0
    label_t u_rsave;
    label_t u_ssave;
    int u_id;
    int u_count;
};

extern struct tuser u, u0;	// from the linker script
int setjmp(label_t *);
void longjmp(void *unew, label_t *);

static struct tproc procA, procB;
static volatile uint32_t ticks;
static uint32_t tick_cycles;
static int errors;

static void putch(int c) { while (((REG(0x3ff4001c) >> 16) & 0xff) >= 126); REG(0x3ff40000) = c; }
static void puts_(const char *s) { for (; *s; s++) { if (*s == '\n') putch('\r'); putch(*s); } }
static void putdec(uint32_t v) { char b[11]; int i = 10; b[i] = 0; do b[--i] = '0' + v % 10; while (v /= 10); puts_(&b[i]); }

static void
wdt_disable(void)
{
    REG(0x3ff480a4) = 0x50d83aa1; REG(0x3ff4808c) = 0; REG(0x3ff480a4) = 0;
    REG(0x3ff5f064) = 0x50d83aa1; REG(0x3ff5f048) = 0; REG(0x3ff5f064) = 0;
}

static inline uint32_t rsr_ps(void) { uint32_t v; __asm__ volatile("rsr %0, ps": "=a"(v)); return v; }

/* Tick interrupt: makes the kernel-mode exception path run during switches. */
void
trap(uint32_t *f)
{
        uint32_t cause = f[22];         /* TF_CAUSE = 88 */
        uint32_t c;

        if (cause == 4) {
                __asm__ volatile("rsr %0, ccompare0" : "=a"(c));
                uint32_t now;
                __asm__ volatile("rsr %0, ccount" : "=a"(now));
                c += tick_cycles;
                if ((int32_t)(c - now) <= 0)    /* fell behind: rearm from now */
                        c = now + tick_cycles;
                __asm__ volatile("wsr %0, ccompare0; esync" :: "a"(c));
                ticks++;
                return;
        }
        puts_("\nfatal trap cause="); putdec(cause); puts_("\n");
        for (;;);
}

static void
check(int cond, const char *what)
{
        if (!cond) {
                errors++;
                puts_("\nFAIL: "); puts_(what); puts_(" in "); putch(u.u_id); puts_("\n");
        }
}

/* Switch to the process parked in u0 (swtch). */
static void
yield(void) {
    int me = u.u_id;
    uint32_t ps = rsr_ps() & 0xf;
    struct tproc *other = (u.u_procp == &procA) ? &procB : &procA;

    if (setjmp(&u.u_rsave) == 0) {
        label_t *env = other->started ? &u.u_rsave : &u.u_ssave; // ssave for the first time
        other->started = 1;
        longjmp(&u0, env); // env is read after exchange
    }
    /* Resumed: we must be back in our own u area. */
    check(u.u_id == me, "u.u_id");
    check(u.u_procp->p_addr == (uint32_t)&u, "own p_addr");
    check(other->p_addr == (uint32_t)&u0, "other p_addr");
    check((rsr_ps() & 0xf) == ps, "interrupt level");
}

/* Recursion with live locals across a switch at every depth. */
static int
deep(int n, int a)
{
    volatile int guard = a * 7 + n; /* must survive the switch */
    int r;

    if (n == 0) {
        yield();
        r = a;
    } else {
        r = deep(n - 1, a + n) ^ n;
        if ((n & 3) == 0)
            yield();
    }
    check(guard == a * 7 + n, "local after switch");
    return r + guard;
}

static int
deep_ref(int n, int  a)
{
    int guard = a * 7 + n;
    return (n == 0 ? a : deep_ref(n - 1, a + n) ^ n) + guard;
}

static void
run(void)
{
        uint32_t s;

        __asm__ volatile("rsil %0, 0" : "=a"(s));       /* B starts at level 15 */
        while (u.u_count < NSWITCH) {
                int n = u.u_count % 13;
                int want = deep_ref(n, u.u_id);

                check(deep(n, u.u_id) == want, "deep() result");
                u.u_count++;
                if (u.u_count % 5000 == 0) {
                        putch(u.u_id); putdec(u.u_count); puts_(" ");
                }
        }
        puts_("\n"); putch(u.u_id); puts_(" done, ticks="); putdec(ticks);
        puts_(" errors="); putdec(errors); puts_("\n");
        for (;;)
                yield();
}

void
main(void)
{
        uint32_t c;

        wdt_disable();
        puts_("switch test\n");

        u.u_procp = &procA;
        u.u_id = 'A';
        u.u_count = 0;
        procA.p_addr = (uint32_t)&u;
        procA.started = 1;

        /* newproc(): the child starts from this setjmp, in a copy of u. */
        if (setjmp(&u.u_ssave)) {
                check(u.u_id == 'B', "child u_id");
                run();                  /* B */
        }
        {
                uint32_t *s = (uint32_t *)&u, *d = (uint32_t *)&u0;
                for (int i = 0; i < USIZE / 4; i++)
                        d[i] = s[i];
        }
        u0.u_procp = &procB;
        u0.u_id = 'B';
        u0.u_count = 0;
        procB.p_addr = (uint32_t)&u0;

        /* Tick on, interrupts on at level 0. */
        tick_cycles = 4000;             /* very fast tick: hit the switch path often */
        __asm__ volatile("rsr %0, ccount" : "=a"(c));
        c += tick_cycles;
        __asm__ volatile("wsr %0, ccompare0; esync" :: "a"(c));
        __asm__ volatile("wsr %0, intenable; rsync" :: "a"(1 << 6));
        __asm__ volatile("rsil %0, 0" : "=a"(c));

        run();                          /* A */
}
