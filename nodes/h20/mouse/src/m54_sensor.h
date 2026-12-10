/* SPDX-License-Identifier: Apache-2.0 */
#ifndef M54_SENSOR_H_
#define M54_SENSOR_H_
#include <stdint.h>

int m54_sensor_init(void);
/* Movimento desde a ultima leitura. 0 = ok. */
int m54_sensor_read(int16_t *dx, int16_t *dy);
#endif
