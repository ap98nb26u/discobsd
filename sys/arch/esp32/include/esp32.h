/*
 * Watchdogs.  The ROM leaves the RTC WDT and the TIMG0 WDT running;
 * each is unlocked by writing the key to its write-protect register.
 */
#define RTC_CNTL_WDTCONFIG0	(*(volatile uint32_t *)0x3FF4808C)
#define RTC_CNTL_WDTWPROTECT	(*(volatile uint32_t *)0x3FF480A4)
#define TIMG0_WDTCONFIG0	(*(volatile uint32_t *)0x3FF5F048)
#define TIMG0_WDTWPROTECT	(*(volatile uint32_t *)0x3FF5F064)
#define WDT_WKEY		0x50D83AA1
