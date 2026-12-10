/* PAW3950 (clean-room, sequência confirmada por RE). SPDX: Apache-2.0 */
#ifndef PAW3950_H_
#define PAW3950_H_
#include <stdint.h>
#include <stdbool.h>
#include "rawm.h"

int  rawm_sensor_init(void);                 /* 0 ok; -ENODEV sem barramento (DK) */
int  rawm_sensor_set_cpi(uint16_t cpi);
int  rawm_sensor_read(struct rawm_hid_report *rep);
int  rawm_sensor_calibrate_lod(uint8_t level);  /* v0.5 */
bool rawm_sensor_present(void);

#endif
