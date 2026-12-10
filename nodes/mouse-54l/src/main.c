/*
 * RAWM mouse (nRF54L15) — ESB PTX. Usa o core compartilhado (common/).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rawm.h"
#include "rawm_config.h"
#include "esb_link.h"
#include "paw3950.h"
#include "rawm_proto.h"
#include "rawm_pairing.h"
#include "rawm_ctl.h"
#include "rawm_power.h"
#include "rawm_rgb.h"

LOG_MODULE_REGISTER(mouse54l, LOG_LEVEL_INF);

int main(void)
{
	LOG_INF("=== RAWM mouse 54L (PTX) ===");
	rawm_config_init();
	struct rawm_config *c = rawm_config_get();
	rawm_rgb_init();

	if (rawm_sensor_init() == 0) {
		rawm_ctl_apply_all();   /* cpi/energia/rgb da config */
	}
	if (!rawm_pairing_done()) {
		LOG_INF("sem par: entrando em pareamento...");
		rawm_pairing_run_mouse(3000);   /* best-effort; usa addr default se falhar */
	}
	esb_link_set_channel(RAWM_RF_CHANNEL);
	esb_link_set_addr(c->esb_addr);
	if (esb_link_init_ptx()) {
		return 0;
	}

	struct rawm_hid_report rep = {0};
	uint8_t pkt[RAWM_ESB_PAYLOAD_LEN];

	while (1) {
		if (rawm_sensor_present()) {
			rawm_sensor_read(&rep);
		}
		size_t n = rawm_pack_event(pkt, (const uint8_t *)&rep, sizeof(rep));
		esb_link_send(pkt, n);
		k_usleep(rawm_power_report_period_us());   /* cadência pelo perfil de energia */
	}
	return 0;
}
