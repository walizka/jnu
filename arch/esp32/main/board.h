/* Board definitions for the ESP32 port. The target picks the board:
 *   esp32   -> M5StickC Plus2
 *   esp32s3 -> LilyGO T-Embed CC1101 */
#pragma once
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32S3
#define BOARD_NAME   "LilyGO T-Embed CC1101"
#define PIN_HOLD     15      /* BOARD_PWR_EN: powers the screen and peripherals */
#define PIN_BTN_A    6       /* side button -> neofetch in the shell */
#define PIN_BTN_B    -1
#define PIN_ENC_A    4       /* rotary knob: turn = Up/Down, press = Enter */
#define PIN_ENC_B    5
#define PIN_ENC_KEY  0
#define BTN_PULLUP   1
/* ST7789, 320x170 landscape */
#define PIN_MOSI 9
#define PIN_SCLK 11
#define PIN_CS   41
#define PIN_DC   16
#define PIN_RST  -1
#define PIN_BL   21
#define LCD_W   320
#define LCD_H   170
#define GAP_X     0
#define GAP_Y    35
#define MIRROR_X  false
#define MIRROR_Y  true
#else
#define BOARD_NAME   "M5StickC Plus2"
#define PIN_HOLD     4       /* keeps battery power on */
#define PIN_BTN_A    37      /* front button -> neofetch */
#define PIN_BTN_B    39      /* side button -> clear */
#define PIN_ENC_A    -1
#define PIN_ENC_B    -1
#define PIN_ENC_KEY  -1
#define BTN_PULLUP   0       /* external pull-ups; 37/39 are input-only */
/* ST7789, 240x135 landscape */
#define PIN_MOSI 15
#define PIN_SCLK 13
#define PIN_CS    5
#define PIN_DC   14
#define PIN_RST  12
#define PIN_BL   27
#define LCD_W   240
#define LCD_H   135
#define GAP_X    40
#define GAP_Y    53
#define MIRROR_X  false
#define MIRROR_Y  true
#endif
