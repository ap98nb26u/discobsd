/*
 * ESP32 hooks for the memory disk, dev/md.c (options MD_MACHDEP).
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/md.h>

extern char __swap_end[], __iswap_start[], __iswap_end[];

#define DEND     ((u_int)__swap_end)  /* end of the SRAM2 part */
#define ISIZE    ((u_int)(__iswap_end - __iswap_start))
#define IADDR(a) ((volatile u_int *)(__iswap_start + ((u_int)(a) - DEND)))

/* bytes of [a, a+len] that lie below DEND (plain memory) */
static u_int
below(caddr_t a, u_int len)
{
    if ((u_int)a + len <= DEND) return len;
    if ((u_int)a >= DEND) return 0;
    return DEND - (u_int)a;
}

void
md_machdep_read(caddr_t dst, caddr_t src, u_int len)
{
    u_int n = below(src, len);
    volatile u_int *s;
    u_int w;

    if (n)
        bcopy(src, dst, n);
    dst += n; len -= n;
    s = IADDR(src + n);    /* block offset: word aligned */
    while (len >= 4) {     /* dst may be unaligned: store bytes */
        w = *s++;
        dst[0] = w; dst[1] = w >> 8; dst[2] = w >> 16; dst[3] = w >> 24;
        dst += 4; len -= 4;
    }
    if (len) {
        w = *s;
        while (len--) { *dst++ = w; w >>= 8; }
    }
}

void
md_machdep_write(caddr_t dst, caddr_t src, u_int len)
{
    u_int n = below(dst, len), w, i;
    volatile u_int *d;

    if (n)
        bcopy(src, dst, n);
    src += n; len -= n;
    d = IADDR(dst + n);
    while (len >= 4) {
        w = src[0] | src[1] << 8 | src[2] << 16 | src[3] << 24;
        *d++ = w;
        src += 4; len -= 4;
    }
    if (len) {
        w = *d;
        for (i = 0; i < len; i++) {
            w &= ~(0xffu << (8 * i));
            w |= (u_int)(u_char)src[i] << (8 * i);
        }
        *d = w;
    }
}

/* md0b = SRAM2 part, then the IRAM part right after it */
void
md_machdep_swap(caddr_t *startp, caddr_t *endp)
{
    *endp = __swap_end + ISIZE;
}

void md_machdep_begin(void) { }
void md_machdep_end(void) { }
int  md_machdep_rootrw(void) { return 0; } /* root is flash */
