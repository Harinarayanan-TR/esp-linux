/* SPDX-License-Identifier: Apache-2.0 */
/*
 * linuxboot: 2nd-stage loader that the ESP32-S3 ROM starts directly.
 * Clocks -> octal PSRAM -> cache MMU -> jump to XIP Linux. No FreeRTOS, no app.
 */
#include "bootloader_random.h"
#include <stdint.h>
#include <string.h>
#include "sdkconfig.h"
#include "tune.h"
#include "esp_attr.h"
#include "esp_rom_sys.h"
#include "bootloader_init.h"
#include "bootloader_common.h"
#include "bootloader_utility.h"
#include "esp_rom_uart.h"
#include "esp_cpu.h"
#include "esp_private/esp_psram_impl.h"
#include "esp_private/mspi_timing_tuning.h"
#include "esp_private/spi_flash_os.h"
#include "esp32s3/rom/cache.h"
#include "esp32s3/rom/opi_flash.h"
#include "soc/extmem_reg.h"
#include "soc/rtc.h"
#include "soc/spi_mem_reg.h"
#include "xtensa/hal.h"

#define LINUX_FLASH_OFFSET	0x00010000
#define FLASH_IBUS		0x42000000
#define T(c) do { esp_rom_printf(c); esp_rom_output_tx_wait_idle(0); } while (0)
#define MMU_TABLE		((volatile uint32_t *)DR_REG_MMU_TABLE)
#define MMU_INVALID		0x4000
#define MMU_SPIRAM		0x8000

extern void rom_config_instruction_cache_mode(uint32_t size, uint8_t ways, uint8_t line);
extern void rom_config_data_cache_mode(uint32_t size, uint8_t ways, uint8_t line);

/* Stand-ins for app-only helpers the PSRAM driver calls (quad flash board) */
void spi_flash_set_rom_required_regs(void) {}
void spi_flash_set_vendor_required_regs(void)
{
	SET_PERI_REG_BITS(SPI_MEM_CACHE_FCTRL_REG(1), SPI_MEM_CACHE_USR_CMD_4BYTE_V, 0,
			  SPI_MEM_CACHE_USR_CMD_4BYTE_S);
}
/* Caches are off and nothing runs from flash while timing is tuned */
void spi_flash_disable_cache(uint32_t cpu, uint32_t *state) {}
void spi_flash_restore_cache(uint32_t cpu, uint32_t state) {}
uint64_t esp_gpio_reserve(uint64_t mask) { return mask; }

static void map_linux(void)
{
	int i;

	/* VA +0..16M: flash 1:1; +16..24M: hole; +24..32M: PSRAM */
	for (i = 0; i < 0x100; ++i)
		MMU_TABLE[i] = i;
	for (; i < 0x180; ++i)
		MMU_TABLE[i] = MMU_INVALID;
	for (; i < 0x200; ++i)
		MMU_TABLE[i] = MMU_SPIRAM | (i - 0x180);
}

#include "tune.h"
/* Hardware sequential prefetch: on a miss also pull in the following line(s) */
static void cache_prefetch(void)
{
	uint32_t i_autoload = 0, d_autoload = 0;
#if TUNE_I_LINES
	struct autoload_config ic = { .ena = 1, .order = CACHE_AUTOLOAD_POSITIVE,
		.trigger = TUNE_I_TRIG, .size = CACHE_AUTOLOAD_STEP(TUNE_I_LINES) };
	struct autoload_region_config ir = { .region = CACHE_AUTOLOAD_REGION0, .ena = 1,
		.addr = FLASH_IBUS, .size = 0x01000000 };
	Cache_Config_ICache_Autoload(&ic);
	Cache_Config_ICache_Region_Autoload(&ir);
	Cache_Enable_ICache_Autoload();
	i_autoload = EXTMEM_ICACHE_AUTOLOAD_ENA;
#endif
#if TUNE_D_LINES
	struct autoload_config dc = { .ena = 1, .order = CACHE_AUTOLOAD_POSITIVE,
		.trigger = CACHE_AUTOLOAD_MISS_TRIGGER, .size = CACHE_AUTOLOAD_STEP(TUNE_D_LINES) };
	struct autoload_region_config dr = { .region = CACHE_AUTOLOAD_REGION0, .ena = 1,
		.addr = TUNE_D_ADDR, .size = TUNE_D_SIZE };
	Cache_Config_DCache_Autoload(&dc);
	Cache_Config_DCache_Region_Autoload(&dr);
	Cache_Enable_DCache_Autoload();
	d_autoload = EXTMEM_DCACHE_AUTOLOAD_ENA;
#endif
	Cache_Enable_ICache(i_autoload);
	Cache_Enable_DCache(d_autoload);
}

