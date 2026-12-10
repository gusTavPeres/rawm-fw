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

LOG_MODULE_REGISTER(dongle54l, LOG_LEVEL_INF);

static void on_rx(const uint8_t *data, uint8_t len)
{
	/* v0.9: encaminhar ao chip USB (quadro SPI 0x08). Aqui: log. */
	LOG_INF("RX len=%u t=0x%02x", len, len ? data[0] : 0);
}

int main(void)
{
	LOG_INF("=== RAWM dongle 54L (PRX) ===");
	rawm_config_init();
	struct rawm_config *c = rawm_config_get();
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
