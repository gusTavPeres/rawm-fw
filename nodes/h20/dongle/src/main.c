/*
 * Dongle (cpuapp do nRF54H20): recebe os relatorios do radio (cpurad) por IPC, acumula e
 * entrega um relatorio HID por poll USB (125 us em High-Speed).
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/ipc/ipc_service.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/usb/class/usbd_hid.h>

#include <m54_link.h>
#include "m54_usb.h"

LOG_MODULE_REGISTER(m54_dongle, LOG_LEVEL_INF);

static struct m54_acc acc;              /* movimento ainda nao entregue ao USB */
static struct m54_motion last;          /* ultimo pacote: base para as diferencas */
static bool have_last;
static uint32_t lost, received;

static K_SEM_DEFINE(data_ready, 0, 1);
static K_SEM_DEFINE(ept_bound, 0, 1);
static struct ipc_ept ept;

static void ept_bound_cb(void *priv)
{
	k_sem_give(&ept_bound);
}

static void ept_recv_cb(const void *data, size_t len, void *priv)
{
	struct m54_motion m;

	if (len != sizeof(m)) {
		return;
	}
	memcpy(&m, data, sizeof(m));
	if (have_last && m.seq == last.seq) {
		return;                          /* repeticao (ACK perdido) */
	}
	if (have_last) {                     /* 1o pacote so sincroniza a base */
		lost += (uint8_t)(m.seq - last.seq - 1);
		m54_acc_add(&acc, m.buttons, m54_delta16(m.x, last.x), m54_delta16(m.y, last.y),
			    m54_delta8(m.wheel, last.wheel), m54_delta8(m.pan, last.pan));
		k_sem_give(&data_ready);
	}
	last = m;
	have_last = true;
	received++;
}

static struct ipc_ept_cfg ept_cfg = {
	.name = M54_IPC_ENDPOINT,
	.cb = {.bound = ept_bound_cb, .received = ept_recv_cb},
};

int main(void)
{
	const struct device *ipc = DEVICE_DT_GET(DT_NODELABEL(ipc0));
	const struct device *hid = DEVICE_DT_GET(DT_NODELABEL(hid_mouse));
	int err;

	err = m54_usb_init(hid);
	if (err) {
		LOG_ERR("USB: %d", err);
		return 0;
	}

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
	LOG_INF("dongle pronto");

	int64_t next_log = k_uptime_get() + 5000;

	while (true) {
		k_sem_take(&data_ready, K_MSEC(1000));
		m54_usb_send_pending(hid, &acc);   /* espera o poll anterior e envia o acumulado */
		if (k_uptime_get() > next_log) {
			next_log += 5000;
			LOG_INF("recebidos %u perdidos %u", received, lost);
		}
	}
}
