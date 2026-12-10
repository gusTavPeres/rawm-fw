# Changelog

Formato: marcos versionados; cada tag compila. Clean-room (RE do RAWM LEVIATHAN V4).

## v0.1.0 — core + enlace + sensor
- Core compartilhado `common/`: modelo/ABI (`rawm.h`), protocolo (CRC-16/CCITT-FALSE,
  framing), config central sobre NVS, enlace ESB (2 Mbit, payload 32, addr 16 B, auto-ack),
  driver PAW3950 (power-up/init/CPI/motion/LOD confirmados por RE).
- Nós `mouse-54l` (PTX) e `dongle-54l` (PRX) compilando em `nrf54l15dk/nrf54l15/cpuapp`.

## Planejado
- v0.2 pareamento ESB · v0.3 protocolo de config + save · v0.4 perfis de energia ·
  v0.5 calibração/LOD · v0.6 macros · v0.7 RGB · v0.8 BLE · v0.9 USB (H20 nativo + ponte 54L) ·
  nós H20 integrados ao core · v1.0 tri-mode completo.
