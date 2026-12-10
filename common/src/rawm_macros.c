/*
 * Macros (clean-room): grava/reproduz sequências de teclas. Guardado na config
 * central (persistido em NVS junto com o resto). SPDX: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rawm_macros.h"
#include "rawm_config.h"
#include "rawm.h"

LOG_MODULE_REGISTER(rawm_macros, LOG_LEVEL_INF);

int rawm_macros_set_raw(uint8_t slot, const uint8_t *data, size_t len)
{
	if (slot >= RAWM_MACRO_SLOTS) {
		return -EINVAL;
	}
	struct rawm_macro *m = &rawm_config_get()->macros[slot];
	size_t n = len / 4;
	if (n > RAWM_MACRO_MAX_STEPS) {
		n = RAWM_MACRO_MAX_STEPS;
	}
	m->n_steps = (uint8_t)n;
	for (size_t i = 0; i < n; i++) {
		m->steps[i].keycode  = data[i * 4 + 0];
		m->steps[i].down     = data[i * 4 + 1];
		m->steps[i].delay_ms = (uint16_t)(data[i * 4 + 2] | (data[i * 4 + 3] << 8));
	}
	LOG_INF("macro slot %u: %u passos", slot, m->n_steps);
	return 0;
}

int rawm_macros_play(uint8_t slot, rawm_key_emit emit)
{
	if (slot >= RAWM_MACRO_SLOTS || !emit) {
		return -EINVAL;
	}
	const struct rawm_macro *m = &rawm_config_get()->macros[slot];
	for (uint8_t i = 0; i < m->n_steps; i++) {
		emit(m->steps[i].keycode, m->steps[i].down);
		if (m->steps[i].delay_ms) {
			k_msleep(m->steps[i].delay_ms);
		}
	}
	return 0;
}
