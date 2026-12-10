/*
 * Enlace ESB compartilhado — parâmetros confirmados do RAWM (ver RE):
 * 2 Mbit, payload 32, addr 16 B = base0|base1|prefix[8], canal 80, auto-ack,
 * retransmit 600us x3. Serve mouse (PTX) e dongle (PRX), 54L e 54H.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#if IS_ENABLED(CONFIG_ESB)
#include <esb.h>
#endif
#include "esb_link.h"
#include "rawm.h"

LOG_MODULE_REGISTER(esb_link, LOG_LEVEL_INF);

static uint8_t s_addr[16] = RAWM_ESB_DEFAULT_ADDR;
static uint8_t s_ch = RAWM_RF_CHANNEL;
static esb_link_rx_cb s_rx_cb;

void esb_link_set_addr(const uint8_t addr[16]) { memcpy(s_addr, addr, 16); }
void esb_link_set_channel(uint8_t ch) { s_ch = ch; }
void esb_link_set_rx_cb(esb_link_rx_cb cb) { s_rx_cb = cb; }

#if !IS_ENABLED(CONFIG_ESB)
/* Build sem ESB (ex.: modo BLE): stubs. */
int esb_link_init_ptx(void) { return -ENOTSUP; }
int esb_link_init_prx(void) { return -ENOTSUP; }
void esb_link_disable(void) {}
int esb_link_send(const uint8_t *d, size_t n) { ARG_UNUSED(d); ARG_UNUSED(n); return -ENOTSUP; }
#else

static void event_handler(struct esb_evt const *event)
{
	struct esb_payload rx;

	switch (event->evt_id) {
	case ESB_EVENT_TX_FAILED:
		esb_flush_tx();
		break;
	case ESB_EVENT_RX_RECEIVED:
		while (esb_read_rx_payload(&rx) == 0) {
			if (s_rx_cb) {
				s_rx_cb(rx.data, rx.length);
			}
		}
		break;
	default:
		break;
	}
}

static int common_init(enum esb_mode mode)
{
	struct esb_config cfg = ESB_DEFAULT_CONFIG;

	cfg.mode = mode;
	cfg.protocol = ESB_PROTOCOL_ESB_DPL;
	cfg.bitrate = ESB_BITRATE_2MBPS;
	cfg.payload_length = RAWM_ESB_PAYLOAD_LEN;
	cfg.retransmit_delay = 600;
	cfg.retransmit_count = 3;
	cfg.selective_auto_ack = false;
	cfg.event_handler = event_handler;

	int err = esb_init(&cfg);
	err = err ?: esb_set_base_address_0(&s_addr[0]);
	err = err ?: esb_set_base_address_1(&s_addr[4]);
	err = err ?: esb_set_prefixes(&s_addr[8], 8);
	err = err ?: esb_set_rf_channel(s_ch);
	if (err) {
		LOG_ERR("esb init %d", err);
		return err;
	}
	LOG_INF("ESB %s ch=%d 2Mbit payload=%d",
		mode == ESB_MODE_PTX ? "PTX" : "PRX", s_ch, RAWM_ESB_PAYLOAD_LEN);
	return 0;
}

int esb_link_init_ptx(void) { return common_init(ESB_MODE_PTX); }

int esb_link_init_prx(void)
{
	int err = common_init(ESB_MODE_PRX);
	return err ? err : esb_start_rx();
}

void esb_link_disable(void)
{
	esb_disable();
}

int esb_link_send(const uint8_t *data, size_t len)
{
	struct esb_payload p = { 0 };

	p.pipe = 0;
	p.noack = false;
	p.length = (len > RAWM_ESB_PAYLOAD_LEN) ? RAWM_ESB_PAYLOAD_LEN : (uint8_t)len;
	memcpy(p.data, data, p.length);
	return esb_write_payload(&p);
}
#endif /* CONFIG_ESB */
