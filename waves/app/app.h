/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: the app's half of the contract with fm1-base (its template's app.h, MPL-2.0, by Charles Vestal) */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "RAINBOW WAVES"
#define APP_SPLASH_RGB RGB(150, 88, 226)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 56u)       /* the screen in strips of 56 rows */
#define APP_TOUCH                        /* velocity from the keys (lib/touch.h) */

/* the store: the settings and the panel calibration (the platform's), and their flash offsets */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}
#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "settings"}}
int app_file_busy(void);
void app_file_changed(uint32_t obj);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
