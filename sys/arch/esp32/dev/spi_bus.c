#include <sys/param.h>
#include <sys/conf.h>
#include <sys/user.h>
#include <sys/ioctl.h>
#include <sys/systm.h>
#include <sys/uio.h>
#include <sys/spi.h>

#include <machine/esp32.h>

#define APB_KHZ     40000    /* CPU and APB stay on the 40 MHz crystal */

/* CLOCK register for at most khz: N = 1 (divide by 2), PRE rounds up */
static u_int
spi_clockreg(u_int khz)
{
    u_int pre;

    if (khz >= APB_KHZ)
        return VSPI_CLK_EQU_SYSCLK;    /* 40 MHz: LCD only */
    pre = (APB_KHZ + 2 * khz - 1) / (2 * khz); /* 250k -> 80, 20M -> 1 */
    if (pre > 8192)
        pre = 8192;
    return (pre - 1) << 18 | 1 << 12 | 0 << 6 | 1;
}

static u_int
iomux_off(int pin)
{
    switch (pin) {
    case 4:   return 0x48;
    case 14:  return 0x30;
    }
    panic("spi: no IO_MUX offset for pin");
    return 0;
}

static void
gpio_output_high(int pin)
{
    IO_MUX(iomux_off(pin)) = IO_MUX_MCU_SEL(2);
    GPIO_FUNC0_OUT_SEL(pin) = GPIO_OUT_SEL_GPIO;
    GPIO_OUT_W1TS = 1u << pin; /* high before enabling */
    GPIO_ENABLE_W1TS = 1u << pin;
}

int
spi_setup(struct spiio *io, int channel, int cs)
{
    static int done;
    struct spireg *r = VSPI;

    if (!done) {
        /* every CS on the bus high first: SD (G4) and LCD (G14) */
        gpio_output_high(4);
        gpio_output_high(14);

        DPORT_PERIP_CLK_EN |= DPORT_SPI3;
        DPORT_PERIP_RST_EN |= DPORT_SPI3;
        DPORT_PERIP_RST_EN &= ~DPORT_SPI3;

        IO_MUX(0x70) = IO_MUX_MCU_SEL(1);  /* G18 VSPICLK */
        IO_MUX(0x8C) = IO_MUX_MCU_SEL(1);  /* G23 VSPID */
        IO_MUX(0x74) = IO_MUX_MCU_SEL(1) | IO_MUX_FUN_IE;  /* G19 VSPIQ */

        r->slave = 0;    /* master */
        r->ctrl  = 0;    /* MSB first */
        r->ctrl2 = 0;    /* no delays */
        r->pin   = VSPI_PIN_CS_DIS; /* mode 0: CK idle low, no hw CS */
        r->user  = VSPI_USER_MOSI | VSPI_USER_MISO | VSPI_USER_DOUTDIN;
        r->user1 = 0;
        r->user2 = 0;
        done = 1;
    }
    io->bus = r;
    io->cs_tris = 0;
    io->cs_pin = cs;
    io->baud = spi_clockreg(250);
    io->mode = 0;
    gpio_output_high(cs);
    return 0;
}

void spi_brg(struct spiio *io, unsigned khz) { io->baud = spi_clockreg(khz); }
unsigned spi_get_brg(struct spiio *io)
{
    u_int pre, n;

    if (io->baud & VSPI_CLK_EQU_SYSCLK)
        return APB_KHZ;    /* 40000 */
    pre = ((io->baud >> 18) & 0x1FFF) + 1;  /* CLKDIV_PRE + 1 */
    n   = ((io->baud >> 12) & 0x3F) + 1;    /* CLKCNT_N + 1 (= 2) */
    return APB_KHZ / pre / n;
}

void spi_set(struct spiio *io, unsigned m) { io->mode |= m; }
void spi_clr(struct spiio *io, unsigned m) { io->mode &= ~m; }

void
spi_select(struct spiio *io)
{
    io->bus->clock = io->baud;  /* the bus may have run another device */
    GPIO_OUT_W1TC = 1u << io->cs_pin;
}

void
spi_deselect(struct spiio *io)
{
    GPIO_OUT_W1TS = 1u << io->cs_pin;
}

/* one transaction of n <= 64 bytes, full duplex; tx NULL sends 0xFF */
static int
spi_xfer(struct spireg *r, const u_char *tx, u_char *rx, u_int n)
{
    u_int i, j, w, to = 100000;

    for (i = 0; i < n; i += 4) {
        w = 0;
        for (j = 0; j < 4; j++)
            w |= (u_int)(i + j < n ? (tx ? tx[i + j] : 0xFF) : 0xFF) << (8 * j);
        r->w[i / 4] = w;
    }
    r->mosi_dlen = n * 8 - 1;
    r->miso_dlen = n * 8 - 1;
    r->cmd = VSPI_USR;
    while (r->cmd & VSPI_USR)
        if (--to == 0)
            return -1;
    if (rx)
        for (i = 0; i < n; i++)
            rx[i] = r->w[i / 4] >> (8 * (i & 3));
    return 0;
}

unsigned char
spi_transfer(struct spiio *io, unsigned char b)
{
    u_char in;

    if (spi_xfer(io->bus, &b, &in, 1) < 0)
        return 0xF2;  /* timeout, as on pic32 */
    return in;
}

void
spi_bulk_read(struct spiio *io, unsigned len, unsigned char *data)
{
    u_int n;

    for (; len > 0; len -= n, data += n) {
        n = len < 64 ? len : 64;
        spi_xfer(io->bus, 0, data, n);
    }
}

void
spi_bulk_read_32_be(struct spiio *io, unsigned len, char *data)
{
    spi_bulk_read(io, len, (unsigned char *)data);
}

void
spi_bulk_write(struct spiio *io, unsigned len, unsigned char *data)
{
    u_int n;

    for (; len > 0; len -= n, data += n) {
        n = len < 64 ? len : 64;
        spi_xfer(io->bus, data, 0, n);
    }
}

void
spi_bulk_write_32_be(struct spiio *io, unsigned len, char *data)
{
    spi_bulk_write(io, len, (unsigned char *)data);
}
