/*
 * Machine dependent constants for ESP32.
 *
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)machparam.h	1.4 (2.11BSD GTE) 1998/9/15
 */

#ifndef ENDIAN

#define MACHINE         "esp32"
#define MACHINE_ARCH    "xtensa"

/*
 * Definitions for byte order,
 * according to byte significance from low address to high.
 */
#define LITTLE          1234            /* least-significant byte first (vax) */
#define BIG             4321            /* most-significant byte first */
#define PDP             3412            /* LSB first in word, MSW first in long (pdp) */
#define ENDIAN          LITTLE          /* byte order on esp32 */

/*
 * The time for a process to be blocked before being very swappable.
 * This is a number of seconds which the system takes as being a non-trivial
 * amount of real time.  You probably shouldn't change this;
 * it is used in subtle ways (fractions and multiples of it are, that is, like
 * half of a ``long time'', almost a long time, etc.)
 * It is related to human patience and other factors which don't really
 * change over time.
 */
#define MAXSLP          20

/*
 * Clock ticks per second. The HZ value must be an integer factor of 1000.
 * Tick by CCOMPARE0.
 */
#ifndef HZ
#define HZ              100
#endif

/*
 * Maximum core (text+data+bss+stack) of one process.  This is a hard
 * physical limit: only one process is resident at a time, in the user
 * window (USERRAM in kern_esp32.ldscript), so it must equal USERRAM's
 * LENGTH.  Text (I view) and data/stack (D view) are the same SRAM1
 * bytes seen through two buses, so they share this one limit.
 */
#define MAXMEM		(96*1024)

/*
 * System parameter formulae.
 */
#ifndef NBUF
#define NBUF            8                      /* number of i/o buffers */
#endif
#ifndef MAXUSERS
#define MAXUSERS        1                       /* number of user logins */
#endif
/*
 * Kernel table sizes. Deep shell pipelines are bounded by these: each
 * `|` is a pipe() = 1 inode + 2 file-table entries + (per stage) 1 proc,
 * so NFILE 40 allows about 18 pipes.  The tables live in the kernel's
 * .bss (KDRAM in kern_esp32.ldscript): struct file 24B, inode 108B,
 * proc ~92B, and NNAMECACHE and SMAPSIZ scale off these.
 */
#ifndef NPROC
#define NPROC           28                      /* number of processes */
#endif
#ifndef NINODE
#define NINODE          32
#endif
#ifndef NFILE
#define NFILE           40
#endif
#define NNAMECACHE      (NINODE * 11/10)
#define NCALL           (16 + 2 * MAXUSERS)
#define NCLIST          32                      /* number or CBSIZE blocks */
#ifndef SMAPSIZ
#define SMAPSIZ         NPROC                   /* size of swap allocation map */
#endif

/*
 * Disk blocks.
 */
#define DEV_BSIZE       1024            /* the same as MAXBSIZE */
#define DEV_BSHIFT      10              /* log2(DEV_BSIZE) */
#define DEV_BMASK       (DEV_BSIZE-1)

/* Bytes to disk blocks */
#define btod(x)         (((x) + DEV_BSIZE-1) >> DEV_BSHIFT)

/* start and end adress of kernel data: declared in ldscript. */
extern char __kernel_data_start[], __kernel_data_end[];
/*
 * The user memory window, D view (USERRAM in kern_esp32.ldscript), for
 * code that needs its bounds as constants: the kernel, and userland tools
 * (ps, w) that read another process's stack from memory or swap.  The
 * ldscript ASSERTs that USERRAM matches these.
 */
#define USER_DATA_START         0x3FFE8000
#define USER_DATA_END           0x40000000
#define USER_DATA_SIZE          (USER_DATA_END - USER_DATA_START)

/*
 * The instruction view of the user window: the same RAM in reverse
 * word order.  The text runs from here (see elf32-esp32.ld).
 */
#define USER_TEXT_START   0x400A0000   /* I view of USER_DATA_END */
#define USER_TEXT_END     0x400B8000   /* I view of USER_DATA_START */

/* An I view address as the D view sees it (word order reversed). */
#define USER_I2D(i)  (0x3FFE0000 + (0x400BFFFC - ((i) & ~3)) + ((i) & 3))

#define stacktop(siz)           (USER_DATA_END)
#define stackbas(siz)           (USER_DATA_END-(siz))

/*
 * User area: a user structure, followed by the kernel
 * stack.  The number for USIZE is determined empirically.
 *
 * Note that the SBASE and STOP constants are only used by the assembly code,
 * but are defined here to localize information about the user area's
 * layout (see pdp/genassym.c).  Note also that a networking stack is always
 * allocated even for non-networking systems.  This prevents problems with
 * applications having to be recompiled for networking versus non-networking
 * systems.
 */
#define USIZE           4096
/*
 * Initial user stack size.  There is no MMU, so a growing user stack
 * never faults; instead syscall() grows p_ssize (and p_saddr) from the
 * live sp on every entry, as pic32 does, so that swapout() saves the
 * whole stack.  This is just the starting size, matching pic32.
 */
#define SSIZE           2048            /* initial stack size (bytes) */

/*
 * Collect kernel statistics by default.
 */
#if !defined(UCB_METER) && !defined(NO_UCB_METER)
#define UCB_METER
#endif

#ifdef KERNEL
#include <machine/intr.h>
#include <machine/frame.h>	/* PS_UM for USERMODE() */

void user_text_reverse(char *d, unsigned len);

/*
 * Macros to decode processor status word.
 *
 * if UM==0 then kernel, UM==1 then user mode.
 */
#define USERMODE(ps)    ((ps) & PS_UM)
/*
 * hardclock() (kern_clock.c) calls softclock() - which runs due
 * callout-queue entries, including tsleep()'s timeout wakeup via
 * endtsleep() - only when "needsoft && BASEPRI(ps)": when the interrupted
 * code ran at interrupt level 0 (PS.INTLEVEL), i.e. nothing was masked.
 */
#define BASEPRI(ps)     (((ps) & 0xf) == 0)

#define noop()          asm volatile("nop")

/*
 * Wait for something to happen.
 */
void idle(void);

/*
 * Millisecond delay routine.
 */
void mdelay(unsigned msec);

/*
 * Setup system timer for `hz' timer interrupts per second.
 */
void clkstart(void);

/*
 * LED hooks, kept for the shared callers (sd.c); the M5Stack has no LEDs,
 * so led_control() is a no-op.
 */
#define LED_TTY         0x08
#define LED_SWAP        0x04
#define LED_DISK        0x02
#define LED_KERNEL      0x01
#define LED_ALL         (LED_TTY | LED_SWAP | LED_DISK | LED_KERNEL)

void led_control(int mask, int on);

#endif /* KERNEL */

#endif /* ENDIAN */
