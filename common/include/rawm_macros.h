/* Macros: armazenar e reproduzir sequências de teclas. SPDX: Apache-2.0 */
#ifndef RAWM_MACROS_H_
#define RAWM_MACROS_H_
#include <stdint.h>
#include <stddef.h>

/* grava um macro cru no slot: payload = [keycode,down,delay_lo,delay_hi]* */
int rawm_macros_set_raw(uint8_t slot, const uint8_t *data, size_t len);

/* callback para emitir um evento de tecla (keycode, pressionado). */
typedef void (*rawm_key_emit)(uint8_t keycode, uint8_t down);

/* reproduz o macro do slot, emitindo via cb e respeitando os delays. */
int rawm_macros_play(uint8_t slot, rawm_key_emit emit);

#endif
