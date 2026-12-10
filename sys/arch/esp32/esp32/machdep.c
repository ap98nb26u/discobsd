/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)machdep.c	2.4 (2.11BSD) 1999/9/13
 */

#include <sys/param.h>
#include <sys/conf.h>
#include <sys/kernel.h>
#include <sys/dir.h>
#include <sys/inode.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/map.h>
#include <sys/buf.h>
#include <sys/file.h>
#include <sys/clist.h>
#include <sys/callout.h>
#include <sys/reboot.h>
#include <sys/msgbuf.h>
#include <sys/namei.h>
#include <sys/mount.h>
#include <sys/systm.h>
#include <sys/config.h>
#include <sys/tty.h>
#include <sys/stdint.h>

#include <machine/esp32.h>
#include <esp32/dev/uart.h> /* uartinit() for the console */

int cpu_khz = CPU_KHZ;	/* from the kernel config file */
int bus_khz = BUS_KHZ;

char	machine[] = MACHINE;		/* from <machine/machparam.h> */
char	machine_arch[] = MACHINE_ARCH;	/* from <machine/machparam.h> */
char	cpu_model[64];

int	hz = HZ;
int	usechz = (1000000L + HZ - 1) / HZ;

#ifdef TIMEZONE
struct timezone		tz = { TIMEZONE, DST };
#else
struct timezone		tz = { 8 * 60, 1 };
#endif

int			nproc = NPROC;

struct namecache	namecache[NNAMECACHE];
char			bufdata[NBUF * MAXBSIZE];
struct inode		inode[NINODE];
struct callout		callout[NCALL];
struct mount		mount[NMOUNT];
struct buf		buf[NBUF], bfreelist[BQUEUES];
struct bufhd		bufhash[BUFHSZ];
struct cblock		cfree[NCLIST];
struct proc		proc[NPROC];
struct file		file[NFILE];

extern struct user u;

/*
 * Remove the ifdef/endif to run the kernel in unsecure mode even when in
 * a multiuser state.  Normally 'init' raises the security level to 1
 * upon transitioning to multiuser.  Setting the securelevel to -1 prevents
 * the secure level from being raised by init.
 */
#ifdef PERMANENTLY_INSECURE
int	securelevel = -1;
#else
int	securelevel = 0;
#endif

struct mapent	swapent[SMAPSIZ];
struct map	swapmap[1] = {
	{ swapent,
	  &swapent[SMAPSIZ],
	  "swapmap" },
};

int	waittime = -1;

static int
nodump(dev_t dev)
{
	printf("\ndumping to dev %o off %D: not implemented\n",
	    dumpdev, dumplo);

	return 0;
}

int (*dump)(dev_t) = nodump;

dev_t	pipedev;
daddr_t	dumplo = (daddr_t)1024;

/*
 * Stop the watchdogs the ROM started: nothing feeds them, so the RTC
 * WDT would reset the board a few seconds into the boot.
 */
static void
wdt_disable(void)
{
	RTC_CNTL_WDTWPROTECT = WDT_WKEY;
	RTC_CNTL_WDTCONFIG0 = 0;
	RTC_CNTL_WDTWPROTECT = 0;

	TIMG0_WDTWPROTECT = WDT_WKEY;
	TIMG0_WDTCONFIG0 = 0;
	TIMG0_WDTWPROTECT = 0;
}

/*
 * Map the root filesystem image, FS_SIZE bytes at FS_FLASH in flash,
 * into the DROM window at __fs_start through the PRO CPU's flash cache,
 * for md0a.
 */
static void
flash_map_root(void)
{
	extern char FS_FLASH[], FS_SIZE[], __fs_start[];
	unsigned r;

	Cache_Read_Disable(0);
	Cache_Flush(0);
	r = cache_flash_mmu_set(0, 0, (unsigned)__fs_start,
		(unsigned)FS_FLASH, 64, (unsigned)FS_SIZE / 0x10000);
	DPORT_PRO_CACHE_CTRL1 &= ~PRO_CACHE_MASK_DROM0;
	Cache_Read_Enable(0);
	if (r != 0) {
		printf("flash_map_root: cache_flash_mmu_set error %u\n", r);
		panic("flash_map_root");
	}
}

