#ifndef _UART_H
#define _UART_H

#define NUART     1
#define UART0     0x3FF40000
#define UART0_AHB 0x60000000

/* this is not used due to errata. */
#define UART_FIFO     (*(volatile uint32_t *)(UART0 + 0x00))

#define UART_AHB_FIFO (*(volatile uint32_t *)(UART0_AHB + 0x00))
#define UART_INT_RAW  (*(volatile uint32_t *)(UART0 + 0x04))
#define UART_INT_ST   (*(volatile uint32_t *)(UART0 + 0x08))
#define UART_INT_ENA  (*(volatile uint32_t *)(UART0 + 0x0C))
#define UART_INT_CLR  (*(volatile uint32_t *)(UART0 + 0x10))
#define UART_CLKDIV   (*(volatile uint32_t *)(UART0 + 0x14))
#define UART_STATUS   (*(volatile uint32_t *)(UART0 + 0x1C))
#define UART_CONF1    (*(volatile uint32_t *)(UART0 + 0x24))

#define UART_TXCOUNT() ((UART_STATUS >> 16) & 0xFF)
#define UART_RXCOUNT() (UART_STATUS & 0xFF)

#define UART_INTR_SOURCE	34	/* ETS_UART0_INTR_SOURCE */
#define DPORT_PRO_UART_INTR_MAP	(*(volatile uint32_t *)0x3FF0018C) /* 0x3FF00104 + 4*34 */
#define CPU_INT_UART		13

#define UART_INT_RXFIFO_FULL	(1 << 0)
#define UART_INT_RXFIFO_OVF	(1 << 4)
#define UART_INT_RXFIFO_TOUT	(1 << 8)
#define UART_CONF1_RX_TOUT_EN	(1u << 31)

#ifdef KERNEL

void            uartinit(int unit);
int             uartopen(dev_t dev, int flag, int mode);
int             uartclose(dev_t dev, int flag, int mode);
int             uartread(dev_t dev, struct uio *uio, int flag);
int             uartwrite(dev_t dev, struct uio *uio, int flag);
int             uartselect(dev_t dev, int rw);
int             uartioctl(dev_t dev, u_int cmd, caddr_t addr, int flag);
void            uartintr(dev_t dev);
void            uartstart(struct tty *tp);
void            uartputc(dev_t dev, char c);
char            uartgetc(dev_t dev);

extern struct   tty uartttys[NUART];

#endif /* KERNEL */

#endif /* !_UART_H */
