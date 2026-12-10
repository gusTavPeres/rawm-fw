/*
 * Modo BLE (clean-room): 3º modo do tri-mode. Preview — com CONFIG_BT faz
 * bt_enable() + advertising conectável com aparência de mouse HID; o envio de
 * relatório HID-over-GATT usa o serviço HIDS do Zephyr (TODO: mapa de relatório).
 * Sem CONFIG_BT compila como no-op (mantém os nós ESB-only verdes).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "rawm_ble.h"

LOG_MODULE_REGISTER(rawm_ble, LOG_LEVEL_INF);

#if IS_ENABLED(CONFIG_BT)
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>

static volatile bool connected;

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
	BT_DATA_BYTES(BT_DATA_GAP_APPEARANCE, 0xC2, 0x03),   /* 0x03C2 = HID Mouse */
	BT_DATA(BT_DATA_NAME_COMPLETE, "RAWM Mouse", 10),
};

static void on_connected(struct bt_conn *c, uint8_t err)
{
	connected = (err == 0);
	LOG_INF("BLE %s (err %u)", connected ? "conectado" : "falha", err);
}
static void on_disconnected(struct bt_conn *c, uint8_t reason)
{
	connected = false;
	LOG_INF("BLE desconectado (0x%02x)", reason);
}
BT_CONN_CB_DEFINE(conn_cbs) = { .connected = on_connected, .disconnected = on_disconnected };

int rawm_ble_init(void)
{
	int err = bt_enable(NULL);
	if (err) { LOG_ERR("bt_enable %d", err); return err; }
	err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), NULL, 0);
	if (err) { LOG_ERR("adv %d", err); return err; }
	LOG_INF("BLE anunciando (HID mouse)");
	return 0;
}

int rawm_ble_send_report(const struct rawm_hid_report *r)
{
	if (!connected) { return -ENOTCONN; }
	/* TODO: bt_hids_inp_rep_send() com o report map de mouse. */
	ARG_UNUSED(r);
	return 0;
}

bool rawm_ble_connected(void) { return connected; }

#else  /* !CONFIG_BT */

int rawm_ble_init(void) { return -ENOTSUP; }
int rawm_ble_send_report(const struct rawm_hid_report *r) { ARG_UNUSED(r); return -ENOTSUP; }
bool rawm_ble_connected(void) { return false; }

#endif