/*
 * Machine dependent startup code.
 */
void
startup(void)
{
	wdt_disable();
	/*
	 * Early setup for console devices.
	 */
#if CONS_MAJOR == UART_MAJOR
	uartinit(CONS_MINOR);
#endif

	flash_map_root();

	/*
	 * Always a normal (multi-user) boot: there is no boot prompt or button
	 * to ask for single-user mode.  init falls back to it when /etc/rc fails.
	 */
	boothowto = 0;
}

static void
cpuidentify(void)
{
	physmem = (64 + 96) * 1024; /* kernel data + user window */
}

/*
 * Check whether the controller has been successfully initialized.
 */
static int
is_controller_alive(struct driver *driver, int unit)
{
	struct conf_ctlr *ctlr;

	/* No controller - that's OK. */
	if (driver == 0)
		return 1;

	for (ctlr = conf_ctlr_init; ctlr->ctlr_driver; ctlr++) {
		if (ctlr->ctlr_driver == driver &&
		    ctlr->ctlr_unit == unit && ctlr->ctlr_alive) {
			return 1;
		}
	}

	return 0;
}

/*
 * Initialize the system clock from the supplied base time (the root
 * filesystem's last-write timestamp) since there is no RTC. Called once
 * from init_main.c after the root filesystem is mounted.
 */
void
inittodr(time_t base)
{
	time.tv_sec = base;
}

/*
 * Do nothing since there is no RTC.
 */
void
resettodr(void)
{
}

/*
 * Configure all controllers and devices as specified
 * in the kernel configuration file.
 */
void
config(void)
{
	struct conf_ctlr *ctlr;
	struct conf_device *dev;

	cpuidentify();

	/* Probe and initialize controllers first. */
	for (ctlr = conf_ctlr_init; ctlr->ctlr_driver; ctlr++) {
		if ((*ctlr->ctlr_driver->d_init)(ctlr)) {
			ctlr->ctlr_alive = 1;
		}
	}

	/* Probe and initialize devices. */
	for (dev = conf_device_init; dev->dev_driver; dev++) {
		if (is_controller_alive(dev->dev_cdriver, dev->dev_ctlr)) {
			if ((*dev->dev_driver->d_init)(dev)) {
				dev->dev_alive = 1;
			}
		}
	}
}

/*
 * Sit and wait for something to happen...
 */
void
idle(void)
{
	int x;

	/* Indicate that no process is running. */
	noproc = 1;

	/* Set SPL low so we can be interrupted. */
	x = spl0();

	/* sleep until an interrupt */
	__asm__ volatile("waiti 0");

	/* Restore previous SPL. */
	splx(x);
}

void
cpu_reboot(void)
{
	int timo = 100000;

	(void)splhigh();
	/* Let the console finish "syncing disks... done" first. */
	while (UART_TXCOUNT() != 0 && --timo)
		;
	mdelay(2);	/* the last character leaves the shift register */
	RTC_CNTL_OPTIONS0 |= RTC_CNTL_SW_SYS_RST;
	for (;;)
		;
}

void
boot(dev_t dev, int howto)
{

	if ((howto & RB_NOSYNC) == 0 && waittime < 0 && bfreelist[0].b_forw) {
		struct fs *fp;
		struct buf *bp;
		int iter, nbusy;

		fp = getfs(rootdev);
		if (fp)
			fp->fs_fmod = 1;
		waittime = 0;
		printf("syncing disks... ");
		(void)splnet();
		sync();
		for (iter = 0; iter < 20; iter++) {
			nbusy = 0;
			for (bp = &buf[NBUF]; --bp >= buf;)
				if (bp->b_flags & B_BUSY)
					nbusy++;
			if (nbusy == 0)
				break;
			printf("%d ", nbusy);
			mdelay(40L * iter);
		}
		printf("done\n");
	}
	(void)splhigh();
	if (!(howto & RB_HALT)) {
		if ((howto & RB_DUMP) && dumpdev != NODEV) {
			(*dump)(dumpdev);
		}
		cpu_reboot();
		/* NOTREACHED */
	}
	printf("halted\n");

#ifdef HALTREBOOT
	printf("press any key to reboot...\n");
	(void)uartgetc(dev);
	cpu_reboot();
	printf("reboot failed; spinning\n");
#endif
	for (;;)
		__asm__ volatile ("waiti 15");
	/* NOTREACHED */
}

