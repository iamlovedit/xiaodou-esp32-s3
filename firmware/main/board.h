#pragma once
// ESP32-S3-DevKitC-1 v1.1. All numbers are GPIO numbers, not header positions.
#define PIN_MIC_WS       4
#define PIN_MIC_BCLK     5
#define PIN_MIC_SD       6
#define PIN_SPK_DATA     7
#define PIN_SPK_BCLK    15
#define PIN_SPK_LRCK    16
#define PIN_TALK        17
#define PIN_FOCUS        8
#define PIN_LCD_BL       9  // Logic input only. Set to -1 for an always-on backlight.
#define PIN_LCD_CS      10
#define PIN_LCD_MOSI    11
#define PIN_LCD_CLK     12
#define PIN_LCD_DC      13
#define PIN_LCD_RESET   14
#define LCD_BL_ACTIVE    1
#define LCD_BGR          0
#define LCD_INVERT       1
#define LCD_X_OFFSET     0
#define LCD_Y_OFFSET     0
#define LCD_MIRROR_X     0
#define LCD_MIRROR_Y     0
#define LCD_CLOCK_HZ     26000000
#define MIC_SLOT         0  // INMP441 L/R to GND selects left.
#define MIC_GAIN        12  // Linear gain on 24-bit samples.
#define VOICE_PERCENT   38  // Digital gain after decoding. Start quietly.
