/* Modo BLE (HID over GATT). No-op se CONFIG_BT desligado. SPDX: Apache-2.0 */
#ifndef RAWM_BLE_H_
#define RAWM_BLE_H_
#include "rawm.h"

int  rawm_ble_init(void);                                /* bt_enable + advertising */
int  rawm_ble_send_report(const struct rawm_hid_report *r);
bool rawm_ble_connected(void);

#endif
