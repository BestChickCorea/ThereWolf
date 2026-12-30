/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf: the app's half of the contract with fm1-base (base/include/plat.h). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "THEREWOLF"
#ifndef APP_VERSION
#define APP_VERSION "0.12.0"
#endif
#define TW_BUILD 39                      /* counts the builds of one version handed out for trying: GLO shows it, "0.3.0 (9)" */
#define TW_STR_(x) #x
#define TW_STR(x) TW_STR_(x)
#define TW_SHOWN APP_VERSION " (" TW_STR(TW_BUILD) ")"
#define APP_SPLASH_RGB RGB(150, 190, 255)
#define APP_BLOCK 256u

/* the sensing hooks: tools/patches */
#define APP_KEY_SENSE                    /* the scan's converter runs: the key row as an antenna needs it */
void app_key_sample(uint32_t key, uint32_t v, uint32_t ticks, int driven);
int app_key_drive(uint32_t key);
void app_key_probe(uint32_t key, uint32_t v, uint32_t pressed);
int app_key_led_ok(uint32_t key);
#define APP_FIELD
void app_field_sample(uint32_t v, uint32_t col, int tx);   /* the scan's interrupt, 11 a round, 303 rounds a second */
void plat_field(int mode);
#define APP_BLE_SIGNAL
void app_ble_signal(uint32_t w2, uint32_t w1, uint32_t ch);   /* the radio's interrupt, each good packet */

#define APP_BLE_FAST
#define APP_TICK_FAST                    /* CLOCK OUT's ticks leave on time */
void app_tick_fast(void);
#define APP_SYSEX                        /* MINI's readings to a computer: docs/PROTOCOL.md */
void plat_ble_want_fast(int slower);     /* the phone's link: asks for 7.5..11.25 ms, or 11.25..15 */

enum { OBJ_SET, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#ifdef PLAT_HOST
#define APP_HOST_MS
void app_host_ms(void);
void app_host_key(uint32_t k, uint32_t vel, uint32_t press);
void app_host_tick(void);
#endif
