/*
 * UART driver for ESP32.
 *
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)cons.c	1.3 (2.11BSD GTE) 1997/4/25
 */

#include <sys/param.h>
#include <sys/conf.h>
#include <sys/user.h>
#include <sys/ioctl.h>
#include <sys/tty.h>
#include <sys/systm.h>
#include <sys/config.h>
#include <sys/stdint.h>
#include <sys/proc.h>

#include <machine/intr.h>
#include <esp32/dev/uart.h>

#define CONCAT(x,y) x ## y
#define BBAUD(x) CONCAT(B,x)

#ifndef UART_BAUD
#define UART_BAUD 115200
#endif

/*
 * ESP32 USART/UART.
 */

struct tty uartttys[NUART];

/*
 * Setup USART/UART.
 */
void
uartinit(int unit)
{
    if (unit != 0)
        return;

    UART_INT_ENA = 0;
    UART_INT_CLR = 0xFFFFFFFF;
}

int
uartopen(dev_t dev, int flag, int mode)
{
    register struct tty *tp;
    register int unit = minor(dev);
    struct proc *pp = u.u_procp;

    if (unit < 0 || unit >= NUART)
        return (ENXIO);

    tp = &uartttys[unit];
    if (! tp->t_addr)
        return (ENXIO);

    tp->t_oproc = uartstart;
    if ((tp->t_state & TS_ISOPEN) == 0) {
        if (tp->t_ispeed == 0) {
            tp->t_ispeed = BBAUD(UART_BAUD);
            tp->t_ospeed = BBAUD(UART_BAUD);
        }
        ttychars(tp);
        tp->t_state = TS_ISOPEN | TS_CARR_ON;
        tp->t_flags = ECHO | XTABS | CRMOD | CRTBS | CRTERA | CTLECH | CRTKIL;
    }
    if ((tp->t_state & TS_XCLUDE) && u.u_uid != 0)
        return (EBUSY);

    /*
     * Opening the console with no process group makes it the controlling
     * tty, recorded as /dev/console so ps matches ttyname(0). t_pgrp
     * always becomes the opener, since update keeps the console open and
     * the tty would otherwise stay in /etc/rc's group. init is skipped
     * so ^C never reaches it.
     */
    tp->t_dev = dev;
    if (pp->p_pid != 1 && pp->p_pgrp == 0) {
        u.u_ttyp = tp;
        u.u_ttyd = (CONS_MAJOR == UART_MAJOR && minor(dev) == CONS_MINOR) ?
            makedev(0, 0) : dev;
        tp->t_pgrp = pp->p_pid;
        pp->p_pgrp = pp->p_pid;
    }
    tp->t_state &= ~TS_WOPEN;
    return 0;
}

/*ARGSUSED*/
int
uartclose(dev_t dev, int flag, int mode)
{
    register int unit = minor(dev);
    register struct tty *tp = &uartttys[unit];

    if (! tp->t_addr)
        return ENODEV;

    ttywflush(tp);
    ttyclose(tp);
    return(0);
}

/*ARGSUSED*/
int
uartread(dev_t dev, struct uio *uio, int flag)
{
    register int unit = minor(dev);
    register struct tty *tp = &uartttys[unit];

    if (! tp->t_addr)
        return ENODEV;

    return ttread(tp, uio, flag);
}

/*ARGSUSED*/
int
uartwrite(dev_t dev, struct uio *uio, int flag)
{
    register int unit = minor(dev);
    register struct tty *tp = &uartttys[unit];

    if (! tp->t_addr)
        return ENODEV;

    return ttwrite(tp, uio, flag);
}

int
uartselect(dev_t dev, int rw)
{
    register int unit = minor(dev);
    register struct tty *tp = &uartttys[unit];

    if (! tp->t_addr)
        return ENODEV;

    return (ttyselect (tp, rw));
}

/*ARGSUSED*/
int
uartioctl(dev_t dev, u_int cmd, caddr_t addr, int flag)
{
    register int unit = minor(dev);
    register struct tty *tp = &uartttys[unit];
    register int error;

    if (! tp->t_addr)
        return ENODEV;

    error = ttioctl(tp, cmd, addr, flag);
    if (error < 0)
        error = ENOTTY;
    return (error);
}

/*
 * Start (restart) transmission on the given line.
 */
void
uartstart(struct tty *tp)
{
    int s;

    s = spltty();
    if (tp->t_state & (TS_TIMEOUT | TS_BUSY | TS_TTSTOP)) {
        splx(s);
        return;
    }
    ttyowake(tp);
    /* Stage 1: no transmit interrupt yet, so drain the queue by polling. */
    while (tp->t_outq.c_cc > 0)
        uartputc(tp->t_dev, getc(&tp->t_outq));
    splx(s);
}

void
uartputc(dev_t dev, char c)
{
    register int s, timo;

    s = spltty();
    /*
     * Try waiting for the console tty to come ready,
     * otherwise give up after a reasonable time.
     */
    timo = 30000;
    while (UART_TXCOUNT() >= 127 && --timo)
	;
    UART_AHB_FIFO = c;
    splx(s);
}

char
uartgetc(dev_t dev)
{
    while (UART_RXCOUNT() == 0)
        ;

    return UART_AHB_FIFO & 0xFF;
}

/*
 * Test to see if device is present.
 * Return true if found and initialized ok.
 */
static int
uartprobe(struct conf_device *config)
{
    int unit = config->dev_unit - 1;
    int is_console = (CONS_MAJOR == UART_MAJOR &&
                      CONS_MINOR == unit);

    if (unit < 0 || unit >= NUART)
        return 0;

    printf("uart%d: pins tx=GPIO1/rx=GPIO3", unit+1);

    if (is_console)
        printf(", console");
    printf("\n");

    /* Initialize the device. */
    uartttys[unit].t_addr = (caddr_t)UART0;

    /* Interrupt when a byte is in the FIFO, or after a short idle time. */
    UART_CONF1 = (UART_CONF1 & ~0x7F & ~(0x7F << 24))
               | 1			/* rxfifo_full_thrhd = 1 */
               | (2 << 24)		/* rx_tout_thrhd */
               | UART_CONF1_RX_TOUT_EN;
    UART_INT_CLR = 0xFFFFFFFF;
    UART_INT_ENA = UART_INT_RXFIFO_FULL | UART_INT_RXFIFO_TOUT
        | UART_INT_RXFIFO_OVF;
    DPORT_PRO_UART_INTR_MAP = CPU_INT_UART;
    intenable_set(1 << CPU_INT_UART);

    if (! is_console)
        uartinit(unit);

    return 1;
}

struct driver uartdriver = {
    "uart", uartprobe,
};

void
uartintr(dev_t dev)
{
    struct tty *tp = &uartttys[minor(dev)];
    int c;

    /* Drain first: RXFIFO_FULL stays raised while the FIFO is at the
     * threshold, so clearing it before would only bring it back. */
    while (UART_RXCOUNT() > 0) {
        c = UART_AHB_FIFO & 0xFF;	/* AHB address, as uartgetc (errata) */
        if (tp->t_state & TS_ISOPEN)
            ttyinput(c, tp);
    }
    UART_INT_CLR = UART_INT_RXFIFO_FULL | UART_INT_RXFIFO_TOUT
        | UART_INT_RXFIFO_OVF;
}
