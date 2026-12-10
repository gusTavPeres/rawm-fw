/*
 * Perfis de energia. A RE mostrou que no firmware original isto é lógica
 * distribuída (clamps de timeout + rest-mode do sensor + cadência de report),
 * sem jump-table; aqui implementamos como uma tabela limpa por modo.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rawm_power.h"
#include "rawm.h"

LOG_MODULE_REGISTER(rawm_power, LOG_LEVEL_INF);

struct profile {
	uint32_t report_period_us;   /* cadência de envio de report */
	uint16_t alive_ms;           /* keepalive do rádio */
	uint8_t  sensor_rest;        /* 0=sempre ativo .. 3=downshift agressivo */
};

/* OFFICE, LP, HP, GAMING */
static const struct profile tbl[4] = {
	[RAWM_PM_OFFICE] = { .report_period_us = 8000,  .alive_ms = 3000, .sensor_rest = 2 }, /* 125 Hz */
	[RAWM_PM_LP]     = { .report_period_us = 4000,  .alive_ms = 3000, .sensor_rest = 3 }, /* 250 Hz, economiza */
	[RAWM_PM_HP]     = { .report_period_us = 1000,  .alive_ms = 3000, .sensor_rest = 1 }, /* 1 kHz */
	[RAWM_PM_GAMING] = { .report_period_us = 125,   .alive_ms = 1000, .sensor_rest = 0 }, /* 8 kHz */
};

static struct profile cur = { 1000, 3000, 1 };

void rawm_power_apply(uint8_t mode)
{
	if (mode > RAWM_PM_GAMING) {
		mode = RAWM_PM_HP;
	}
	cur = tbl[mode];
	LOG_INF("power mode %u: period=%uus alive=%ums rest=%u",
		mode, cur.report_period_us, cur.alive_ms, cur.sensor_rest);
	/* TODO hardware: aplicar sensor_rest nos regs rest1/2/3 do PAW3950 e
	 * ajustar o duty do rádio; preview guarda os parâmetros. */
}

uint32_t rawm_power_report_period_us(void) { return cur.report_period_us; }
uint16_t rawm_power_alive_ms(void) { return cur.alive_ms; }
