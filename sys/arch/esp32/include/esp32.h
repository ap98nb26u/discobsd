/*
 * Watchdogs.  The ROM leaves the RTC WDT and the TIMG0 WDT running;
 * each is unlocked by writing the key to its write-protect register.
 */
#define RTC_CNTL_WDTCONFIG0	(*(volatile uint32_t *)0x3FF4808C)
#define RTC_CNTL_WDTWPROTECT	(*(volatile uint32_t *)0x3FF480A4)
#define TIMG0_WDTCONFIG0	(*(volatile uint32_t *)0x3FF5F048)
#define TIMG0_WDTWPROTECT	(*(volatile uint32_t *)0x3FF5F064)
#define WDT_WKEY		0x50D83AA1

/* Software system reset: everything but the RTC, then the ROM boots again. */
#define RTC_CNTL_OPTIONS0	(*(volatile uint32_t *)0x3FF48000)
#define RTC_CNTL_SW_SYS_RST	(1u << 31)

/*
 * ESP32 ROM functions (addresses from ESP-IDF esp32.rom.ld).  The ROM is
 * too far from IRAM for a direct call8 (+-512K), and GCC turns a call
 * through a constant pointer back into one, so ROM_FN hides the value
 * in an empty asm: the call then goes through a register (callx8).
 */
#define ROM_FN(type, addr) \
	({ __typeof__(type) _fn = (type)(addr); __asm__("" : "+a"(_fn)); _fn; })

#define Cache_Read_Disable	ROM_FN(void (*)(int), 0x40009ab8)
#define Cache_Read_Enable	ROM_FN(void (*)(int), 0x40009a84)
#define Cache_Flush		ROM_FN(void (*)(int), 0x40009a14)
#define cache_flash_mmu_set	ROM_FN(unsigned (*)(int, int, unsigned, \
				    unsigned, int, int), 0x400095e0)

#define DPORT_PRO_CACHE_CTRL1	(*(volatile uint32_t *)0x3FF00044)
#define PRO_CACHE_MASK_DROM0	(1<<4)

struct spireg {                 /* VSPI = SPI3, 0x3FF65000 */
    volatile u_int cmd;         /* 0x00 bit18 USR */
    volatile u_int addr;        /* 0x04 */
    volatile u_int ctrl;        /* 0x08 bit26/25 bit order (0 = MSB first) */
    volatile u_int ctrl1;       /* 0x0C */
    volatile u_int rd_status;   /* 0x10 */
    volatile u_int ctrl2;       /* 0x14 delays */
    volatile u_int clock;       /* 0x18 */
    volatile u_int user;        /* 0x1C */
    volatile u_int user1;       /* 0x20 */
    volatile u_int user2;       /* 0x24 */
    volatile u_int mosi_dlen;   /* 0x28 bits - 1 */
    volatile u_int miso_dlen;   /* 0x2C bits - 1 */
    volatile u_int slv_wr_status;/* 0x30 */
    volatile u_int pin;         /* 0x34 */
    volatile u_int slave;       /* 0x38 */
    volatile u_int pad[17];     /* 0x3C..0x7F */
    volatile u_int w[16];       /* 0x80 64-byte buffer */
};
#define VSPI    ((struct spireg *)0x3FF65000)

#define VSPI_USR                (1u << 18)
#define VSPI_USER_MISO          (1u << 28)
#define VSPI_USER_MOSI          (1u << 27)
#define VSPI_USER_DOUTDIN       (1u << 0)
#define VSPI_PIN_CS_DIS         0x7     /* CS0..CS2 no hardware CS */
#define VSPI_CLK_EQU_SYSCLK     (1u << 31)

#define DPORT_PERIP_CLK_EN      (*(volatile u_int *)0x3FF000C0)
#define DPORT_PERIP_RST_EN      (*(volatile u_int *)0x3FF000C4)
#define DPORT_SPI3              (1u << 16)

#define IO_MUX(off)             (*(volatile u_int *)(0x3FF49000 + (off)))
#define IO_MUX_MCU_SEL(f)       ((f) << 12) /* 1 = VSPI on G18/19/23, 2 = GPIO */
#define IO_MUX_FUN_IE           (1u << 9)

#define GPIO_OUT_W1TS           (*(volatile u_int *)0x3FF44008)
#define GPIO_OUT_W1TC           (*(volatile u_int *)0x3FF4400C)
#define GPIO_ENABLE_W1TS        (*(volatile u_int *)0x3FF44024)
#define GPIO_FUNC0_OUT_SEL(n)   (*(volatile u_int *)(0x3FF44530 + 4 * (n)))
#define GPIO_OUT_SEL_GPIO       0x100 /* plain GPIO output */
