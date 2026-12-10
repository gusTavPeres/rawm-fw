/* Pareamento ESB (gera/troca/guarda o esb_addr de 16 B). SPDX: Apache-2.0 */
#ifndef RAWM_PAIRING_H_
#define RAWM_PAIRING_H_
#include <stdint.h>
#include <stdbool.h>

/* Endereço de bootstrap conhecido, usado só durante o pareamento. */
extern const uint8_t rawm_pair_bootstrap_addr[16];

/* Gera um esb_addr aleatório e grava na config (lado dongle). */
void rawm_pairing_generate(void);

/* Handshake (preview, bloqueante com timeout):
 *  - dongle: anuncia o novo addr no canal de pareamento e espera o ACK do mouse.
 *  - mouse:  escuta o novo addr, grava e confirma.
 * Retorna 0 se pareou (addr novo na config, salvo em NVS). */
int rawm_pairing_run_dongle(uint32_t timeout_ms);
int rawm_pairing_run_mouse(uint32_t timeout_ms);

bool rawm_pairing_done(void);

#endif
