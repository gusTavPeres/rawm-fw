/* Perfis de energia (Office/LP/HP/Gaming). SPDX: Apache-2.0 */
#ifndef RAWM_POWER_H_
#define RAWM_POWER_H_
#include <stdint.h>

void     rawm_power_apply(uint8_t mode);        /* enum rawm_power */
uint32_t rawm_power_report_period_us(void);     /* período de report do modo atual */
uint16_t rawm_power_alive_ms(void);             /* keepalive do rádio do modo atual */

#endif
