#pragma once

// === GPIO ===
#define PIN_BTN      28
#define PIN_BL        0
#define PIN_USB_DM   13
#define PIN_USB_DP   14

// === Button timing ===
#define BTN_SHORT_MAX_MS  400
#define BTN_LONG_MIN_MS   800
#define BTN_DEBOUNCE_MS    30

// === WiFi AP ===
// EXAMPLE values only. Change these before flashing any real device.
#define WIFI_AP_SSID  "stingBEE"
#define WIFI_AP_PASS  "CHANGE_ME"

// === Display colors (RGB565) ===
#define DISPLAY_BG      0x0000   // Black
#define DISPLAY_FG      0xFFFF   // White
#define DISPLAY_HDR_BG  0x1082   // Dark grey — header row background
#define DISPLAY_SEL     0x4208   // Selected menu item background
#define DISPLAY_READY   0x04FF   // Teal — ready/idle status badge
#define DISPLAY_HL      0xFFE0   // Yellow — paused / cancelled
#define DISPLAY_OK      0x07E0   // Green — done
#define DISPLAY_ERR     0xF800   // Red — error
#define DISPLAY_RUN     0x07FF   // Cyan — running
#define DISPLAY_BAR     0x03EF   // Progress bar fill

// === Storage ===
#define PIN_SD_CS    23   // SD card chip select (shares SPI bus with LCD)
#define SCRIPTS_DIR  "/scripts"
#define MAX_SCRIPTS   32
