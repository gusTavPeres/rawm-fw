# mouse-54h

Esqueleto de mouse sem fio a 8 kHz com **nRF54H20** (mouse e dongle), Zephyr/nRF Connect SDK v3.4.3.
Arquitetura e decisões: [`docs/ARQUITETURA.md`](docs/ARQUITETURA.md). O que um mouse comercial faz
(RAWM LEVIATHAN V4, medido): [`docs/REFERENCIA_RAWM.md`](docs/REFERENCIA_RAWM.md).

| Pasta | Núcleo | Função |
|---|---|---|
| `dongle/` | cpuapp | USB High-Speed HID a 125 µs; recebe do rádio por IPC |
| `mouse/` | cpuapp | sensor (PAW3950 ou falso) + botões; manda ao rádio por IPC |
| `radio/` | cpurad | ESB a 4 Mbit/s: PRX no dongle, PTX no mouse (escolhido no sysbuild) |
| `common/` | — | formato do pacote, USB/HID e acumulador compartilhados |

## Compilar
```sh
source ~/ncs/ncs-env      # NCS v3.4.3 + toolchain (nrfutil sdk-manager)
west build -b nrf54h20dk/nrf54h20/cpuapp --sysbuild -d build/dongle dongle
west build -b nrf54h20dk/nrf54h20/cpuapp --sysbuild -d build/mouse  mouse
# com o sensor real (pinos de EXEMPLO, conferir antes):
west build -b nrf54h20dk/nrf54h20/cpuapp --sysbuild -d build/mouse_paw mouse -- \
  -Dmouse_EXTRA_DTC_OVERLAY_FILE=$PWD/mouse/exemplo_paw3950.overlay
west flash -d build/dongle   # (com a DK ligada)
```
Teste da lógica no PC: `cc -I tests/stubs -I common/include -I common/src tests/host_test.c common/src/hid_desc.c && ./a.out`

## Meta: o que o RAWM LEVIATHAN V4 entrega (medido em 2026-12-10)
Linux, evdev, carimbo de tempo do kernel; mouse mexendo em círculos devagar e rápido.
Ferramentas: `pollrate.py` (do [rawm-linux](https://github.com/gusTavPeres/rawm-linux)) e
`tools/medir_8k.py` (desta pasta). Captura bruta: `docs/rawm_8k_2026-12-10.csv`.

**2.4G, receptor, polling 8000 Hz** (bateria 62%, 41.242 relatórios em 6 s):

| Medida | Valor |
|---|---|
| Intervalo mínimo | 125 µs, sempre na grade do USB (variação ±2 µs) |
| Intervalos de 125 / 250 / 375 µs | 61,9% / 33,1% / 3,0% |
| p99 / máximo | 500 µs / 630 µs |
| Taxa média (inclui microframes sem dado) | 5,5 kHz; até 7,5 kHz em janelas de 250 ms |

Microframe pulado conforme a velocidade (`medir_8k.py`):

| Velocidade | Relatórios | Microframe pulado antes |
|---|---|---|
| rápido (≥ 24 contagens/ms) | 10.459 | **0,0%** |
| médio (8–24 contagens/ms) | 24.546 | 1,6% |
| lento (< 8 contagens/ms) | 6.200 | 48,8% |

Leitura: em movimento rápido o enlace preenche todos os microframes de 125 µs; os vazios aparecem
no movimento lento (o sensor não tem contagem nova a cada 125 µs). O 1,6% do médio é o limite
superior de perda real (o método não separa perda de "sem dado").

**Cabo USB, polling 2000 Hz** (carregando, `pollrate.py`, 8 s): 87,1% dos intervalos em
500 µs ± 4 µs; 8,1% em pares 375/625 µs (um relatório escorrega um microframe e o seguinte
compensa; coerente com a ponte SPI→USB do RAWM); ~3,5% acima de 750 µs; p99 1,38 ms.

**Meta para o mouse-54h:** 0% de microframe pulado em movimento rápido, intervalos na grade de
125 µs (±2 µs), p99 ≤ 500 µs. Medir igual:
`sudo python3 pollrate.py /dev/input/eventN -t 8` e `sudo python3 tools/medir_8k.py /dev/input/eventN`.

## Estado
Compila para a nRF54H20 DK (as duas imagens e a tabela de periféricos). **Nunca rodou em
hardware** (a DK ainda não chegou). O driver do PAW3950 é só estrutura: registradores e
sequência de inicialização dependem do datasheet da PixArt.

USB VID/PID: 1209:0001 (PID de teste do pid.codes): pedir um PID antes de distribuir.
Licença proposta: Apache-2.0 (a mesma do Zephyr).