/*
 * Millisecond delay routine
 */
void
mdelay(u_int msec)
{
	uint32_t start, now;

	__asm__ volatile("rsr %0, ccount" : "=a"(start));
	do {
		__asm__ volatile("rsr %0, ccount" : "=a"(now));
	} while (now - start < msec * (cpu_khz));
}

/*
 * Control LEDs, installed on the board.
 */
void
led_control(int mask, int on)
{
}

/*
 * Increment user profiling counters.
 */
void
addupc(caddr_t pc, struct uprof *pbuf, int ticks)
{
	u_int indx;

	if (pc < (caddr_t)pbuf->pr_off)
		return;

	indx = pc - (caddr_t)pbuf->pr_off;
	indx = (indx * pbuf->pr_scale) >> 16;
	if (indx >= pbuf->pr_size)
		return;

	pbuf->pr_base[indx] += ticks;
}

/*
 * ffs -- vax ffs instruction
 */
int
ffs(u_long mask)
{
	int cnt;

	if (mask == 0)
		return 0;
	for (cnt = 1; !(mask & 1); cnt++)
		mask >>= 1;

	return cnt;
}

/*
 * Copy a null terminated string from one point to another.
 * Returns zero on success, ENOENT if maxlength exceeded.
 * If lencopied is non-zero, *lencopied gets the length of the copy
 * (including the null terminating byte).
 */
int
copystr(caddr_t src, caddr_t dest, u_int maxlength, u_int *lencopied)
{
	caddr_t dest0 = dest;
	int error = ENOENT;

	if (maxlength != 0) {
		while ((*dest++ = *src++) != '\0') {
			if (--maxlength == 0) {
				/* Failed. */
				goto done;
			}
		}
		/* Succeeded. */
		error = 0;
	}
done:
	if (lencopied != 0)
		*lencopied = dest - dest0;

	return error;
}

/*
 * Calculate the length of a string.
 */
size_t
strlen(const char *s)
{
	const char *s0 = s;

	while (*s++ != '\0')
		;

	return s - s0 - 1;
}

/*
 * Return 0 if a user address is valid.
 * There is only one memory region allowed for user: RAM.
 */
int
baduaddr(caddr_t addr)
{
	if (addr >= (caddr_t)__user_data_start &&
	    addr < (caddr_t)__user_data_end)
		return 0;

	return 1;
}

/*
 * Return 0 if a kernel address is valid: kernel data (KDRAM, u0, u).
 * Kernel text in IRAM is left out on purpose: IRAM allows only 32-bit
 * loads, so a byte read through /dev/kmem would raise LoadStoreError.
 */
int
badkaddr(caddr_t addr)
{
	if (addr >= (caddr_t)__kernel_data_start &&
	    addr < (caddr_t)__kernel_data_end)
		return 0;
	return 1;
}

/*
 * Insert the specified element into a queue immediately after
 * the specified predecessor element.
 */
void
insque(void *element, void *predecessor)
{
	struct que {
		struct que *q_next;
		struct que *q_prev;
	};

	struct que *e = (struct que *)element;
	struct que *prev = (struct que *)predecessor;

	e->q_prev = prev;
	e->q_next = prev->q_next;
	prev->q_next->q_prev = e;
	prev->q_next = e;
}

/*
 * Remove the specified element from the queue.
 */
void
remque(void *element)
{
	struct que {
		struct que *q_next;
		struct que *q_prev;
	};

	struct que *e = (struct que *)element;

	e->q_prev->q_next = e->q_next;
	e->q_next->q_prev = e->q_prev;
}

/*
 * Compare strings.
 */
int
strncmp(const char *s1, const char *s2, size_t n)
{
	int ret, tmp;

	if (n == 0)
		return 0;

	do {
		ret = *s1++ - (tmp = *s2++);
	} while ((ret == 0) && (tmp != 0) && --n);

	return ret;
}

