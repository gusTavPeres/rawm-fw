# rawm-fw — firmware open-source de mouse tri-mode (nRF54L15 / nRF54H20)

Firmware **clean-room** para um mouse sem fio de alta taxa, derivado por engenharia
reversa do comportamento do **RAWM LEVIATHAN V4** (sem usar código nem binários do
fabricante). Um **core central único** (`common/`) é compartilhado por todos os nós;
cada nó só pluga backends de rádio/USB/HID.

## Nós (alvos)
| Nó | Chip | Papel | Build |
|----|------|-------|-------|
| `nodes/mouse-54l` | nRF54L15 | mouse, ESB PTX | `nrf54l15dk/nrf54l15/cpuapp` |
| `nodes/dongle-54l` | nRF54L15 | dongle, ESB PRX | `nrf54l15dk/nrf54l15/cpuapp` |
| `nodes/h20/mouse` (+`radio`) | nRF54H20 | mouse tri-mode (USB HS nativo, ESB no cpurad) | `nrf54h20dk/nrf54h20/cpuapp` (sysbuild) |
| `nodes/h20/dongle` | nRF54H20 | dongle | `nrf54h20dk/nrf54h20/cpuapp` (sysbuild) |

Estado honesto (real × preview × TODO): **ver [STATUS.md](STATUS.md)** e [CHANGELOG.md](CHANGELOG.md).

> No nRF54L o USB com fio depende de um chip-ponte (SPI); no nRF54H20 o USB HS é nativo
> e os 3 modos (wired / 2.4G / BLE) cabem num chip só.

## Core compartilhado (`common/`)
Protocolo + modelo de config (ABI única entre nós), enlace ESB (2 Mbit, payload 32,
endereço 16 B, auto-ack), driver PAW3950, pareamento, calibração/LOD, perfis de energia,
macros, RGB, BLE, ponte USB.

## Build / flash (DK — seguro)
```bash
source ~/ncs/ncs-env
west build -b nrf54l15dk/nrf54l15/cpuapp nodes/mouse-54l --pristine
nrfjprog -f NRF54L --program build/zephyr/zephyr.hex --chiperase --verify --reset
```

## Status dos recursos (ver CHANGELOG.md)
Protocolo de config, pareamento, calibração/LOD, perfis de energia, macros, RGB, BLE e
USB são entregues em marcos versionados. Cada tag `vX.Y.Z` é um estado que compila.

## Licença
Apache-2.0. Clean-room; nenhum artefato do fabricante é redistribuído.
