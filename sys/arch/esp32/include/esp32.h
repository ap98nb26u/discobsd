/*
 * Watchdogs.  The ROM leaves the RTC WDT and the TIMG0 WDT running;
 * each is unlocked by writing the key to its write-protect register.
 */
#define RTC_CNTL_WDTCONFIG0	(*(volatile uint32_t *)0x3FF4808C)
#define RTC_CNTL_WDTWPROTECT	(*(volatile uint32_t *)0x3FF480A4)
#define TIMG0_WDTCONFIG0	(*(volatile uint32_t *)0x3FF5F048)
#define TIMG0_WDTWPROTECT	(*(volatile uint32_t *)0x3FF5F064)
#define WDT_WKEY		0x50D83AA1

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
