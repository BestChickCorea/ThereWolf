/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf, the measuring build: the app's half of the contract with fm1-base (base/include/plat.h). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "THEREWOLF"
#ifndef APP_VERSION
#define APP_VERSION "0.0.2-dev"
#endif
#define APP_SPLASH_RGB RGB(150, 190, 255)
#define APP_BLOCK 256u
#define APP_BATTERY_RAW
#define APP_SYSEX                        /* the readings to the computer, its commands back (protocol: docs/PROTOCOL.md) */

/* the sensing hooks: tools/patches */
#define APP_KEY_SENSE                    /* the scan's converter runs (its third phase has the antenna's slot) */
void app_key_sample(uint32_t key, uint32_t v, uint32_t ticks, int driven);
int app_key_drive(uint32_t key);
void app_key_probe(uint32_t key, uint32_t v, uint32_t pressed);
int app_key_led_ok(uint32_t key);
#define APP_FIELD
void app_field_sample(uint32_t v, uint32_t col, int tx);   /* the scan's interrupt, 11 a round, 303 rounds a second */
void plat_field(int mode);
#define APP_BLE_SIGNAL
void app_ble_signal(uint32_t w2, uint32_t w1, uint32_t ch);   /* the radio's interrupt, each good packet */
#define APP_WIFI_LISTEN
void app_wifi_beacon(const uint8_t *bssid, int rssi, uint32_t ms);   /* main loop, each beacon heard */
void plat_wifi_listen(int ch);

enum { OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };   /* nothing of ours is saved in this build */
#define APP_STORE_MAP {0xDC000u, 0xDE000u}
#define APP_WIFI_STORE                   /* the Wi-Fi record in RAM only: choosing ROOM must not write the flash */
uint8_t *app_wifi_store(void);
void app_wifi_store_dirty(void);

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
