# mouse-54h — arquitetura (rascunho)

Mouse trimode (cabo USB, 2.4G a 8 kHz, Bluetooth) com nRF54H20 + PixArt PAW3950, e dongle com
nRF54H20. Referência do que um produto comercial faz: [`REFERENCIA_RAWM.md`](REFERENCIA_RAWM.md).

Marcação: **[SDK]** conferido nos arquivos do nRF Connect SDK v3.4.3 (2026-12-10);
**[build]** compilado neste repositório; **[est]** estimativa a medir; **[decidir]** em aberto.

## 1. O que o nRF54H20 oferece para isto
| Fato | Onde | Nível |
|---|---|---|
| Núcleos usados: `cpuapp` (aplicação) e `cpurad` (rádio); também há `cpuppr`/`cpuflpr` (RISC-V) | `boards/nordic/nrf54h20dk/*.yaml` | [SDK] |
| Controlador USB **High-Speed** `usbhs@86000` (Synopsys DWC2), habilitado no `cpuapp` como `zephyr_udc0` | `nrf54h20.dtsi`, `nrf54h20dk_nrf54h20_cpuapp.dts` | [SDK] |
| HID a **125 µs (8 kHz)** em HS: o `nrf_desktop` já configura `in-polling-period-us = <125>` no dongle do nRF54H20 | `nrf_desktop/configuration/nrf54h20dk_nrf54h20_cpuapp/app_dongle.overlay` | [SDK] |
| `nrf_desktop` em HS entrega o relatório alinhado ao SOF (`DESKTOP_USB_HID_REPORT_SENT_ON_SOF`) para reduzir jitter, ao custo de um relatório a mais no pipeline | `Kconfig.usb_state` | [SDK] |
| Rádio só no `cpurad`; os exemplos ESB do NCS rodam em `nrf54h20dk/nrf54h20/cpurad` | `samples/esb/*/sample.yaml` | [SDK] |
| ESB a **4 Mbit/s** (`ESB_BITRATE_4MBPS`, modo `Nrf_4Mbit_0BT6`) existe para o nRF54H20 | `esb.h`, `nrf54h20_types.h` | [SDK] |
| Só no nRF54H20: `ESB_FAST_SWITCHING` (troca TX↔RX rápida) e `ESB_FAST_CHANNEL_SWITCHING` (troca de canal sem desligar o rádio), ambos EXPERIMENTAIS | `subsys/esb/Kconfig` | [SDK] |
| IPC `cpuapp`↔`cpurad`: `ipc_service` no nó `ipc0` (`cpuapp_cpurad_ipc`) da placa | `nrf54h20dk_*.dts`, `samples/ipc/ipc_service` | [SDK] |
| Dono de cada periférico vai numa tabela (PERIPHCONF/UICR) gerada no build; dois núcleos pedindo o mesmo recurso **impedem o boot** e o build já acusa | ferramenta `ironside periphconf-check` | [build] |
| SPI do domínio global precisa de `memory-regions = <&cpuapp_dma_region>` | erro de compilação do `spi_nrfx_spim` | [build] |
| Tick do kernel: 31.250 Hz (32 µs): um `k_timer` de 125 µs vira 128 µs | `.config` | [build] |

**Por que o nRF54H20:** o RAWM usa nRF54L15 (sem USB) + um segundo chip só para o USB HS, ligado por
SPI a 32 MHz [RE]. No nRF54H20 o USB HS é interno: some o chip ponte, o barramento SPI e o firmware
extra (e a latência desse salto). Em troca, rádio e aplicação ficam em núcleos diferentes (IPC).

## 2. Divisão de tarefas (como está no esqueleto)
```
MOUSE                                   DONGLE
cpuapp: sensor (SPI) + botões           cpurad: ESB PRX
   │  IPC (8 bytes)                        │  IPC (8 bytes)
cpurad: ESB PTX  ───── 2.4G ─────────▶  cpuapp: acumula → USB HS HID (125 µs)
```
- **Pacote de 8 bytes** (`common/include/m54_link.h`) com **posição acumulada** (contadores de
  16 bits que dão a volta), não deslocamento: pacote perdido custa latência, não movimento. Isso
  permite poucas retransmissões (padrão 2) ou nenhum ACK. O RAWM tem a mesma necessidade; o
  formato dele no ar é desconhecido (ver o relatório da engenharia reversa, se sair).
- O dongle soma o que chega entre dois polls USB e manda um relatório por poll; o excesso de
  16 bits fica para o próximo (`m54_acc_take`).
- Relatório HID de 7 bytes com X/Y de 16 bits (a 8 kHz e DPI alto passa de ±127 por relatório).

[decidir] Sensor no `cpurad` em vez do `cpuapp` tira o salto de IPC entre ler e transmitir
(medir quanto o IPC custa antes; se for poucos µs, manter como está).

## 3. Orçamento de tempo a 8 kHz (125 µs) [est]
Pacote ESB a 4 Mbit/s: preâmbulo + endereço de 5 bytes + PCF de 9 bits + 8 bytes + CRC de 2 bytes
≈ 17 bytes ≈ 35 µs no ar; ACK sem payload ≈ 9 bytes ≈ 18 µs; mais o liga do rádio (ramp-up,
reduzido com `use_fast_ramp_up`) e a troca TX→RX. Fica na casa de 100 µs por transação com ACK:
cabe em 125 µs, mas sem folga para retransmitir. A 2 Mbit/s o tempo no ar dobra e não cabe com
ACK. Por isso: 4 Mbit/s, pacote curto, posição acumulada e ACK opcional. **Medir no ar** (ex.:
contadores `tx_ok/tx_fail` que o rádio já imprime, e `pollrate.py` no PC).

O ritmo de 8 kHz deve vir do sensor (pino MOTION / leitura sincronizada) ou do rádio, não do
`k_timer` do `cpuapp` (que dá 128 µs). [decidir] Sincronizar o envio do mouse ao SOF do dongle
(o dongle manda a fase no payload do ACK) reduz o jitter entre "chegou no ar" e "saiu no USB".

## 4. Trimode
- **Cabo**: o mouse também tem USB HS (o `cpuapp` do nRF54H20 tem `usbhs`); com VBUS presente, mandar
  o relatório direto pelo USB do próprio mouse (`common/src/usb_dev.c` já serve). [a fazer]
- **2.4G**: o que o esqueleto faz.
- **Bluetooth**: o `nrf_desktop` já tem HID por BLE com LLPM no nRF54H20; ESB e BLE no mesmo rádio
  exigem dividir o tempo (há exemplos `esb_ptx_ble`/`esb_prx_ble` no NCS para o nRF54H20). [a fazer]

## 5. Configuração pelo PC [decidir]
Opções: (a) mesmo protocolo do RAWM (o `rawm_gui.py` já funcionaria); (b) protocolo próprio, mais
limpo (versão, estado em TLV, sem campos que mudam o layout). Em qualquer caso: interface HID
vendor de 64 bytes, consulta que devolve o estado inteiro, escrita que é confirmada por releitura.

## 6. Próximos passos
1. Com a DK: gravar `dongle` numa e `mouse` na outra (sensor falso) e medir com
   `tools/pollrate.py` do rawm-linux: taxa, jitter, perdas (`recebidos/perdidos` no log do dongle).
2. Testar 4 Mbit/s vs 2 Mbit/s, retransmissões 0/1/2, `ESB_FAST_SWITCHING`.
3. Driver do PAW3950 (datasheet da PixArt) no lugar do sensor falso.
4. Pareamento (endereço por par, gravado na flash), troca de canal, economia de energia.
5. Modo cabo e Bluetooth; configuração pelo PC.
