/* Enlace ESB compartilhado (PTX mouse / PRX dongle). SPDX: Apache-2.0 */
#ifndef ESB_LINK_H_
#define ESB_LINK_H_
#include <stdint.h>
#include <stddef.h>

/* Define o endereço de 16 B (base0[4]|base1[4]|prefix[8]); chamar ANTES do init.
 * Se não chamado, usa RAWM_ESB_DEFAULT_ADDR. Pareamento (v0.2) usa isto. */
void esb_link_set_addr(const uint8_t addr[16]);
void esb_link_set_channel(uint8_t ch);

/* Handler opcional de RX (dongle): recebe (data,len) de cada payload. */
typedef void (*esb_link_rx_cb)(const uint8_t *data, uint8_t len);
void esb_link_set_rx_cb(esb_link_rx_cb cb);

int esb_link_init_ptx(void);   /* mouse */
int esb_link_init_prx(void);   /* dongle */
int esb_link_send(const uint8_t *data, size_t len);
void esb_link_disable(void);   /* desliga o ESB (p/ re-init com outro addr) */

#endif
