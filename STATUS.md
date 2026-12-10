# STATUS — o que é real, preview e TODO (honesto)

Todos os 4 alvos **compilam** no NCS v3.4.3. Isto é uma base funcional + previews;
**não** é um clone pronto do RAWM nem foi testado no ar/hardware ainda.

## Builds verificados
| Nó | Board | Build |
|----|-------|-------|
| mouse-54l | nrf54l15dk/nrf54l15/cpuapp | ✅ ~66 KB |
| dongle-54l | nrf54l15dk/nrf54l15/cpuapp | ✅ ~67 KB |
| h20/mouse (+radio) | nrf54h20dk/nrf54h20/cpuapp (sysbuild) | ✅ cpuapp ~57 KB + cpurad ~63 KB |
| mouse-54l BLE | idem + overlay-ble.conf | ✅ ~154 KB |
| h20/dongle, h20/radio PRX | nrf54h20dk/nrf54h20/cpuapp | herdado do projeto base |

## Recurso × estado
| Recurso | Estado | Nota |
|---|---|---|
| Enlace ESB (2 Mbit, addr 16 B, payload 32, auto-ack) | **real** | parâmetros confirmados por RE |
| Driver PAW3950 (power-up, init, CPI, motion, LOD) | **real** | sequência confirmada por RE; falta transcrever a tabela de init completa (NDA) |
| Config central + NVS | **real** | uma chave; ACTION_SAVE_CONFIG |
| Protocolo de config (CRC, dispatch) | **real (parcial)** | CPI/polling/LOD/save/calib/query; faltam campos finos |
| Pareamento ESB | **preview** | gera/guarda addr real; handshake no ar precisa de HW p/ afinar; PRNG simples (trocar por TRNG) |
| Calibração/LOD | **real (mecanismo)** | regs 0x23/0x22/0x6C confirmados; nº do cutoff exato é NDA |
| Perfis de energia | **real (tabela)** | aplica cadência; rest-modes do sensor = TODO |
| Macros | **real** | store/replay; emissão de tecla via callback do nó |
| RGB | **preview** | estado+efeitos; PWM real no mouse = TODO (DK usa LED) |
| BLE (HID-over-GATT) | **preview** | advertising ok; envio de report via bt_hids = TODO; build-gated |
| USB com fio — H20 | **real** | USB HS nativo (pilha USBD-next), já no projeto base |
| USB com fio — 54L (ponte SPI) | **preview** | quadros/opcodes confirmados; precisa do chip Panchip real |
| Coexistência ESB+BT num só binário | **TODO** | hoje são modos alternativos (build separado) |

## Gravar no hardware
- **Seguro agora:** gravar nos **DKs** (`nrfjprog -f NRF54L/NRF54H ... --program ... --chiperase`).
- **No mouse/dongle RAWM reais:** só via SWD; exige mass-erase (apaga pareamento/calibração/
  bootloader do fabricante, sem volta ao stock) e não assina pro DFU oficial. Ver RELATORIO §10
  (no workspace privado de RE).
