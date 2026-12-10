/*
 * PixArt PAW3950 (clean-room). Sequência de power-up, tabela de init, CPI,
 * leitura de movimento e calibração de LOD: CONFIRMADAS por engenharia reversa
 * do firmware oficial (nRF54L15, flash 0x1e814 / 0x1ee40). NÃO é código do
 * fabricante nem do datasheet (NDA). Cross-check família PAW3395.
 * Build sem o nó `paw3950` (ex. DK): rawm_sensor_init() -> -ENODEV e segue.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/spi.h>
#include "paw3950.h"

LOG_MODULE_REGISTER(paw3950, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(pixart_paw3950)
#define HAVE_SENSOR 1
static const struct spi_dt_spec bus = SPI_DT_SPEC_GET(
	DT_COMPAT_GET_ANY_STATUS_OKAY(pixart_paw3950),
	SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_CPOL | SPI_MODE_CPHA);
#else
#define HAVE_SENSOR 0
#endif

#define WR(r) ((uint8_t)((r) | 0x80))
#define RD(r) ((uint8_t)((r) & 0x7F))
#define REG_PRODUCT_ID 0x00
#define REG_MOTION     0x02
#define REG_POWER_UP   0x3A
#define REG_RES_COMMIT 0x47
#define REG_RES_X_L    0x48
#define REG_BANK       0x7F

static bool present;

#if HAVE_SENSOR
static int wr(uint8_t reg, uint8_t val)
{
	uint8_t tx[2] = {WR(reg), val};
	const struct spi_buf b = {.buf = tx, .len = 2};
	const struct spi_buf_set s = {.buffers = &b, .count = 1};
	return spi_write_dt(&bus, &s);
}
static int rd(uint8_t reg, uint8_t *val)
{
	uint8_t tx[2] = {RD(reg), 0}, rx[2] = {0, 0};
	const struct spi_buf tb = {.buf = tx, .len = 2}, rb = {.buf = rx, .len = 2};
	const struct spi_buf_set ts = {.buffers = &tb, .count = 1}, rs = {.buffers = &rb, .count = 1};
	int e = spi_transceive_dt(&bus, &ts, &rs);
	*val = rx[1];
	return e;
}
/* prefixo da tabela de init confirmado (0x1e862..); reg 0xFF = delay(ms) */
static const struct { uint8_t reg, val; } init_tbl[] = {
	{REG_BANK,0x07},{0x40,0x41},{0x41,0x0F},{0x42,0x28},{0x43,0x00},
	{0x4A,0x08},{0x51,0x16},{0x53,0x04},{REG_BANK,0x00},{0xFF,1},
	{REG_BANK,0x0E},{0x55,0xFC},{0x56,0xFF},{REG_BANK,0x01},{0x43,0xF8},
	{0x55,0x28},{0x57,0x1A},{0x5A,0x20},{0x5B,0x0C},{REG_BANK,0x05},
	{0x46,0x1B},{0x5F,0x90},{REG_BANK,0x00},
};
#endif

int rawm_sensor_init(void)
{
#if !HAVE_SENSOR
	LOG_WRN("sem barramento do sensor (build DK) -> modo sem sensor");
	return -ENODEV;
#else
	if (!spi_is_ready_dt(&bus)) {
		return -ENODEV;
	}
	k_msleep(60);
	wr(REG_POWER_UP, 0x5A);
	k_msleep(6);
	uint8_t id = 0;
	for (int i = 0; i < 10; i++) {
		if (rd(REG_PRODUCT_ID, &id) == 0 && id == 0x53) break;
		k_msleep(1);
	}
	if (id != 0x53) { LOG_ERR("Product_ID 0x%02x != 0x53", id); return -EIO; }
	for (size_t i = 0; i < ARRAY_SIZE(init_tbl); i++) {
		if (init_tbl[i].reg == 0xFF) k_msleep(init_tbl[i].val);
		else wr(init_tbl[i].reg, init_tbl[i].val);
	}
	present = true;
	LOG_INF("PAW3950 OK");
	return 0;
#endif
}

int rawm_sensor_set_cpi(uint16_t cpi)
{
	if (cpi > 30000) cpi = 30000;
	uint16_t v = (cpi / 50) - 1;
#if HAVE_SENSOR
	if (!present) return -ENODEV;
	wr(REG_RES_X_L, v & 0xFF); wr(0x49, v >> 8);
	wr(0x4A, v & 0xFF);        wr(0x4B, v >> 8);
	wr(REG_RES_COMMIT, 1);
	return 0;
#else
	ARG_UNUSED(v); return -ENODEV;
#endif
}

int rawm_sensor_read(struct rawm_hid_report *rep)
{
#if HAVE_SENSOR
	if (!present) return -ENODEV;
	uint8_t m, xl, xh, yl, yh;
	rd(REG_MOTION, &m); rd(0x03, &xl); rd(0x04, &xh); rd(0x05, &yl); rd(0x06, &yh);
	rep->dx = (int16_t)(xl | (xh << 8));
	rep->dy = (int16_t)(yl | (yh << 8));
	return 0;
#else
	ARG_UNUSED(rep); return -ENODEV;
#endif
}

/* Calibração de superfície/LOD: regs confirmados 0x23/0x22/0x6C (fn 0x1ee40). */
int rawm_sensor_calibrate_lod(uint8_t level)
{
#if HAVE_SENSOR
	if (!present) return -ENODEV;
	wr(0x23, 0x70); wr(0x22, 1); k_msleep(1);
	uint8_t s = 0;
	for (int i = 0; i < 45; i++) { rd(0x6C, &s); if (s & 0x80) break; k_busy_wait(950); }
	k_msleep(5);
	wr(0x22, 0); wr(0x55, 0); wr(0x40, 0); wr(0x68, 1);
	uint8_t t; rd(0x02, &t); rd(0x03, &t); rd(0x04, &t); rd(0x05, &t); rd(0x06, &t);
	LOG_INF("LOD calib level=%u status=0x%02x", level, s);
	return (s & 0x80) ? 0 : -ETIMEDOUT;
#else
	ARG_UNUSED(level); return -ENODEV;
#endif
}

bool rawm_sensor_present(void) { return present; }
