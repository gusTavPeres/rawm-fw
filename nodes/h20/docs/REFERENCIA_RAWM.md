# O que o RAWM LEVIATHAN V4 faz (referência medida)

Fonte: protocolo do configurador oficial, reconstruído e testado no hardware em 2026-12-09
(repositório `rawm-linux`, `PROTOCOLO.md`). Marcação: **[HW]** visto no hardware;
**[JS]** só no driver oficial; **[RE]** engenharia reversa do firmware (relatório privado em
`~/projetos/pessoal/rawm-re/RELATORIO.md`); **[inf]** inferência.

## Hardware
| Item | Valor | Nível |
|---|---|---|
| Sensor | PixArt PAW3950 | [HW] (informado pelo mouse) |
| MCU principal | **Nordic nRF54L15** (single-core, sem USB), nRF Connect SDK v3.0.2 / Zephyr; imagem MCUboot assinada (ECDSA-P256); config em Zephyr settings/NVS | [RE] confirmado no binário (`rawm-re/RELATORIO.md`) |
| Chip companheiro | "PANCHIP" = **controladora USB HS** (ponte SPI↔USB, fw próprio `G-1.0.0`), ligada ao nRF54L15 por **SPIM00 a 32 MHz** + GPIOs `atrst/atmode/atirq`; quadros fixos de 36 bytes | [RE] |
| Sensor no barramento | PAW3950 em **SPIM21 a 8 MHz**; LOD/DPI/ripple/ângulo são registradores do sensor | [RE] |
| 2.4G | **Nordic ESB** (RADIO+TIMER10+DPPIC10+EGU10), endereço de 16 bytes; o ritmo de 8 kHz no USB vem do SOF do chip USB | [RE] |
| USB do mouse | high-speed (480M), VID Nordic 1915:234a | [HW] |
| USB do receptor | high-speed (480M), 1915:2346, `bInterval 1` (125 µs) | [HW] |
| Receptor V2 (mais novo) | "NORDIC2" + "WCH" | [JS] sugere rádio Nordic + ponte USB HS WCH |
| Polling | 125…8000 Hz, no cabo e no 2.4G | [HW] |
| Perfis na memória | 4 | [HW] |

## Interface HID
- Mouse e receptor expõem, além de mouse/teclado/consumer, uma interface **vendor 0xFF00**
  (interface USB nº 2) com relatórios de 64 bytes IN/OUT, sem report ID. [HW]
- O receptor encaminha para o mouse com o prefixo `0xC0|canal` (mouse = canal ESB 0); no cabo o
  mesmo protocolo vai sem prefixo. O receptor tem controle de fluxo próprio (`0x40|n`, buffer de
  3072 bytes). [HW]
- Mensagens: `[cmd | len>>4 & 0xF0][len & 0xFF] corpo`, `len` de 12 bits; respostas começam
  com `FF FF FF FF`; CRC-16/CCITT-FALSE opcional, como envelope (`CONFIG 0x24`). [HW]
- **Consulta** (`CMD_QUERY` + hora do host) devolve um JSON com todo o estado e, em seguida,
  notificações com os endereços pareados e o **dump de todos os perfis** (cada config crua, ~0,5 s). [HW]
- Escrita: um pacote único `MOUSE_PARAM` regrava todos os parâmetros (DPI, níveis, cores, polling,
  LED, modo de energia, LOD, debounce por botão, motion sync, ângulo, snapping, ripple, potência TX,
  curva da bateria, perfis, vidro). Comandos à parte para sleep, canal RF, salto de canal, cor,
  LED do receptor, pareamento (endereço ESB de 16 bytes), canal de firmware, reboot e reset. [HW]

**Ideia para o seu projeto:** um JSON de estado + um pacote "regrava tudo" + dump de configs
facilita o configurador e a depuração. Ruim no RAWM: o pacote de parâmetros tem campos
opcionais que mudam o layout (DPI 16/32 bits), não tem versão e é fácil ficar inconsistente.

## Recursos de firmware a replicar
| Recurso | Como o RAWM expõe | Nível |
|---|---|---|
| DPI | 50–45000, passo 1 ("enhanced CPI") ou 50; X/Y separados (`x | y<<16`); até 8 níveis, cada um com cor de LED | [HW] |
| Debounce | 1 byte por botão: nibble baixo = pressionar, alto = soltar (ms, 0–10); padrão 8/8 | [HW] |
| LOD | 3 níveis | [HW] |
| Motion sync, angle snapping, ripple control, correção de ângulo (±30°), modo vidro | flags no MOUSE_PARAM; snapping e ripple travados no firmware "gaming" | [HW] |
| Modos de energia | Office (≤125 Hz), LP (≤1000 Hz), HP, Gaming+ | [HW]/[JS] |
| Rádio | canais fixos 2/40/80 MHz offset ou salto automático; "wireless turbo" (potência TX 8 vs 0); TX automático | [HW] |
| Sleep | 10–59 s ou 1–30 min | [HW] |
| Bateria | % + curva de 11 pontos de tensão (mV) configurável | [HW] |
| Botões | por botão (e por combinação de 2 = camada "R-Plus"): botão do mouse, tecla HID com 2 modificadores, mídia (consumer), roda (passos ±63), funções (DPI±, DPI enquanto pressionado, trocar perfil/receptor, mostrar bateria, comando no PC), turbo, macro | [HW] |
| Macros | até 200 ações [JS] (70 testadas), em pacotes de 56; 7 disparos (pressionar, soltar, repetir, longo, longo+repetir, soltar após longo, liga/desliga); ações: tecla, botão, mídia, mover (12 bits), posição absoluta, roda, com atraso e repetição | [HW] |
| Perfis | 4; bit "pode ser escolhido" + cor de LED; gravar ativa o perfil | [HW] |
| Pareamento | até 5 receptores (endereços ESB) e função para alternar | [HW] |

## Medidas para comparar com o seu
- `tools/pollrate.py` do rawm-linux: taxa real e jitter pelo evdev (cabo/2.4G).
- O que observar: taxa sustentada em 8 kHz, p99 do intervalo, relatórios atrasados, pausas.
