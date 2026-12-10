#include "rawm_proto.h"
#include "rawm.h"

/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, sem reflexão, xorout 0.
 * Equivale ao crc16_compute do driver web (confirmado). */
uint16_t rawm_crc16_ccitt_false(const uint8_t *data, size_t len)
{
	uint16_t crc = 0xFFFF;
	for (size_t i = 0; i < len; i++) {
		crc ^= (uint16_t)data[i] << 8;
		for (int b = 0; b < 8; b++) {
			crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021)
					     : (uint16_t)(crc << 1);
		}
	}
	return crc;
}

size_t rawm_frame_cmd(uint8_t *out, uint8_t cmd, const uint8_t *payload, uint8_t len)
{
	out[0] = (uint8_t)(cmd | ((len >> 4) & 0xF0));
	out[1] = (uint8_t)(len & 0xFF);
	for (uint8_t i = 0; i < len; i++) {
		out[2 + i] = payload[i];
	}
	return (size_t)len + 2;
}

size_t rawm_pack_event(uint8_t *out, const uint8_t *data, uint8_t len)
{
	if (len > PKT_SIZE_MASK) {
		len = PKT_SIZE_MASK;
	}
	out[0] = (uint8_t)(PKT_TYPE_EVENT_DATA | (len & PKT_SIZE_MASK));
	for (uint8_t i = 0; i < len; i++) {
		out[1 + i] = data[i];
	}
	return (size_t)len + 1;
}
