/* Dispatcher do protocolo de config (host<->device). SPDX: Apache-2.0 */
#ifndef RAWM_CTL_H_
#define RAWM_CTL_H_
#include <stdint.h>
#include <stddef.h>

/* Processa UMA mensagem já desembrulhada do framing de transporte:
 *   in[0] = cmd | ((len>>4)&0xF0),  in[1] = len&0xFF,  in[2..] = payload.
 * Escreve resposta (p/ CMD_QUERY) em out/out_len (pode ser 0). Retorna 0 ok. */
int rawm_ctl_handle(const uint8_t *in, size_t len, uint8_t *out, size_t *out_len);

/* Aplica toda a config corrente ao hardware (sensor/energia/rgb). */
void rawm_ctl_apply_all(void);

#endif
