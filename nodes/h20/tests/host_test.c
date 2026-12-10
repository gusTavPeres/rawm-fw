/* Teste no PC da logica pura: diferencas com volta do contador e acumulador do USB.
 * cc -I tests/stubs -I common/include -I common/src tests/host_test.c common/src/hid_desc.c && ./a.out
 * SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "m54_usb.h"

static int16_t rx16(const uint8_t *r) { return (int16_t)(r[0] | r[1] << 8); }

int main(void)
{
	/* volta do contador: 65530 -> 4 = +10; 4 -> 65530 = -10 */
	assert(m54_delta16(4, 65530) == 10 && m54_delta16(65530, 4) == -10);
	assert(m54_delta8(2, 250) == 8 && m54_delta8(250, 2) == -8);

	/* pacote perdido nao perde movimento: o dongle ve so as posicoes 0, 30 (perdeu 10 e 20) */
	struct m54_acc acc;
	uint8_t r[7];

	memset(&acc, 0, sizeof(acc));
	assert(!m54_acc_take(&acc, r));
	m54_acc_add(&acc, 0, m54_delta16(30, 0), 0, 0, 0);
	assert(m54_acc_take(&acc, r) && rx16(r + 1) == 30 && !m54_acc_take(&acc, r));

	/* movimento maior que 16 bits num poll: satura e o resto vai no proximo relatorio */
	m54_acc_add(&acc, 1, 40000, -40000, 300, 0);
	assert(m54_acc_take(&acc, r) && rx16(r + 1) == 32767 && rx16(r + 3) == -32767);
	assert(r[0] == 1 && (int8_t)r[5] == 127);
	assert(m54_acc_take(&acc, r) && rx16(r + 1) == 7233 && rx16(r + 3) == -7233 && (int8_t)r[5] == 127);
	assert(m54_acc_take(&acc, r) && rx16(r + 1) == 0 && (int8_t)r[5] == 46);
	assert(!m54_acc_take(&acc, r));

	/* so botao mudou: manda relatorio sem movimento; botao igual e sem movimento: nada */
	m54_acc_add(&acc, 3, 0, 0, 0, 0);
	assert(m54_acc_take(&acc, r) && r[0] == 3 && rx16(r + 1) == 0);
	m54_acc_add(&acc, 3, 0, 0, 0, 0);
	assert(!m54_acc_take(&acc, r));

	/* descritor HID: 7 bytes de relatorio = 5 bits + 3 + 16 + 16 + 8 + 8 */
	assert(m54_hid_desc_len > 0 && m54_hid_desc[m54_hid_desc_len - 1] == 0xC0);
	puts("host_test ok");
	return 0;
}