/* Nonzero if pointer is not aligned on a "sz" boundary. */
#define UNALIGNED(p, sz)	((u_int)(p) & ((sz) - 1))

void
bcopy(const void *src, void *dst, size_t n)
{
	const char *s = src;
	char *d = dst;

	if (d < s) {
		while (n--)
			*d++ = *s++;
	} else {
		s += n;
		d += n;
		while (n--)
			*--d = *--s;
	}
}

void
bzero(void *p, size_t n)
{
	char *d = p;

	while (n--)
		*d++ = 0;
}

void *
memcpy(void *dst, const void *src, size_t nbytes)
{
	bcopy(src, dst, nbytes);

	return dst;
}


/*
 * Compare not more than nbytes of data pointed to by m1 with
 * the data pointed to by m2.
 * Return an integer greater than, equal to or less than zero
 * according to whether the object pointed to by m1 is greater
 * than, equal to or less than the object pointed to by m2.
 */
int
bcmp(const void *m1, const void *m2, size_t nbytes)
{
	const u_char *s1 = (const u_char *)m1;
	const u_char *s2 = (const u_char *)m2;
	const u_int *aligned1, *aligned2;

	/*
	 * If the size is too small, or either pointer is unaligned,
	 * then we punt to the byte compare loop.
	 * Hopefully this will not turn up in inner loops.
	 */
	if (nbytes >= 4 * sizeof(u_int) &&
	    !UNALIGNED(s1, sizeof(u_int)) &&
	    !UNALIGNED(s2, sizeof(u_int))) {
		/* Otherwise, load and compare the blocks of memory one
		   word at a time. */
		aligned1 = (const u_int *)s1;
		aligned2 = (const u_int *)s2;
		while (nbytes >= sizeof(u_int)) {
			if (*aligned1 != *aligned2)
				break;
			aligned1++;
			aligned2++;
			nbytes -= sizeof(u_int);
		}

		/* Check remaining characters. */
		s1 = (const u_char *)aligned1;
		s2 = (const u_char *)aligned2;
	}
	while (nbytes--) {
		if (*s1 != *s2)
			return *s1 - *s2;
		s1++;
		s2++;
	}

	return 0;
}

int
copyout(caddr_t from, caddr_t to, u_int nbytes)
{
	if (baduaddr(to) || baduaddr(to + nbytes - 1))
		return EFAULT;
	bcopy(from, to, nbytes);

	return 0;
}

int
copyin(caddr_t from, caddr_t to, u_int nbytes)
{
	if (baduaddr(from) || baduaddr(from + nbytes - 1))
		return EFAULT;
	bcopy(from, to, nbytes);

	return 0;
}

void _exc_return(struct trapframe *) __attribute__((noreturn));

/*
 * Reverse the order of the words in [d, d + len): text stored through
 * the data view of SRAM1 then reads in order through the instruction
 * view.  len is a multiple of 4.
 */
void
user_text_reverse(char *d, unsigned len)
{
	u_int *lo = (u_int *)d, *hi = (u_int *)(d + len) - 1, w;

	while (lo < hi) {
		w = *lo;
		*lo++ = *hi;
		*hi-- = w;
	}
}

/*
 * Called by _start when main() returns in process 1: enter user mode
 * at icode, which main() copied to the start of the user window.
 */
void
init_usermode(void)
{
	extern const char icode[], icodetext_end[];
	struct trapframe tf;
	size_t t = icodetext_end - icode;

	user_text_reverse((caddr_t)__user_data_start, t);

	bzero(&tf, sizeof(tf));
	tf.tf_pc = USER_TEXT_END - t;	/* icode, instruction view */
	tf.tf_sp = USER_DATA_END - 16;
	tf.tf_ps = PS_UM | PS_WOE | PS_EXCM;
	tf.tf_cause = 1;	/* as a syscall: reset WINDOWSTART */
	u.u_frame = &tf;

	splhigh();
	_exc_return(&tf);
}

_Static_assert(__builtin_offsetof(struct proc, p_addr) == 60, "P_ADDR in locore.S");
_Static_assert(__builtin_offsetof(struct user, u_procp) == 0, "U_PROCP in locore.S");
_Static_assert(sizeof(struct user) <= USIZE, "struct user too big");

