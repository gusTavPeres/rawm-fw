/* Config central compartilhada (NVS). SPDX: Apache-2.0 */
#ifndef RAWM_CONFIG_H_
#define RAWM_CONFIG_H_
#include "rawm.h"

int  rawm_config_init(void);              /* settings+NVS; carrega ou defaults */
struct rawm_config *rawm_config_get(void);/* ponteiro p/ estado vivo */
int  rawm_config_save(void);              /* ACTION_SAVE_CONFIG -> NVS */
void rawm_config_defaults(struct rawm_config *c);

#endif
