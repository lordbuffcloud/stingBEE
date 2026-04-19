// TFT_eSPI configuration for LilyGO T-Dongle C5
// ST7735 0.96" IPS 80x160 (GREEN TAB 160x80 variant, BGR, inverted)
// CRITICAL: This is ST7735_GREENTAB160x80 — NOT BLACKTAB. Using BLACKTAB produces wrong colors.

#define ST7735_DRIVER
#define TFT_WIDTH  80
#define TFT_HEIGHT 160

// Official LilyGO T-Dongle C5 pin config
#define TFT_MOSI  2
#define TFT_SCLK  6
#define TFT_MISO  7
#define TFT_CS   10
#define TFT_DC    3
#define TFT_RST   1
#define TFT_BL    0

// Correct init for the 80x160 0.96" IPS panel on T-Dongle C5
// Offsets confirmed from LilyGO factory example (COLSTART=26, ROWSTART=1)
#define ST7735_GREENTAB160x80
#define TFT_OFFSET_X 26
#define TFT_OFFSET_Y  1

// Color inversion must be ON for this panel (ST7735_INVON in factory init sequence)
#define TFT_INVERSION_ON

// BGR element order (confirmed from factory: LCD_RGB_ELEMENT_ORDER_BGR)
#define TFT_RGB_ORDER TFT_BGR

#define SPI_FREQUENCY      27000000
#define SPI_READ_FREQUENCY  6000000

#define LOAD_GLCD
#define LOAD_FONT2
#define SMOOTH_FONT
