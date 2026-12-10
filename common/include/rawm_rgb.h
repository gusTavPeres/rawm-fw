/* RGB/LED: estado + efeitos. SPDX: Apache-2.0 */
#ifndef RAWM_RGB_H_
#define RAWM_RGB_H_
#include "rawm.h"

int  rawm_rgb_init(void);
void rawm_rgb_apply(const struct rawm_rgb *rgb);  /* define modo/cor */
void rawm_rgb_tick(void);                          /* avança efeitos (chamar ~60 Hz) */

#endif
