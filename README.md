![stingBEE](stingBEE-banner.png)

![Platform](https://img.shields.io/badge/platform-ESP32--C5-FFB300?style=flat-square&logo=espressif&logoColor=black)
![Device](https://img.shields.io/badge/device-T--Dongle%20C5-FFB300?style=flat-square&logoColor=black)
![License](https://img.shields.io/badge/license-MIT-FFB300?style=flat-square)
![Version](https://img.shields.io/badge/version-1.0.0-FFB300?style=flat-square)
![By](https://img.shields.io/badge/by-CK42X-000000?style=flat-square&labelColor=FFB300)

---

BadUSB firmware for the LilyGO T-Dongle C5. Full Rubber Ducky syntax, live display, WebUI. Built because most of the community couldn't get the display working on this chip and everything else was either broken, limited, or locked behind a Flipper.

Plug it in. It's a keyboard. Your script runs.

---

## Why not Flipper

Flipper caps simultaneous key combos. `CTRL SHIFT ALT F4` and anything like it either fails silently or gets truncated depending on firmware version. stingBEE has no limit. If the HID spec supports the combo, it sends it.

The T-Dongle C5 also has a 0.96" display that nobody had working right. stingBEE runs it: shows script name, live progress bar, and current state the whole time. WebUI at `192.168.4.1` mirrors everything and lets you upload scripts, run them, pause at `INPUT` prompts, or cancel from your phone.

---

## Hardware

| | |
|---|---|
| MCU | ESP32-C5HR8, RISC-V 240MHz |
| Wireless | WiFi 6 (2.4 + 5GHz), BT 5.0 LE |
| Display | ST7735 0.96" IPS, 80x160 |
| Flash | 16MB |
| USB | Native HID (GPIO13/14) |
| Storage | LittleFS + microSD (optional) |

---

## Features

- 138-key support, all modifiers, F1-F24, numpad, arrows
- No combo ceiling — `CTRL ALT SHIFT GUI F12` works
- `INPUT` command pauses mid-script, waits for button or WebUI continue
- Live progress bar per line executed
- Long press cancels instantly, releases all keys
- WebUI: upload, run, monitor, pause, cancel, delete
- SD card loads first, falls back to internal flash
- Scripts persist across reboots

---

## Setup

**Requirements:**
- Arduino IDE 2.x
- arduino-esp32 board package v3.3.0+
  ```
  https://espressif.github.io/arduino-esp32/package_esp32_index.json
  ```
  Board: `ESP32C5 Dev Module`
- Libraries: TFT_eSPI (Bodmer), ESPAsyncWebServer, AsyncTCP

**Board settings:**

| | |
|---|---|
| USB CDC On Boot | Enabled |
| USB Mode | USB-OTG (TinyUSB) |
| Flash Size | 16MB |

**Flash:**
1. Clone the repo
2. Copy `User_Setup.h` into your TFT_eSPI library folder (overwrite existing — this is required)
3. Open `stingBEE.ino`, select your board and COM port, upload

**Load scripts:**
1. Connect to WiFi AP `stingBEE` / `CHANGE_ME` (set your own AP password in `config.h` before flashing)
2. Go to `http://192.168.4.1`
3. Upload `.txt` payload files

---

## Script Syntax

```
REM this is a comment
// also a comment

STRING types this text
STRINGLN types this text then hits enter

DELAY 500
DEFAULTDELAY 100
REPEAT 3

GUI r
CTRL ALT DEL
CTRL SHIFT ESC
F1
F12

INPUT
INPUT Insert the drive, then continue.
```

---

## Display States

| State | Color |
|-------|-------|
| READY | Teal |
| RUNNING | Cyan |
| PAUSED | Yellow |
| CANCELLED | Yellow |
| DONE | Green |
| ERROR | Red |

---

## Button

| Press | When | Does |
|-------|------|------|
| Short | Idle / Done / Error | Next script |
| Long | Idle | Run selected script |
| Short | Paused | Resume |
| Long | Running / Paused | Cancel |

---

## SD Card

Format microSD as FAT32, create a `/scripts` folder, drop `.txt` files in. stingBEE reads SD first on boot. WebUI shows a green SD badge when a card is detected. Uploading via WebUI writes to internal flash only — to update SD scripts, swap the card.

---

## CK42X

| | | |
|---|---|---|
| [nyanBEE](https://ck42x.com/nyanbee) | nyanBOX ESP32 | flagship, 27K+ lines, three radios |
| [houndBEE](https://ck42x.com/houndbee) | HaleHound CYD | BLE scanner, community build |
| stingBEE | T-Dongle C5 | this |

[ck42x.com](https://ck42x.com)

---

*For authorized penetration testing, security research, and education only.*
