/* SPDX-License-Identifier: GPL-2.0-only */
/* RAM-only camera probe: clock each known ESP32-S3 camera pinout, read sensor IDs over SCCB */
#include <stdint.h>
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#include "soc/io_mux_reg.h"
#include "soc/ledc_reg.h"
#include "soc/system_reg.h"
#include "soc/gpio_sig_map.h"
#include "esp_rom_sys.h"
#include "esp_rom_gpio.h"

struct pins { const char *name; int8_t xclk, sda, scl, reset, pwdn; };
static const struct pins boards[] = {
	{ "ESP32S3-EYE / Freenove / GOOUUU S3-CAM", 15, 4, 5, -1, -1 },
	{ "XIAO ESP32S3 Sense", 10, 40, 39, -1, -1 },
	{ "ESP32S3-CAM-LCD", 40, 17, 18, 39, -1 },
	{ "DFRobot FireBeetle2/Romeo S3", 45, 1, 2, -1, -1 },
	{ "M5Stack CamS3", 11, 17, 41, 21, -1 },
};
static int sda, scl;
static int dly = 5;
#define DLY() esp_rom_delay_us(dly)
/* open drain: output latch is 0, toggle the output enable */
static void lvl(int pin, int v)
{
	uint32_t m = 1u << (pin & 31);
	if (pin < 32) REG_WRITE(v ? GPIO_ENABLE_W1TC_REG : GPIO_ENABLE_W1TS_REG, m);
	else REG_WRITE(v ? GPIO_ENABLE1_W1TC_REG : GPIO_ENABLE1_W1TS_REG, m);
}
static int rd(int pin) { return pin < 32 ? (REG_READ(GPIO_IN_REG) >> pin) & 1 : (REG_READ(GPIO_IN1_REG) >> (pin - 32)) & 1; }
static void out(int pin, int v)
{
	uint32_t m = 1u << (pin & 31);
	if (pin < 32) REG_WRITE(v ? GPIO_OUT_W1TS_REG : GPIO_OUT_W1TC_REG, m);
	else REG_WRITE(v ? GPIO_OUT1_W1TS_REG : GPIO_OUT1_W1TC_REG, m);
}
static void mux(int pin, int pullup)
{
	uint32_t r = IO_MUX_GPIO0_REG + pin * 4;
	REG_WRITE(r, (1 << MCU_SEL_S) | FUN_IE | (pullup ? FUN_PU : 0) | (2 << FUN_DRV_S));
}
static void start(void) { lvl(sda, 1); lvl(scl, 1); DLY(); lvl(sda, 0); DLY(); lvl(scl, 0); DLY(); }
static void stop(void) { lvl(sda, 0); DLY(); lvl(scl, 1); DLY(); lvl(sda, 1); DLY(); DLY(); }
static int wr(int b)
{
	for (int i = 7; i >= 0; i--) { lvl(sda, (b >> i) & 1); DLY(); lvl(scl, 1); DLY(); lvl(scl, 0); DLY(); }
	lvl(sda, 1); DLY(); lvl(scl, 1); DLY(); int a = !rd(sda); lvl(scl, 0); DLY(); return a;
}
static int rb(void)
{
	int v = 0; lvl(sda, 1);
	for (int i = 0; i < 8; i++) { DLY(); lvl(scl, 1); DLY(); v = v << 1 | rd(sda); lvl(scl, 0); }
	DLY(); lvl(scl, 1); DLY(); lvl(scl, 0); DLY(); return v;
}
static int ping(int a) { start(); int k = wr(a << 1); stop(); return k; }
static int get(int a, int reg, int wide)
{
	start(); wr(a << 1); if (wide) wr(reg >> 8); wr(reg & 255); stop();
	start(); wr(a << 1 | 1); int v = rb(); stop(); return v;
}
static void put(int a, int reg, int v) { start(); wr(a << 1); wr(reg); wr(v); stop(); }
static void xclk(int pin)
{
	REG_SET_BIT(SYSTEM_PERIP_CLK_EN0_REG, SYSTEM_LEDC_CLK_EN); REG_CLR_BIT(SYSTEM_PERIP_RST_EN0_REG, SYSTEM_LEDC_RST);
	REG_WRITE(LEDC_CONF_REG, LEDC_CLK_EN | 1);
	REG_WRITE(LEDC_LSTIMER0_CONF_REG, (0x200 << LEDC_CLK_DIV_LSTIMER0_S) | 1); REG_SET_BIT(LEDC_LSTIMER0_CONF_REG, LEDC_LSTIMER0_PARA_UP);
	REG_WRITE(LEDC_LSCH0_HPOINT_REG, 0); REG_WRITE(LEDC_LSCH0_DUTY_REG, 1 << 4);
	REG_WRITE(LEDC_LSCH0_CONF0_REG, LEDC_SIG_OUT_EN_LSCH0); REG_WRITE(LEDC_LSCH0_CONF1_REG, LEDC_DUTY_START_LSCH0);
	REG_SET_BIT(LEDC_LSCH0_CONF0_REG, LEDC_PARA_UP_LSCH0);
	mux(pin, 0); esp_rom_gpio_connect_out_signal(pin, LEDC_LS_SIG_OUT0_IDX, 0, 0); lvl(pin, 0);
}
void entry(void)
{
	esp_rom_printf("\nCAMPROBE\n");
	for (unsigned i = 0; i < sizeof(boards) / sizeof(*boards); i++) {
		const struct pins *b = &boards[i];
		sda = b->sda; scl = b->scl;
		for (int k = 0; k < 2; k++) { int p = k ? scl : sda; out(p, 0); mux(p, 1); esp_rom_gpio_connect_out_signal(p, SIG_GPIO_OUT_IDX, 0, 0); lvl(p, 1); }
		xclk(b->xclk);
		if (b->reset >= 0) { int p = b->reset; mux(p, 0); esp_rom_gpio_connect_out_signal(p, SIG_GPIO_OUT_IDX, 0, 0); out(p, 0); lvl(p, 0); esp_rom_delay_us(5000); out(p, 1); }
		esp_rom_delay_us(20000);
		int edges = 0;
		for (int n = 0, last = rd(b->xclk); n < 2000; n++) { int v = rd(b->xclk); edges += v != last; last = v; }
		esp_rom_printf("[%s] xclk edges %d idle sda %d scl %d, acks:", b->name, edges, rd(sda), rd(scl));
		for (int a = 8; a < 0x78 && rd(sda); a++) if (ping(a)) esp_rom_printf(" %02x", a);
		esp_rom_printf("\n");
		if (!rd(sda)) goto next;
		if (ping(0x30)) { put(0x30, 0xff, 1); esp_rom_printf("  0x30: OV2640-style id %02x%02x mfr %02x%02x\n", get(0x30, 0x0a, 0), get(0x30, 0x0b, 0), get(0x30, 0x1c, 0), get(0x30, 0x1d, 0)); }
		if (ping(0x3c)) esp_rom_printf("  0x3c: wide id %02x%02x, gc2145-style %02x%02x\n", get(0x3c, 0x300a, 1), get(0x3c, 0x300b, 1), get(0x3c, 0xf0, 0), get(0x3c, 0xf1, 0));
		if (ping(0x21)) esp_rom_printf("  0x21: id %02x%02x gc0308-style %02x\n", get(0x21, 0x0a, 0), get(0x21, 0x0b, 0), get(0x21, 0, 0));
next:		/* release the pins again */
		lvl(b->xclk, 1); if (b->reset >= 0) lvl(b->reset, 1);
		esp_rom_gpio_connect_out_signal(b->xclk, SIG_GPIO_OUT_IDX, 0, 0);
	}
	/* Second look at the factory firmware's pinout: slow, long settle, and are there external pull-ups? */
	sda = 4; scl = 5; dly = 25; mux(4, 0); mux(5, 0);
	for (int k = 0; k < 2; k++) { int p = k ? 5 : 4; out(p, 0); lvl(p, 0); esp_rom_delay_us(50); lvl(p, 1); esp_rom_delay_us(20); esp_rom_printf("pin %d without internal pull-up: %d\n", p, rd(p)); }
	mux(4, 1); mux(5, 1); xclk(15); esp_rom_delay_us(300000);
	for (int n = 0; n < 3; n++) { esp_rom_printf("slow scan:"); for (int a = 1; a < 0x7f; a++) if (ping(a)) esp_rom_printf(" %02x", a); esp_rom_printf("\n"); esp_rom_delay_us(200000); }
	/* data, sync and clock lines: does anything drive them against our pulls? */
	static const uint8_t cam[] = { 11, 9, 8, 10, 12, 18, 17, 16, 6, 7, 13 };
	for (unsigned i = 0; i < sizeof(cam); i++) {
		int p = cam[i], u, d, e = 0; lvl(p, 1);
		REG_WRITE(IO_MUX_GPIO0_REG + p * 4, (1 << MCU_SEL_S) | FUN_IE | FUN_PU); esp_rom_delay_us(100); u = rd(p);
		REG_WRITE(IO_MUX_GPIO0_REG + p * 4, (1 << MCU_SEL_S) | FUN_IE | FUN_PD); esp_rom_delay_us(100); d = rd(p);
		for (int n = 0, l = d; n < 20000; n++) { int v = rd(p); e += v != l; l = v; }
		esp_rom_printf("cam pin %d: pulled up %d, pulled down %d, edges %d\n", p, u, d, e);
	}
	esp_rom_printf("PROBEEND\n");
	for (;;) ;
}
