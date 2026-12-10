/* Ponte SPI Nordic<->chip USB companheiro (nós nRF54L). SPDX: Apache-2.0 */
#ifndef RAWM_BRIDGE_H_
#define RAWM_BRIDGE_H_
#include <stdint.h>
#include <stdbool.h>
#include "rawm.h"

int  rawm_bridge_init(void);                                 /* -ENODEV se sem nó */
int  rawm_bridge_send_report(const struct rawm_hid_report *r);/* quadro 0x08 */
int  rawm_bridge_poll(uint8_t *usb_state);                   /* 0x07/0xFF; lê estado */
bool rawm_bridge_present(void);

#endif
