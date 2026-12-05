/*
 * GBA hooks for the memory disk, dev/md.c (options MD_MACHDEP).
 *
 * The plain GBA build roots on a filesystem image in cartridge ROM
 * (md0a) and swaps to EWRAM (md0b); GBAED swaps to the EverDrive's PSRAM,
 * which sits in the cartridge address space as well.  Run from an
 * EverDrive, the plain build's "ROM" is that PSRAM too, so with options
 * MD_ROOT_RW its root can be written (md_machdep_rootrw), and it swaps to
 * the PSRAM after the root instead of EWRAM (md_machdep_swap).
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/md.h>

#include <gba/dev/gba_audio.h>

/* GBA REG_WAITCNT; bit 14 is the ROM prefetch-buffer enable. */
#define MD_REG_WAITCNT          (*(volatile unsigned short *)0x04000204)
#define MD_WAITCNT_PREFETCH     0x4000

/* The cartridge bus: ROM, or EverDrive PSRAM in its place. */
#define MD_CART_START           0x08000000
#define MD_CART_END             0x0E000000

/* EverDrive registers (as in ed.c, which only GBAED builds). */
#define MD_ED_REG(r)            (*(volatile unsigned short *)(0x09FC0000 + (r) * 2))
#define MD_ED_REG_CFG           0x00
#define MD_ED_REG_KEY           0x5A
#define MD_ED_CFG_REGS_ON       1
#define MD_ED_CFG_NROM_RAM      2
#define MD_ED_CFG_ROM_WE_ON     4

/*
 * With the configuration above the EverDrive shows only the first 16MB of
 * its PSRAM: 0x09000000 up mirrors 0x08000000 up (CFG_ROM_BANK, 0x400,
 * shows the second 16MB in both halves instead).  The value its menu
 * starts a game with maps all 32MB, but the register cannot be read back
 * to keep that, so a writable root must end below this.
 */
#define MD_ED_WINDOW_END        0x09000000

extern char __fs_start[], __fs_end[];

/*
 * PSRAM write-reliability counters (see md_machdep_write).  md_wr_fails
 * above 0 means a store never verified even after retries - real
 * corruption risk.  Globals, for a debugger.
 */
unsigned int md_wr_retries;
unsigned int md_wr_fails;

/* Set by md_machdep_rootrw(): the root (cartridge PSRAM) is writable. */
static int md_cart_rw;

/*
 * A swap transfer is a long CPU copy with interrupts off (the kernel runs
 * with REG_IME=0), so the
 * Timer0 audio ISR cannot service the DirectSound ring meanwhile: a sound
 * DMA left running would hit an unmanaged ring wrap and screech.  Idle the
 * sample clock across the copy (as ed.c does around SD DMA), so playback
 * pauses and resumes in place.  No-op when nothing is playing.  Only swap
 * to PSRAM has transfers long enough to matter (up to ~250 KB): GBAED, or
 * the plain build with a writable root.
 */
void
md_machdep_begin(void)
{
#ifdef GBAED
    audio_suspend();
#else
    if (md_cart_rw)
        audio_suspend();
#endif
}

void
md_machdep_end(void)
{
#ifdef GBAED
    audio_resume();
#else
    if (md_cart_rw)
        audio_resume();
#endif
}

void
md_machdep_read(caddr_t dst, caddr_t src, u_int len)
{
	bcopy(src, dst, len);
}

/*
 * In IWRAM: run from ROM, the copy loop's own instruction fetches would
 * share the cartridge bus with the PSRAM stores it makes.
 */
__attribute__((noinline, section(".iwram_text")))
void
md_machdep_write(caddr_t dst, caddr_t src, u_int len)
{
    volatile unsigned short *d;
    unsigned short *s, savewc;
    u_int n, i;

    if ((u_int)dst < MD_CART_START || (u_int)dst >= MD_CART_END) {
        bcopy(src, dst, len);           /* EWRAM: an ordinary copy */
        return;
    }

    /*
     * Writing to EverDrive PSRAM over the cartridge bus.  A 16-bit store
     * can occasionally be dropped when the ROM prefetch unit contends for
     * the same bus while the kernel fetches its own code from ROM and
     * stores into PSRAM; a lost store silently corrupts a swapped-out
     * image (seen as "panic: setrun" after a garbage u-area came back).
     * So turn the prefetch buffer off for the copy and verify each
     * halfword against the VALUE JUST WRITTEN (v), rewriting it until it
     * sticks.  Verifying against v, not by re-reading src, matters: the
     * source is live core that can change under a long copy, so a re-read
     * can differ although the store was right.  The ARM7TDMI has no cache,
     * so the read-back sees real PSRAM.
     */
    d = (volatile unsigned short *)dst;
    s = (unsigned short *)src;
    n = len >> 1;
    savewc = MD_REG_WAITCNT;
    MD_REG_WAITCNT = savewc & ~MD_WAITCNT_PREFETCH;
    for (i = 0; i < n; i++) {
        unsigned short v = s[i];
        int t;

        d[i] = v;
        for (t = 0; d[i] != v && t < 4; t++) {
            d[i] = v;
            md_wr_retries++;            /* a store was dropped and redone */
        }
        if (d[i] != v && md_wr_fails++ == 0)
            printf("md: PSRAM store failed at %x\n", (u_int)&d[i]);
    }
    MD_REG_WAITCNT = savewc;
}

