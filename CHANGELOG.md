# Changelog

Marcos versionados; **cada tag compila**. Clean-room (engenharia reversa do RAWM
LEVIATHAN V4; nenhum binário/código do fabricante é redistribuído).

## v1.0.0 — preview tri-mode multi-nó (core único)
Consolidação: 4 nós (mouse/dongle × nRF54L15/nRF54H20) sobre um **core compartilhado**,
todos compilando. Recursos "perdidos no dia 1" implementados como preview funcional.
Ver `STATUS.md` para o que é real × preview × TODO.

## v0.10.0 — H20 usa o core completo
Mouse H20 (cpuapp) usa o core compartilhado inteiro (config/protocolo/energia/RGB/macros)
+ NVS; `rawm_config` ficou portável (persistência opcional via `CONFIG_SETTINGS`).

## v0.9.0 — nós H20 no repo
mouse+dongle+radio do nRF54H20 (USB HS nativo, ESB no cpurad via IPC) trazidos ao repo
unificado; driver do sensor PAW3950 passa a ser o **compartilhado** (`common/`).

## v0.8.0 — ponte USB (nós 54L)
Ponte SPI Nordic↔chip USB (quadros de 36 B, opcodes 0x07/0x08/0xFF/0x87); o dongle 54L
encaminha os relatórios do ESB para a ponte.

## v0.7.0 — modo BLE
HID-over-GATT (preview): advertising de mouse HID. Build-gated (`overlay-ble.conf`:
ESB off, BT on). `esb_link` condicionado a `CONFIG_ESB` para o modo BLE-only.

## v0.6.0 — RGB
Estado + efeitos (static/breathing/rainbow). Backend PWM no mouse real / LED no DK.

## v0.5.0 — macros
Gravar/reproduzir sequências de teclas; persistidas na config.

## v0.4.0 — perfis de energia
Tabela Office/LP/HP/Gaming; cadência de report do mouse segue o modo (até 8 kHz).

## v0.3.0 — protocolo de config
Dispatcher CMD_CONFIG/ACTION/QUERY, CRC-16/CCITT-FALSE, framing; CPI/polling/LOD, save,
calibração.

## v0.2.0 — pareamento ESB
Gera/troca/salva o `esb_addr` de 16 B (recupera o que o mass-erase apagaria).

## v0.1.0 — core + enlace + sensor
Core compartilhado (`common/`): modelo/ABI, protocolo, config/NVS, enlace ESB (2 Mbit,
payload 32, addr 16 B, auto-ack), driver PAW3950 (sequência confirmada por RE). Nós 54L
compilando.
