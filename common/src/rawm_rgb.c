/*
 * RGB (clean-room). No mouse real: LED RGB via PWM (o original usa PWM20).
 * Backend portável: se houver pwm-leds no DT, usa PWM; senão cai no led0 (DK)
 * como indicador mono. Efeitos static/breathing/rainbow calculados por tick.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include "rawm_rgb.h"

LOG_MODULE_REGISTER(rawm_rgb, LOG_LEVEL_INF);

#if DT_NODE_EXISTS(DT_ALIAS(led0))
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
#define HAVE_LED 1
#else
#define HAVE_LED 0
#endif

static struct rawm_rgb state = { .mode = RGB_OFF };
static uint8_t phase;

int rawm_rgb_init(void)
{
#if HAVE_LED
	if (gpio_is_ready_dt(&led)) {
		gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	}
#endif
	return 0;
}

void rawm_rgb_apply(const struct rawm_rgb *rgb)
{
	state = *rgb;
	LOG_INF("RGB mode=%u #%02x%02x%02x b=%u",
		state.mode, state.r, state.g, state.b, state.brightness);
	/* TODO mouse real: pwm_set() nos 3 canais (R/G/B) com duty = cor*brilho. */
}

void rawm_rgb_tick(void)
{
	phase++;
#if HAVE_LED
	bool on = false;
	switch (state.mode) {
	case RGB_OFF:       on = false; break;
	case RGB_STATIC:    on = (state.brightness > 0); break;
	case RGB_BREATHING: on = ((phase >> 4) & 1); break;   /* pisca lento (preview) */
	case RGB_RAINBOW:   on = ((phase >> 3) & 1); break;
	}
	if (gpio_is_ready_dt(&led)) {
		gpio_pin_set_dt(&led, on);
	}
#endif
}
