/*
 * Mouse (cpuapp do nRF54H20): le sensor e botoes num laco de ~125 us e manda o movimento
 * acumulado ao nucleo de radio (cpurad) por IPC. O radio transmite por ESB ao dongle.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/ipc/ipc_service.h>
#include <zephyr/logging/log.h>

#include <m54_link.h>
#include "m54_sensor.h"
#include "rawm_config.h"   /* core compartilhado */
#include "rawm_ctl.h"

LOG_MODULE_REGISTER(m54_mouse, LOG_LEVEL_INF);

static atomic_t buttons;
static atomic_t moving = ATOMIC_INIT(1);
static K_SEM_DEFINE(ept_bound, 0, 1);
static struct ipc_ept ept;

/* Botoes da DK: 0 esquerdo, 1 direito, 2 meio; 3 liga/desliga o movimento falso. */
static void input_cb(struct input_event *evt, void *user_data)
{
	int bit;

	switch (evt->code) {
	case INPUT_KEY_0: bit = 0; break;
	case INPUT_KEY_1: bit = 1; break;
	case INPUT_KEY_2: bit = 2; break;
	case INPUT_KEY_3:
		if (evt->value) {
			atomic_set(&moving, !atomic_get(&moving));
		}
		return;
	default:
		return;
	}
	if (evt->value) {
		atomic_or(&buttons, BIT(bit));
	} else {
		atomic_and(&buttons, ~BIT(bit));
	}
}
INPUT_CALLBACK_DEFINE(NULL, input_cb, NULL);

static void ept_bound_cb(void *priv)
{
	k_sem_give(&ept_bound);
}

static struct ipc_ept_cfg ept_cfg = {
	.name = M54_IPC_ENDPOINT,
	.cb = {.bound = ept_bound_cb},
};

int main(void)
{
	const struct device *ipc = DEVICE_DT_GET(DT_NODELABEL(ipc0));
	struct m54_motion m = {0};
	uint8_t last_buttons = 0;
	uint32_t sent = 0, ipc_err = 0;
	int err;

	rawm_config_init();            /* core compartilhado: perfil/config */
	err = m54_sensor_init();
	if (err) {
		LOG_ERR("sensor: %d", err);
		return 0;
	}
	rawm_ctl_apply_all();          /* aplica cpi/energia/rgb da config */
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
	LOG_INF("mouse pronto (%s)", IS_ENABLED(CONFIG_M54_SENSOR_FAKE) ? "sensor falso" : "PAW3950");

	struct k_timer tick;

	k_timer_init(&tick, NULL, NULL);
	k_timer_start(&tick, K_USEC(CONFIG_M54_REPORT_PERIOD_US), K_USEC(CONFIG_M54_REPORT_PERIOD_US));
	int64_t next_log = k_uptime_get() + 5000;

	while (true) {
		int16_t dx = 0, dy = 0;
		uint8_t b = (uint8_t)atomic_get(&buttons);

		k_timer_status_sync(&tick);
		if (atomic_get(&moving) || !IS_ENABLED(CONFIG_M54_SENSOR_FAKE)) {
			(void)m54_sensor_read(&dx, &dy);
		}
		if (dx == 0 && dy == 0 && b == last_buttons) {
			continue;                /* nada novo: nao ocupa o ar (economia de bateria) */
		}
		m.seq++;
		m.buttons = b;
		m.x += (uint16_t)dx;             /* posicao acumulada (ver m54_link.h) */
		m.y += (uint16_t)dy;
		if (ipc_service_send(&ept, &m, sizeof(m)) < 0) {
			ipc_err++;
		} else {
			sent++;
			last_buttons = b;
		}
		if (k_uptime_get() > next_log) {
			next_log += 5000;
			LOG_INF("enviados %u ipc_err %u", sent, ipc_err);
		}
	}
}
