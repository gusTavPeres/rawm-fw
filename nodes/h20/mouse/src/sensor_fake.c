/* Sensor falso: gira num circulo para testar o caminho radio/USB sem hardware.
 * SPDX-License-Identifier: Apache-2.0 */
#include <math.h>
#include "m54_sensor.h"

static float ang;

int m54_sensor_init(void)
{
	return 0;
}

int m54_sensor_read(int16_t *dx, int16_t *dy)
{
	ang += 0.002f;
	*dx = (int16_t)lroundf(4.0f * cosf(ang));
	*dy = (int16_t)lroundf(4.0f * sinf(ang));
	return 0;
}
