/* SPDX-License-Identifier: Apache-2.0 */
#ifndef M54_USB_H_
#define M54_USB_H_

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <m54_link.h>

/* Movimento acumulado entre dois polls USB (o radio/sensor pode ser mais rapido que o USB). */
struct m54_acc {
	struct k_spinlock lock;
	int32_t dx, dy, wheel, pan;
	uint8_t buttons;
	bool dirty;
};

void m54_acc_add(struct m54_acc *acc, uint8_t buttons, int32_t dx, int32_t dy, int32_t wheel,
		 int32_t pan);
/* Tira do acumulador um relatorio HID (7 bytes). Falso se nao ha nada a enviar. */
bool m54_acc_take(struct m54_acc *acc, uint8_t report[7]);

extern const uint8_t m54_hid_desc[];
extern const size_t m54_hid_desc_len;

int m54_usb_init(const struct device *hid);
/* Envia o acumulado quando o relatorio anterior ja foi lido pelo host. */
void m54_usb_send_pending(const struct device *hid, struct m54_acc *acc);

#endif
