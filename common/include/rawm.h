/*
 * RAWM firmware — modelo e protocolo COMPARTILHADOS por todos os nós
 * (mouse/dongle × nRF54L15/nRF54H20). Tudo que for compatível entre nós
 * vive aqui. Constantes confirmadas por engenharia reversa (../RELATORIO.md).
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef RAWM_H_
#define RAWM_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ---------- Enlace ESB (2.4 GHz) ---------- */
#define RAWM_RF_CHANNEL        80
#define RAWM_ESB_PAYLOAD_LEN   32
#define RAWM_ESB_ADDR_LEN      16      /* base0[4] | base1[4] | prefix[8] */
#define RAWM_PAIR_CHANNEL      2       /* canal de pareamento (um dos 2/40/80) */
#define ESB_ALIVE_TIMEOUT_MS   3000
/* Endereço de fábrica (substituído pelo pareamento a partir da v0.2). */
#define RAWM_ESB_DEFAULT_ADDR { 0xd1,0x85,0xd9,0x03, 0x5f,0xf5,0xe9,0xe4, \
				0xac,0xad,0xae,0xaf,0xb0,0xb1,0xb2,0xb3 }

/* ---------- Framing de app (host<->dongle<->mouse) ---------- */
#define PKT_TYPE_MASK          0xC0
#define PKT_SIZE_MASK          0x3F
#define PKT_TYPE_RAW_DATA      0x00
#define PKT_TYPE_BUFFER_SIZE   0x40
#define PKT_TYPE_EVENT_DATA    0x80
#define PKT_TYPE_EXTENDED      0xC0
#define ESB_CHANNEL_MOUSE      0x00
#define MAXIMUM_PACKET_SIZE    0x40

/* ---------- Ponte SPI Nordic<->chip USB (nós nRF54L) ---------- */
#define BRIDGE_FRAME_LEN       36
#define BRIDGE_OP_STATUS       0x07
#define BRIDGE_OP_DATA         0x08
#define BRIDGE_OP_IDLE         0xFF
#define BRIDGE_OP_ACK_FLAG     0x80    /* 0x87 = 0x07|flag */

/* ---------- Protocolo de config (confirmado) ---------- */
#define CMD_CONFIG             0x02
#define CMD_ACTION             0x03
#define CMD_QUERY              0x04
#define CMD_QUERY_RESULT       0x05
#define CONFIG_TYPE_LIGHT      0x02    /* RGB */
#define CONFIG_TYPE_MOUSE_PARAM 0x15   /* cpi/polling/lod/... */
#define CONFIG_TYPE_MACRO      0x20
#define CONFIG_TYPE_CRC        0x24
#define CONFIG_TYPE_SELECT_ESB_ADDR 0x30
#define CONFIG_TYPE_PAIR       0x31
#define NOTIFY_TYPE            0x0B
#define ACTION_SAVE_CONFIG     0x34
#define ACTION_CALIB_LOD       0x3E
#define ACTION_SET_POWER_MODE  0x45    /* previa (id interno) */
#define ACTION_ENTER_BLE       0x2B    /* ACTION_SWITCH_CONNECTION */
#define ACTION_ADD_DFU         0x2C    /* NUNCA em produção */

/* ---------- Modos de conexão (tri-mode) ---------- */
enum rawm_conn { RAWM_CONN_WIRED = 0, RAWM_CONN_2G4 = 1, RAWM_CONN_BLE = 2 };

/* ---------- Perfis de energia ---------- */
enum rawm_power { RAWM_PM_OFFICE = 0, RAWM_PM_LP = 1, RAWM_PM_HP = 2, RAWM_PM_GAMING = 3 };

/* ---------- RGB ---------- */
enum rawm_rgb_mode { RGB_OFF = 0, RGB_STATIC = 1, RGB_BREATHING = 2, RGB_RAINBOW = 3 };
struct rawm_rgb { uint8_t mode, r, g, b, brightness; };

/* ---------- Macros ---------- */
#define RAWM_MACRO_MAX_STEPS   32
#define RAWM_MACRO_SLOTS       4
struct rawm_macro_step { uint8_t keycode; uint8_t down; uint16_t delay_ms; };
struct rawm_macro { uint8_t n_steps; struct rawm_macro_step steps[RAWM_MACRO_MAX_STEPS]; };

/* ---------- Config persistida (compartilhada, uma chave NVS) ---------- */
struct rawm_config {
	uint16_t cpi;
	uint16_t cpi_levels[4];
	uint16_t polling_hz;
	uint8_t  lod;             /* 0/1/2 */
	uint8_t  power_mode;      /* enum rawm_power */
	uint16_t sleep_s;
	uint8_t  conn;            /* enum rawm_conn */
	struct rawm_rgb rgb;
	uint8_t  esb_addr[RAWM_ESB_ADDR_LEN];
	bool     paired;
	uint32_t serial;
	struct rawm_macro macros[RAWM_MACRO_SLOTS];
};

/* ---------- Relatório HID de mouse ---------- */
struct rawm_hid_report {
	uint8_t  buttons;
	int16_t  dx;
	int16_t  dy;
	int8_t   wheel;
} __packed;

#endif /* RAWM_H_ */
