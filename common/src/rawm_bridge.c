/*
 * Ponte SPI Nordic <-> chip USB companheiro (Panchip/WCH) — nós nRF54L.
 * Protocolo CONFIRMADO por RE (RELATORIO §2.2/§7): quadros full-duplex de 36 B,
 * byte[0]=opcode (0x08 dados / 0x07 status / 0xFF idle / 0x87 ack), Nordic mestre
 * a 32 MHz, GPIOs atrst/atmode/atirq. No H20 isto NÃO é usado (USB HS nativo).
 * Build sem o nó `rawm,usb-bridge` (ex. DK): no-op (-ENODEV).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/spi.h>
#include <string.h>
#include "rawm_bridge.h"

LOG_MODULE_REGISTER(rawm_bridge, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(rawm_usb_bridge)
#define HAVE_BRIDGE 1
static const struct spi_dt_spec bus = SPI_DT_SPEC_GET(
	DT_COMPAT_GET_ANY_STATUS_OKAY(rawm_usb_bridge),
	SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB);
#else
#define HAVE_BRIDGE 0
#endif

static bool present;

#if HAVE_BRIDGE
static int xfer(const uint8_t tx[BRIDGE_FRAME_LEN], uint8_t rx[BRIDGE_FRAME_LEN])
{
	const struct spi_buf tb = {.buf = (void *)tx, .len = BRIDGE_FRAME_LEN};
	const struct spi_buf rb = {.buf = rx, .len = BRIDGE_FRAME_LEN};
	const struct spi_buf_set ts = {.buffers = &tb, .count = 1};
	const struct spi_buf_set rs = {.buffers = &rb, .count = 1};
	return spi_transceive_dt(&bus, &ts, &rs);
}
#endif

int rawm_bridge_init(void)
{
#if !HAVE_BRIDGE
	return -ENODEV;
#else
	if (!spi_is_ready_dt(&bus)) {
		return -ENODEV;
	}
	present = true;
	LOG_INF("ponte USB SPI pronta (quadros de %d B)", BRIDGE_FRAME_LEN);
	return 0;
#endif
}

int rawm_bridge_send_report(const struct rawm_hid_report *r)
{
#if HAVE_BRIDGE
	if (!present) return -ENODEV;
	uint8_t tx[BRIDGE_FRAME_LEN] = {0}, rx[BRIDGE_FRAME_LEN];
	tx[0] = BRIDGE_OP_DATA;                 /* 0x08 */
	memcpy(&tx[1], r, sizeof(*r));
	return xfer(tx, rx);
#else
	ARG_UNUSED(r); return -ENODEV;
#endif
}

int rawm_bridge_poll(uint8_t *usb_state)
{
#if HAVE_BRIDGE
	if (!present) return -ENODEV;
	uint8_t tx[BRIDGE_FRAME_LEN] = {0}, rx[BRIDGE_FRAME_LEN];
	tx[0] = BRIDGE_OP_STATUS;               /* 0x07 -> companheiro devolve estado em rx[1] */
	int e = xfer(tx, rx);
	if (!e && usb_state) { *usb_state = rx[1]; }
	return e;
#else
	ARG_UNUSED(usb_state); return -ENODEV;
#endif
}

bool rawm_bridge_present(void) { return present; }
