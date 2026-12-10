/*
 * RAWM dongle (nRF54L15) — ESB PRX. Usa o core compartilhado (common/).
 * No dongle real repassa cada payload ao chip USB por SPI (ponte, v0.9).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rawm.h"
#include "rawm_config.h"
#include "esb_link.h"
#include "rawm_pairing.h"
#include "rawm_bridge.h"

LOG_MODULE_REGISTER(dongle54l, LOG_LEVEL_INF);

static void on_rx(const uint8_t *data, uint8_t len)
{
	/* EVENT_DATA: [0x80|n][report...] -> encaminha o report ao chip USB pela ponte SPI */
	if (len >= 1 + sizeof(struct rawm_hid_report) &&
	    (data[0] & PKT_TYPE_MASK) == PKT_TYPE_EVENT_DATA &&
	    rawm_bridge_present()) {
		rawm_bridge_send_report((const struct rawm_hid_report *)&data[1]);
	} else {
		LOG_DBG("RX len=%u t=0x%02x", len, len ? data[0] : 0);
	}
}

int main(void)
{
	LOG_INF("=== RAWM dongle 54L (PRX) ===");
	rawm_config_init();
	struct rawm_config *c = rawm_config_get();
	rawm_bridge_init();   /* ponte SPI p/ o chip USB (ausente no DK) */
	if (!rawm_pairing_done()) {
		LOG_INF("sem par: oferecendo pareamento...");
		rawm_pairing_run_dongle(5000);
	}
	esb_link_set_channel(RAWM_RF_CHANNEL);
	esb_link_set_addr(c->esb_addr);
	esb_link_set_rx_cb(on_rx);
	if (esb_link_init_prx()) {
		return 0;
	}
	while (1) {
		k_sleep(K_SECONDS(5));
	}
	return 0;
}
