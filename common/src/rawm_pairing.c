/*
 * Pareamento ESB (clean-room). O mass-erase apaga o esb_addr de fábrica; este
 * módulo regenera e troca um novo endereço entre mouse e dongle, salvando em NVS.
 *
 * Handshake (preview) no canal RAWM_PAIR_CHANNEL com o endereço de bootstrap:
 *  - dongle gera addr novo -> envia PAIR_OFFER(16 B) repetidamente;
 *  - mouse recebe, grava, responde PAIR_ACK; ambos adotam o addr novo.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include "rawm_pairing.h"
#include "rawm_config.h"
#include "esb_link.h"
#include "rawm.h"

LOG_MODULE_REGISTER(rawm_pair, LOG_LEVEL_INF);

const uint8_t rawm_pair_bootstrap_addr[16] = {
	0x52, 0x41, 0x57, 0x4d, 0x50, 0x41, 0x49, 0x52,   /* "RAWMPAIR" */
	0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7,
};

#define PAIR_OFFER 0x51   /* [0x51][16 B addr] */
#define PAIR_ACK   0x52   /* [0x52] */

static volatile bool got_offer, got_ack;
static uint8_t offered[16];

static void rx_cb(const uint8_t *data, uint8_t len)
{
	if (len >= 1 && data[0] == PAIR_OFFER && len >= 17) {
		memcpy(offered, &data[1], 16);
		got_offer = true;
	} else if (len >= 1 && data[0] == PAIR_ACK) {
		got_ack = true;
	}
}

/* ponytail: PRNG simples (xorshift) p/ preview; em produção usar o TRNG
 * (sys_rand_get + CONFIG_ENTROPY_GENERATOR) para o endereço de pareamento. */
static void prng_fill(uint8_t *buf, size_t n)
{
	uint32_t s = k_cycle_get_32() ^ 0x9e3779b9u;
	for (size_t i = 0; i < n; i++) {
		s ^= s << 13; s ^= s >> 17; s ^= s << 5;
		buf[i] = (uint8_t)s;
	}
}

void rawm_pairing_generate(void)
{
	struct rawm_config *c = rawm_config_get();
	prng_fill(c->esb_addr, 16);
	/* prefixo[0] serve de "logical addr"; garante != 0 e != 0xFF */
	if (c->esb_addr[8] == 0x00 || c->esb_addr[8] == 0xFF) {
		c->esb_addr[8] = 0xA1;
	}
	c->paired = true;
}

int rawm_pairing_run_dongle(uint32_t timeout_ms)
{
	struct rawm_config *c = rawm_config_get();
	uint8_t pkt[17];

	rawm_pairing_generate();
	pkt[0] = PAIR_OFFER;
	memcpy(&pkt[1], c->esb_addr, 16);

	got_ack = false;
	esb_link_set_rx_cb(rx_cb);
	esb_link_set_addr(rawm_pair_bootstrap_addr);
	esb_link_set_channel(RAWM_PAIR_CHANNEL);
	if (esb_link_init_prx()) {
		return -EIO;
	}
	int64_t end = k_uptime_get() + timeout_ms;
	while (k_uptime_get() < end && !got_ack) {
		esb_link_send(pkt, sizeof(pkt));   /* PRX envia no ACK payload */
		k_msleep(5);
	}
	esb_link_disable();
	if (!got_ack) {
		LOG_WRN("pareamento: sem ACK do mouse");
		return -ETIMEDOUT;
	}
	rawm_config_save();
	LOG_INF("pareado (dongle), addr salvo");
	return 0;
}

int rawm_pairing_run_mouse(uint32_t timeout_ms)
{
	struct rawm_config *c = rawm_config_get();
	uint8_t ack = PAIR_ACK;

	got_offer = false;
	esb_link_set_rx_cb(rx_cb);
	esb_link_set_addr(rawm_pair_bootstrap_addr);
	esb_link_set_channel(RAWM_PAIR_CHANNEL);
	if (esb_link_init_ptx()) {
		return -EIO;
	}
	int64_t end = k_uptime_get() + timeout_ms;
	while (k_uptime_get() < end && !got_offer) {
		k_msleep(2);
	}
	if (got_offer) {
		memcpy(c->esb_addr, offered, 16);
		c->paired = true;
		esb_link_send(&ack, 1);
		k_msleep(10);
	}
	esb_link_disable();
	if (!got_offer) {
		return -ETIMEDOUT;
	}
	rawm_config_save();
	LOG_INF("pareado (mouse), addr salvo");
	return 0;
}

bool rawm_pairing_done(void) { return rawm_config_get()->paired; }