static uint32_t rtc_us(void)
{
	/* RTC counter runs from chip reset: includes ROM time */
	return (uint32_t)(rtc_time_get() * 1000000ULL / 136000);
}

#ifdef PROFILE
/*
 * Core 1 samples core 0's PC through the debug-assist recorder and counts the
 * samples in 32-byte bins. Zero overhead for core 0.
 *
 * Everything core 1 needs must lie above the kernel's data in internal SRAM
 * (_xip_end in System.map) and below core 1's ROM stack (0x3fced710). The rest
 * of the loader is overwritten as soon as Linux starts, so the code is copied.
 */
#include "soc/assist_debug_reg.h"
#include "soc/system_reg.h"
#include "hal/cpu_utility_ll.h"
#include "esp32s3/rom/ets_sys.h"
#include "esp_rom_uart.h"
#define PROF_MEM	0x3fce5000		/* strings, then code */
#define PROF_CODE	(PROF_MEM + 0x80)
#define PROF_TAB	0x3fce5800		/* open hash: bin << 16 | count */
#define PROF_TAB_END	0x3fced000
#define PROF_SLOTS	((PROF_TAB_END - PROF_TAB) / 4)
#define prof		((volatile uint32_t *)PROF_TAB)
#define DRAM_TO_IRAM	0x6f0000
#define PROF_HOT	0x2000			/* first bins: 256 KB of IRAM */
#ifndef PROFILE_FROM
#define PROFILE_FROM 0
#endif
static const char prof_s1[] = "\nPROF n %u other %u lost %u\n", prof_s2[] = "P %x %u\n", prof_s3[] = "PROFEND\n";
#define PROF_S1		((char *)PROF_MEM)
#define PROF_S2		((char *)PROF_MEM + 0x30)
#define PROF_S3		((char *)PROF_MEM + 0x40)

/* Runs from a copy: no calls except into ROM, no data of the loader. Needs -mtext-section-literals */
static void __attribute__((noreturn, noinline, section(".iram1.prof"))) prof_core1(void)
{
	uint32_t other = 0, lost = 0, n = 0, t0 = esp_cpu_get_cycle_count();
	uint32_t d;

	/* The table covers core 0's loader stack: wait until core 0 is in the kernel */
	while ((REG_READ(ASSIST_DEBUG_CORE_0_RCD_PDEBUGPC_REG) >> 24) != 0x42)
		;
	for (uint32_t i = 0; i < PROF_SLOTS; i++)
		prof[i] = 0;
	while ((d = esp_cpu_get_cycle_count() - t0) < PROFILE * 240000u) {
		uint32_t pc = REG_READ(ASSIST_DEBUG_CORE_0_RCD_PDEBUGPC_REG);
		uint32_t bin = (pc >> 24) == 0x42 ? ((pc - FLASH_IBUS - LINUX_FLASH_OFFSET) >> 5) + PROF_HOT
						  : (pc - 0x4037c000) >> 5;
		if ((pc >> 24) != 0x42 && bin >= PROF_HOT)
			bin = 0x10000;
		if (d < PROFILE_FROM * 240000u)
			continue;
		n++;
		if (bin > 0xffff) {
			other++;
			continue;
		}
		uint32_t i = bin * 40503u % PROF_SLOTS, rare = i, tries = 0, v;
		while ((v = prof[i]) && v >> 16 != bin && ++tries < 16) {
			if ((v & 0xffff) < (prof[rare] & 0xffff))
				rare = i;
			i = i + 1 < PROF_SLOTS ? i + 1 : 0;
		}
		if (v && v >> 16 != bin) {	/* full here: evict the rarest neighbour */
			lost += prof[rare] & 0xffff;
			i = rare;
			v = 0;
		}
		if ((v & 0xffff) != 0xffff)
			prof[i] = (bin << 16 | (v & 0xffff)) + 1;
	}
	while (esp_cpu_get_cycle_count() - t0 < (PROFILE + 300) * 240000u)
		;
	esp_rom_printf(PROF_S1, n, other, lost);
	for (uint32_t i = 0; i < PROF_SLOTS; i++) {
		uint32_t v = prof[i], bin = v >> 16;
		if (v)
			esp_rom_printf(PROF_S2, bin < PROF_HOT ? 0x4037c000 + bin * 32 : FLASH_IBUS + LINUX_FLASH_OFFSET + (bin - PROF_HOT) * 32, v & 0xffff);
	}
	esp_rom_printf(PROF_S3);
	for (;;)
		;
}

