/*
 * Estado de configuração central (compartilhado por todos os nós) persistido
 * em Zephyr settings sobre NVS — como o firmware original (RE §5.1).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>
#if IS_ENABLED(CONFIG_SETTINGS)
#include <zephyr/settings/settings.h>
#endif
#include "rawm_config.h"

LOG_MODULE_REGISTER(rawm_cfg, LOG_LEVEL_INF);

static struct rawm_config cfg;

void rawm_config_defaults(struct rawm_config *c)
{
	memset(c, 0, sizeof(*c));
	c->cpi = 800;
	c->cpi_levels[0] = 400; c->cpi_levels[1] = 800;
	c->cpi_levels[2] = 1600; c->cpi_levels[3] = 3200;
	c->polling_hz = 1000;
	c->lod = 2;
	c->power_mode = RAWM_PM_HP;
	c->sleep_s = 60;
	c->conn = RAWM_CONN_2G4;
	c->rgb = (struct rawm_rgb){ .mode = RGB_STATIC, .r = 0, .g = 0, .b = 255, .brightness = 48 };
	static const uint8_t def[16] = RAWM_ESB_DEFAULT_ADDR;
	memcpy(c->esb_addr, def, 16);
	c->paired = false;
	c->serial = 0;
}

#if IS_ENABLED(CONFIG_SETTINGS)
static int set_cb(const char *name, size_t len, settings_read_cb rc, void *arg)
{
	if (settings_name_steq(name, "blob", NULL)) {
		if (len != sizeof(cfg)) return -EINVAL;
		return rc(arg, &cfg, sizeof(cfg)) >= 0 ? 0 : -EIO;
	}
	return -ENOENT;
}
static struct settings_handler h = { .name = "rawm", .h_set = set_cb };
#endif

int rawm_config_init(void)
{
	rawm_config_defaults(&cfg);
#if IS_ENABLED(CONFIG_SETTINGS)
	int err = settings_subsys_init();
	if (err) return err;
	err = settings_register(&h);
	if (err) return err;
	(void)settings_load();
#else
	LOG_WRN("sem persistência (CONFIG_SETTINGS off): config só em RAM");
#endif
	LOG_INF("cfg: cpi=%u pm=%u lod=%u conn=%u paired=%d",
		cfg.cpi, cfg.power_mode, cfg.lod, cfg.conn, cfg.paired);
	return 0;
}

struct rawm_config *rawm_config_get(void) { return &cfg; }

int rawm_config_save(void)
{
#if IS_ENABLED(CONFIG_SETTINGS)
	int err = settings_save_one("rawm/blob", &cfg, sizeof(cfg));
	LOG_INF("config salva err=%d", err);
	return err;
#else
	LOG_WRN("save ignorado (sem CONFIG_SETTINGS)");
	return -ENOTSUP;
#endif
}
