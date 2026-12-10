/*
 * Relatorio HID do mouse (7 bytes, sem report ID):
 *   [0] botoes 1-5   [1..2] X int16   [3..4] Y int16   [5] roda int8   [6] roda horizontal int8
 * X/Y de 16 bits: a 125 us e DPI alto o deslocamento por relatorio passa de 127.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include "m54_usb.h"

const uint8_t m54_hid_desc[] = {
	0x05, 0x01, 0x09, 0x02, 0xA1, 0x01,        /* Generic Desktop / Mouse / Application */
	0x09, 0x01, 0xA1, 0x00,                    /* Pointer / Physical */
	0x05, 0x09, 0x19, 0x01, 0x29, 0x05,        /* Botoes 1..5 */
	0x15, 0x00, 0x25, 0x01, 0x95, 0x05, 0x75, 0x01, 0x81, 0x02,
	0x95, 0x01, 0x75, 0x03, 0x81, 0x01,        /* 3 bits de enchimento */
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,        /* X, Y */
	0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F,        /* -32767..32767 */
	0x75, 0x10, 0x95, 0x02, 0x81, 0x06,        /* 16 bits, relativo */
	0x09, 0x38, 0x15, 0x81, 0x25, 0x7F,        /* Roda -127..127 */
	0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
	0x05, 0x0C, 0x0A, 0x38, 0x02,              /* Consumer / AC Pan */
	0x95, 0x01, 0x81, 0x06,
	0xC0, 0xC0,
};
const size_t m54_hid_desc_len = sizeof(m54_hid_desc);

static int32_t take(int32_t *acc, int32_t lim)
{
	int32_t v = CLAMP(*acc, -lim, lim);

	*acc -= v;                                 /* o excesso fica para o proximo relatorio */
	return v;
}

void m54_acc_add(struct m54_acc *acc, uint8_t buttons, int32_t dx, int32_t dy, int32_t wheel,
		 int32_t pan)
{
	k_spinlock_key_t k = k_spin_lock(&acc->lock);

	acc->dx += dx;
	acc->dy += dy;
	acc->wheel += wheel;
	acc->pan += pan;
	if (acc->buttons != buttons || dx || dy || wheel || pan) {
		acc->dirty = true;
	}
	acc->buttons = buttons;
	k_spin_unlock(&acc->lock, k);
}

bool m54_acc_take(struct m54_acc *acc, uint8_t r[7])
{
	k_spinlock_key_t k = k_spin_lock(&acc->lock);
	bool send = acc->dirty;

	if (send) {
		int16_t x = take(&acc->dx, 32767), y = take(&acc->dy, 32767);

		r[0] = acc->buttons & 0x1F;
		r[1] = x & 0xFF;
		r[2] = (uint16_t)x >> 8;
		r[3] = y & 0xFF;
		r[4] = (uint16_t)y >> 8;
		r[5] = (int8_t)take(&acc->wheel, 127);
		r[6] = (int8_t)take(&acc->pan, 127);
		acc->dirty = acc->dx || acc->dy || acc->wheel || acc->pan;
	}
	k_spin_unlock(&acc->lock, k);
	return send;
}
