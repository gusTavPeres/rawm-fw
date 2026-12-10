/*
 * Dispatcher do protocolo de config RAWM (clean-room). Formato confirmado:
 *   byte0 = cmd | ((len>>4)&0xF0) ; byte1 = len&0xFF ; payload a seguir.
 * Comandos: CMD_CONFIG (CONFIG_TYPE_*), CMD_ACTION (ACTION_*), CMD_QUERY.
 * Atualiza a config central e aplica ao hardware. SPDX: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include "rawm_ctl.h"
#include "rawm.h"
#include "rawm_config.h"
#include "rawm_proto.h"
#include "paw3950.h"
/* módulos opcionais (aplicação por recurso); presentes conforme o marco */
#if defined(__has_include)
#  if __has_include("rawm_power.h")
#    include "rawm_power.h"
#    define HAVE_POWER 1
#  endif
#  if __has_include("rawm_rgb.h")
#    include "rawm_rgb.h"
#    define HAVE_RGB 1
#  endif
#  if __has_include("rawm_macros.h")
#    include "rawm_macros.h"
#    define HAVE_MACROS 1
#  endif
#endif

LOG_MODULE_REGISTER(rawm_ctl, LOG_LEVEL_INF);

void rawm_ctl_apply_all(void)
{
	struct rawm_config *c = rawm_config_get();

	rawm_sensor_set_cpi(c->cpi);
#ifdef HAVE_POWER
	rawm_power_apply(c->power_mode);
#endif
#ifdef HAVE_RGB
	rawm_rgb_apply(&c->rgb);
#endif
}

int rawm_ctl_handle(const uint8_t *in, size_t len, uint8_t *out, size_t *out_len)
{
	struct rawm_config *c = rawm_config_get();

	if (out_len) {
		*out_len = 0;
	}
	if (len < 2) {
		return -EINVAL;
	}
	uint8_t cmd = in[0] & 0x0F;
	uint16_t plen = (uint16_t)(((in[0] & 0xF0) << 4) | in[1]);
	const uint8_t *p = &in[2];
	if (plen + 2 > len) {
		plen = (uint16_t)(len - 2);   /* defensivo */
	}

	switch (cmd) {
	case CMD_CONFIG: {
		if (plen < 1) return -EINVAL;
		uint8_t type = p[0];
		const uint8_t *d = &p[1];
		uint16_t dl = plen - 1;
		switch (type) {
		case CONFIG_TYPE_MOUSE_PARAM:
			if (dl >= 2) { c->cpi = (uint16_t)(d[0] | (d[1] << 8)); rawm_sensor_set_cpi(c->cpi); }
			if (dl >= 3) { c->polling_hz = (d[2] ? d[2] : 1) * 125; } /* passo 125 Hz */
			if (dl >= 4) { c->lod = d[3]; }
			LOG_INF("MOUSE_PARAM cpi=%u poll=%u lod=%u", c->cpi, c->polling_hz, c->lod);
			break;
		case CONFIG_TYPE_LIGHT:
			if (dl >= 5) {
				c->rgb.mode = d[0]; c->rgb.r = d[1]; c->rgb.g = d[2];
				c->rgb.b = d[3]; c->rgb.brightness = d[4];
#ifdef HAVE_RGB
				rawm_rgb_apply(&c->rgb);
#endif
			}
			break;
		case CONFIG_TYPE_MACRO:
#ifdef HAVE_MACROS
			if (dl >= 1) { rawm_macros_set_raw(d[0], &d[1], dl - 1); }
#endif
			break;
		default:
			LOG_WRN("CONFIG_TYPE 0x%02x nao tratado", type);
			break;
		}
		break;
	}
	case CMD_ACTION: {
		if (plen < 1) return -EINVAL;
		switch (p[0]) {
		case ACTION_SAVE_CONFIG:
			rawm_config_save();
			break;
		case ACTION_CALIB_LOD:
			rawm_sensor_calibrate_lod(c->lod);
			break;
		case ACTION_SET_POWER_MODE:
			if (plen >= 2) {
				c->power_mode = p[1];
#ifdef HAVE_POWER
				rawm_power_apply(c->power_mode);
#endif
			}
			break;
		default:
			LOG_WRN("ACTION 0x%02x nao tratado", p[0]);
			break;
		}
		break;
	}
	case CMD_QUERY: {
		/* resposta compacta: cpi, polling(/125), lod, pm, paired, rgb */
		uint8_t r[10];
		r[0] = c->cpi & 0xFF; r[1] = c->cpi >> 8;
		r[2] = (uint8_t)(c->polling_hz / 125);
		r[3] = c->lod; r[4] = c->power_mode; r[5] = c->paired ? 1 : 0;
		r[6] = c->rgb.mode; r[7] = c->rgb.r; r[8] = c->rgb.g; r[9] = c->rgb.b;
		if (out && out_len) {
			*out_len = rawm_frame_cmd(out, CMD_QUERY_RESULT, r, sizeof(r));
		}
		break;
	}
	default:
		LOG_WRN("CMD 0x%02x nao tratado", cmd);
		return -ENOTSUP;
	}
	return 0;
}
