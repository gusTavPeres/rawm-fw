/*
 * Formato do relatorio de movimento: o mesmo pacote passa pelo radio (payload ESB) e pelo
 * IPC entre cpuapp e cpurad. 8 bytes: cabe num payload ESB curto (menos tempo no ar).
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef M54_LINK_H_
#define M54_LINK_H_

#include <stdint.h>

#define M54_IPC_ENDPOINT "m54"

/*
 * Posicao ACUMULADA (contadores que dao a volta), nao deslocamento: o dongle calcula a diferenca
 * para o ultimo pacote recebido. Pacote perdido no ar custa so latencia (o proximo traz a
 * posicao nova), nunca movimento; por isso da para usar poucas retransmissoes ou nenhum ACK.
 * Botoes: bit0 esquerdo, bit1 direito, bit2 meio, bit3 voltar, bit4 avancar.
 */
struct m54_motion {
	uint8_t seq;      /* contador de pacotes: so para estatistica de perdas */
	uint8_t buttons;
	uint16_t x;       /* posicao acumulada em contagens do sensor (LE, modulo 65536) */
	uint16_t y;
	uint8_t wheel;    /* acumulado, modulo 256 */
	uint8_t pan;
} __attribute__((packed));

/* Diferenca entre duas leituras acumuladas, valida se |delta| < metade do contador. */
static inline int16_t m54_delta16(uint16_t now, uint16_t before)
{
	return (int16_t)(uint16_t)(now - before);
}

static inline int8_t m54_delta8(uint8_t now, uint8_t before)
{
	return (int8_t)(uint8_t)(now - before);
}

_Static_assert(sizeof(struct m54_motion) == 8, "m54_motion deve ter 8 bytes");

#endif /* M54_LINK_H_ */
