/* Protocolo RAWM (clean-room): CRC-16/CCITT-FALSE + framing. SPDX: Apache-2.0 */
#ifndef RAWM_PROTO_H_
#define RAWM_PROTO_H_
#include <stdint.h>
#include <stddef.h>

uint16_t rawm_crc16_ccitt_false(const uint8_t *data, size_t len);
/* frame de comando: [cmd|(len>>4)&0xF0][len] + payload. retorna total. */
size_t   rawm_frame_cmd(uint8_t *out, uint8_t cmd, const uint8_t *payload, uint8_t len);
/* empacota em EVENT_DATA: [0x80|len] + dados. */
size_t   rawm_pack_event(uint8_t *out, const uint8_t *data, uint8_t len);

#endif