static void prof_start(void)
{
	memcpy(PROF_S1, prof_s1, sizeof(prof_s1));
	memcpy(PROF_S2, prof_s2, sizeof(prof_s2));
	memcpy(PROF_S3, prof_s3, sizeof(prof_s3));
	/* Literals precede the code by less than 256 bytes: copy them along */
	uint32_t from = ((uint32_t)prof_core1 & ~3u) - 0x100;
	volatile uint32_t *to = (void *)PROF_CODE;
	for (int i = 0; i < (PROF_TAB - PROF_CODE) / 4; i++)
		to[i] = ((volatile uint32_t *)from)[i];
	cpu_utility_ll_enable_debug(0);
	cpu_utility_ll_enable_record(0);
	ets_set_appcpu_boot_addr((uint32_t)prof_core1 - from + PROF_CODE + DRAM_TO_IRAM);
	REG_SET_BIT(SYSTEM_CORE_1_CONTROL_0_REG, SYSTEM_CONTROL_CORE_1_CLKGATE_EN);
	REG_CLR_BIT(SYSTEM_CORE_1_CONTROL_0_REG, SYSTEM_CONTROL_CORE_1_RUNSTALL);
	REG_SET_BIT(SYSTEM_CORE_1_CONTROL_0_REG, SYSTEM_CONTROL_CORE_1_RESETING);
	REG_CLR_BIT(SYSTEM_CORE_1_CONTROL_0_REG, SYSTEM_CONTROL_CORE_1_RESETING);
}
#endif

