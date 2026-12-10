/*
 * Nucleo de radio (cpurad) do nRF54H20: enlace ESB <-> IPC com o cpuapp.
 *  - PRX (dongle): pacote recebido pelo ar -> IPC -> cpuapp (USB).
 *  - PTX (mouse):  pacote do cpuapp pelo IPC -> ar.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/ipc/ipc_service.h>
#include <zephyr/logging/log.h>
#include <esb.h>

#include <m54_link.h>

LOG_MODULE_REGISTER(m54_radio, LOG_LEVEL_INF);

/* Endereco do enlace: provisorio; no produto vem do pareamento (gravado na flash). */
static const uint8_t base_addr_0[4] = {0x4d, 0x35, 0x34, 0x48};
static const uint8_t base_addr_1[4] = {0xc2, 0xc2, 0xc2, 0xc2};
static const uint8_t prefixes[8] = {0xe7, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8};

static struct ipc_ept ept;
static K_SEM_DEFINE(ept_bound, 0, 1);

static struct {
	uint32_t rx, tx_ok, tx_fail, ipc_err;
} stats;

static void ept_bound_cb(void *priv)
{
	k_sem_give(&ept_bound);
}

#if defined(CONFIG_M54_ROLE_PTX)
static void ept_recv_cb(const void *data, size_t len, void *priv)
{
	struct esb_payload p = {.pipe = 0, .noack = false};

	if (len != sizeof(struct m54_motion)) {
		return;
	}
	p.length = len;
	memcpy(p.data, data, len);
	if (esb_write_payload(&p) != 0) {
		/* fila cheia: o movimento ja esta somado no proximo pacote do cpuapp */
		stats.tx_fail++;
	}
}
#else
static void ept_recv_cb(const void *data, size_t len, void *priv)
{
	/* dongle -> mouse (configuracao via payload de ACK): ainda nao implementado */
}
#endif

static struct ipc_ept_cfg ept_cfg = {
	.name = M54_IPC_ENDPOINT,
	.cb = {.bound = ept_bound_cb, .received = ept_recv_cb},
};

static void esb_handler(struct esb_evt const *evt)
{
	struct esb_payload rx;

	switch (evt->evt_id) {
	case ESB_EVENT_TX_SUCCESS:
		stats.tx_ok++;
		break;
	case ESB_EVENT_TX_FAILED:
		stats.tx_fail++;
		(void)esb_flush_tx();      /* descarta: o proximo pacote ja tem o movimento */
		break;
	case ESB_EVENT_RX_RECEIVED:
		while (esb_read_rx_payload(&rx) == 0) {
			stats.rx++;
			if (rx.length == sizeof(struct m54_motion) &&
			    ipc_service_send(&ept, rx.data, rx.length) < 0) {
				stats.ipc_err++;
			}
		}
		break;
	default:
		break;
	}
}

static int radio_init(void)
{
	struct esb_config cfg = ESB_DEFAULT_CONFIG;
	int err;

	cfg.protocol = ESB_PROTOCOL_ESB_DPL;
	cfg.event_handler = esb_handler;
	cfg.payload_length = sizeof(struct m54_motion);
	cfg.retransmit_count = CONFIG_M54_RETRANSMITS;
	cfg.retransmit_delay = 150;          /* us; reavaliar medindo no ar */
	cfg.use_fast_ramp_up = true;         /* encurta o liga do radio (TX/RX) */
	cfg.bitrate = ESB_BITRATE_2MBPS;
#if defined(RADIO_MODE_MODE_Nrf_4Mbit_0BT6)
	if (IS_ENABLED(CONFIG_M54_4MBPS)) {
		cfg.bitrate = ESB_BITRATE_4MBPS;
	}
#endif
	cfg.mode = IS_ENABLED(CONFIG_M54_ROLE_PTX) ? ESB_MODE_PTX : ESB_MODE_PRX;

	err = esb_init(&cfg);
	err = err ?: esb_set_base_address_0(base_addr_0);
	err = err ?: esb_set_base_address_1(base_addr_1);
	err = err ?: esb_set_prefixes(prefixes, ARRAY_SIZE(prefixes));
	err = err ?: esb_set_rf_channel(CONFIG_M54_RF_CHANNEL);
	if (!err && cfg.mode == ESB_MODE_PRX) {
		err = esb_start_rx();
	}
	return err;
}

int main(void)
{
	const struct device *ipc = DEVICE_DT_GET(DT_NODELABEL(ipc0));
	int err;

	err = ipc_service_open_instance(ipc);
	if (err < 0 && err != -EALREADY) {
		LOG_ERR("ipc_service_open_instance: %d", err);
		return 0;
	}
	err = ipc_service_register_endpoint(ipc, &ept, &ept_cfg);
	if (err < 0) {
		LOG_ERR("ipc_service_register_endpoint: %d", err);
		return 0;
	}
	k_sem_take(&ept_bound, K_FOREVER);

	err = radio_init();
	if (err) {
		LOG_ERR("ESB init: %d", err);
		return 0;
	}
	LOG_INF("radio %s pronto, canal %d", IS_ENABLED(CONFIG_M54_ROLE_PTX) ? "PTX" : "PRX",
		CONFIG_M54_RF_CHANNEL);

	while (true) {
		k_sleep(K_SECONDS(5));
		LOG_INF("rx %u tx_ok %u tx_fail %u ipc_err %u", stats.rx, stats.tx_ok,
			stats.tx_fail, stats.ipc_err);
	}
}
