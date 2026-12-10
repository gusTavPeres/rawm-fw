/*
 * Dispositivo USB (pilha "next" do Zephyr) com uma interface HID de mouse.
 * Configuracao High-Speed (8 kHz) e Full-Speed (1 kHz) de reserva.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/kernel.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/usb/class/usbd_hid.h>
#include <zephyr/logging/log.h>
#include "m54_usb.h"

LOG_MODULE_REGISTER(m54_usb, LOG_LEVEL_INF);

USBD_DEVICE_DEFINE(m54_usbd, DEVICE_DT_GET(DT_NODELABEL(zephyr_udc0)),
		   CONFIG_M54_USB_VID, CONFIG_M54_USB_PID);
USBD_DESC_LANG_DEFINE(m54_lang);
USBD_DESC_MANUFACTURER_DEFINE(m54_mfr, "mouse-54h");
USBD_DESC_PRODUCT_DEFINE(m54_product, CONFIG_M54_USB_PRODUCT);
USBD_DESC_CONFIG_DEFINE(m54_fs_desc, "FS");
USBD_DESC_CONFIG_DEFINE(m54_hs_desc, "HS");
USBD_CONFIGURATION_DEFINE(m54_fs_cfg, USB_SCD_REMOTE_WAKEUP, 100, &m54_fs_desc);
USBD_CONFIGURATION_DEFINE(m54_hs_cfg, USB_SCD_REMOTE_WAKEUP, 100, &m54_hs_desc);

UDC_STATIC_BUF_DEFINE(m54_report, 8);          /* precisa ficar valido ate o host ler */
static K_SEM_DEFINE(report_free, 1, 1);
static bool hid_ready;

static void iface_ready(const struct device *dev, const bool ready)
{
	hid_ready = ready;
	if (!ready) {
		k_sem_give(&report_free);
	}
}

static void report_done(const struct device *dev, const uint8_t *const report)
{
	k_sem_give(&report_free);
}

static int get_report(const struct device *dev, const uint8_t type, const uint8_t id,
		      const uint16_t len, uint8_t *const buf)
{
	return 0;
}

static const struct hid_device_ops m54_hid_ops = {
	.iface_ready = iface_ready,
	.get_report = get_report,
	.input_report_done = report_done,
};

int m54_usb_init(const struct device *hid)
{
	int err = hid_device_register(hid, m54_hid_desc, m54_hid_desc_len, &m54_hid_ops);

	err = err ?: usbd_add_descriptor(&m54_usbd, &m54_lang);
	err = err ?: usbd_add_descriptor(&m54_usbd, &m54_mfr);
	err = err ?: usbd_add_descriptor(&m54_usbd, &m54_product);
	if (!err && USBD_SUPPORTS_HIGH_SPEED && usbd_caps_speed(&m54_usbd) == USBD_SPEED_HS) {
		err = usbd_add_configuration(&m54_usbd, USBD_SPEED_HS, &m54_hs_cfg);
		err = err ?: usbd_register_all_classes(&m54_usbd, USBD_SPEED_HS, 1, NULL);
	}
	err = err ?: usbd_add_configuration(&m54_usbd, USBD_SPEED_FS, &m54_fs_cfg);
	err = err ?: usbd_register_all_classes(&m54_usbd, USBD_SPEED_FS, 1, NULL);
	err = err ?: usbd_init(&m54_usbd);
	err = err ?: usbd_enable(&m54_usbd);
	return err;
}

void m54_usb_send_pending(const struct device *hid, struct m54_acc *acc)
{
	while (hid_ready && k_sem_take(&report_free, K_MSEC(2)) == 0) {
		if (!m54_acc_take(acc, m54_report)) {
			k_sem_give(&report_free);
			return;
		}
		if (hid_device_submit_report(hid, 7, m54_report) != 0) {
			k_sem_give(&report_free);
			return;
		}
	}
}