void __attribute__((noreturn)) call_start_cpu0(void)
{
	rtc_cpu_freq_config_t cpu;
	uint32_t t0, t1, t2 __attribute__((unused));

	t0 = rtc_us();
	if (bootloader_init() != ESP_OK)
		bootloader_reset();

	/* Calibrated core voltage, then full speed */
	rtc_config_t cfg = RTC_CONFIG_DEFAULT();
	rtc_init(cfg);
	rtc_clk_cpu_freq_mhz_to_config(240, &cpu);
	rtc_clk_cpu_freq_set_config(&cpu);
	esp_rom_set_cpu_ticks_per_us(240);
	t1 = rtc_us();

	Cache_Disable_ICache();
	Cache_Disable_DCache();
	rom_config_instruction_cache_mode(CONFIG_ESP32S3_INSTRUCTION_CACHE_SIZE,
					  CONFIG_ESP32S3_ICACHE_ASSOCIATED_WAYS,
					  CONFIG_ESP32S3_INSTRUCTION_CACHE_LINE_SIZE);
	rom_config_data_cache_mode(CONFIG_ESP32S3_DATA_CACHE_SIZE,
				   CONFIG_ESP32S3_DCACHE_ASSOCIATED_WAYS,
				   TUNE_D_LINE);

	esp_rom_opiflash_pin_config();	/* octal D4-D7 + DQS pads */
	mspi_timing_set_pin_drive_strength();
	mspi_timing_flash_tuning();
	if (esp_psram_impl_enable() != ESP_OK) {
		esp_rom_printf("linuxboot: PSRAM init failed\n");
		for (;;)
			;
	}

	map_linux();
	Cache_Invalidate_ICache_All();
	Cache_Invalidate_DCache_All();
	REG_CLR_BIT(EXTMEM_ICACHE_CTRL1_REG, EXTMEM_ICACHE_SHUT_CORE0_BUS);
	REG_CLR_BIT(EXTMEM_DCACHE_CTRL1_REG, EXTMEM_DCACHE_SHUT_CORE0_BUS);
	cache_prefetch();

	volatile uint32_t *ram = (void *)0x3d800000;
	ram[0] = 0x12345678;
	ram[0x1ffffc] = 0xa5a5c3c3;
	Cache_WriteBack_All();
	Cache_Invalidate_DCache_All();
	if (ram[0] != 0x12345678 || ram[0x1ffffc] != 0xa5a5c3c3)
		esp_rom_printf("linuxboot: PSRAM check failed %x %x\n", ram[0], ram[0x1ffffc]);

#ifdef MEMBENCH
	{
		uint32_t c0, c1, c2, c3, x = 0;
		volatile uint32_t *f = (void *)0x3c010000;
		c0 = esp_cpu_get_cycle_count();
		for (int i = 0; i < 0x40000; i += 8) x += f[i];
		c1 = esp_cpu_get_cycle_count();
		memcpy((void *)0x3df00000, (void *)0x3c010000, 0x100000);
		c2 = esp_cpu_get_cycle_count();
		for (int i = 0; i < 0x40000; i += 8) x += ram[i];
		c3 = esp_cpu_get_cycle_count();
		esp_rom_printf("1MB: flash read %u us, flash->psram %u us, psram read %u us (%x) ctrl %x clk %x\n",
			(c1 - c0) / 240, (c2 - c1) / 240, (c3 - c2) / 240, x,
			REG_READ(SPI_MEM_CTRL_REG(0)), REG_READ(SPI_MEM_CLOCK_REG(0)));
		esp_rom_printf("sramclk %x coreclk %x sctrl %x sramcmd %x smemddr %x ac %x timing %x dinmode %x dinnum %x\n", REG_READ(SPI_MEM_SRAM_CLK_REG(0)), REG_READ(SPI_MEM_CORE_CLK_SEL_REG(0)), REG_READ(SPI_MEM_CACHE_SCTRL_REG(0)), REG_READ(SPI_MEM_SRAM_CMD_REG(0)), REG_READ(SPI_MEM_SPI_SMEM_DDR_REG(0)), REG_READ(SPI_MEM_SPI_SMEM_AC_REG(0)), REG_READ(SPI_MEM_SPI_SMEM_TIMING_CALI_REG(0)), REG_READ(SPI_MEM_SPI_SMEM_DIN_MODE_REG(0)), REG_READ(SPI_MEM_SPI_SMEM_DIN_NUM_REG(0)));
	}
#endif
#if TUNE_TEXT_KB
	/* Run kernel text from PSRAM: copy, then remap the same IBUS address */
	memcpy((void *)0x3def0000, (void *)(0x3c000000 + LINUX_FLASH_OFFSET), TUNE_TEXT_KB * 1024);
	Cache_WriteBack_All();
	Cache_Disable_ICache();
	Cache_Disable_DCache();
	for (int i = 0; i < (TUNE_TEXT_KB + 63) / 64; ++i)
		MMU_TABLE[LINUX_FLASH_OFFSET / 0x10000 + i] = MMU_SPIRAM | (0x6f + i);
	Cache_Invalidate_ICache_All();
	Cache_Invalidate_DCache_All();
	cache_prefetch();
#endif
	t2 = rtc_us();
	/* Noise source for the hardware RNG: Linux seeds its CRNG from it */
	bootloader_random_enable();

	uint32_t entry = FLASH_IBUS + LINUX_FLASH_OFFSET;
#ifdef VERBOSE
	esp_rom_printf("linuxboot: rom %u clk %u mem %u us, entry %x: %x\n",
		       t0, t1 - t0, t2 - t1, entry, *(volatile uint32_t *)entry);
#endif
	esp_rom_output_tx_wait_idle(0);
#ifdef PROFILE
	prof_start();
#endif
	asm volatile ("movi a2, 0; jx %0" :: "r"(entry) : "a2");
	__builtin_unreachable();
}

/* newlib hook expected by the bootloader link */
struct _reent *__getreent(void) { return _GLOBAL_REENT; }