#ifdef MD_ROOT_RW
/*
 * Can the root region (md0a, in cartridge space) be written?  On an
 * EverDrive the cartridge ROM is PSRAM, writable once the register
 * window is unlocked with ROM write-enable on - the setting ed.c's probe
 * uses on GBAED.  Elsewhere (a ROM or other flash cartridge, an emulator)
 * stores to cartridge space go nowhere.  So enable it and try a store.
 * Runs once, when md0 attaches.
 *
 * The store goes just past the root image, where md_machdep_swap() puts
 * swap - unused this early - and never into the image itself: the image
 * starts with the superblock's magic, and a store that lands but reads
 * back stale (the PSRAM can lag a read right behind a write, as
 * md_machdep_write() knows) once left it flipped and unrestored, so the
 * next boot found no root filesystem.  For the same reason the store is
 * retried like md_machdep_write() does before being judged.
 *
 * A root reaching that far past MD_ED_WINDOW_END stays read-only, and
 * the registers are left alone: on an EverDrive, the write-enabled
 * setting would hide the image's end.
 */
int
md_machdep_rootrw(void)
{
    u_int start = ((u_int)__fs_end + DEV_BSIZE - 1) & ~(DEV_BSIZE - 1);
    volatile unsigned short *p = (volatile unsigned short *)start;
    unsigned short v, savewc;
    int ok, t;

    if (start >= MD_ED_WINDOW_END) {
        printf("md0: root ends past 16MB of cartridge space, read-only\n");
        return 0;
    }
    MD_ED_REG(MD_ED_REG_KEY) = 0xA5;
    MD_ED_REG(MD_ED_REG_CFG) = MD_ED_CFG_REGS_ON | MD_ED_CFG_NROM_RAM |
        MD_ED_CFG_ROM_WE_ON;

    savewc = MD_REG_WAITCNT;            /* no prefetch: see md_machdep_write */
    MD_REG_WAITCNT = savewc & ~MD_WAITCNT_PREFETCH;
    v = *p;
    *p = ~v;
    for (t = 0; *p != (unsigned short)~v && t < 4; t++)
        *p = ~v;
    ok = (*p == (unsigned short)~v);
    MD_REG_WAITCNT = savewc;
    md_cart_rw = ok;
    return ok;
}
#endif

/*
 * With a writable root, swap to the PSRAM between the root image and
 * MD_ED_WINDOW_END (about 1.9MB for the 14MB image) rather than the small
 * EWRAM area the linker script sets aside - the bigger the better, as a
 * writable root also brings /etc/rc's motd update and the update and
 * cron daemons.  GBAED's swap is in PSRAM already.
 *
 * That EWRAM area follows the user window directly (kern_gba.ldscript),
 * so the window then grows over it, from 64K to GBAED's 249K: big enough
 * for cc's compiler pass, smlrc.  Called from mdprobe(), before the first
 * user process.
 */
void
md_machdep_swap(caddr_t *startp, caddr_t *endp)
{
    u_int start = ((u_int)__fs_end + DEV_BSIZE - 1) & ~(DEV_BSIZE - 1);

    if (md_cart_rw && start < MD_ED_WINDOW_END &&
        MD_ED_WINDOW_END - start > (u_int)(*endp - *startp)) {
#ifndef GBAED
        extern unsigned gba_user_end;

        if (gba_user_end == (u_int)*startp)
            gba_user_end = (u_int)*endp;
#endif
        *startp = (caddr_t)start;
        *endp = (caddr_t)MD_ED_WINDOW_END;
    }
}
