![stingBEE](stingBEE-banner.png)

![Platform](https://img.shields.io/badge/platform-ESP32--C5-FFB300?style=flat-square&logo=espressif&logoColor=black)
![Device](https://img.shields.io/badge/device-T--Dongle%20C5-FFB300?style=flat-square&logoColor=black)
![License](https://img.shields.io/badge/license-MIT-FFB300?style=flat-square)
![Version](https://img.shields.io/badge/version-1.0.0-FFB300?style=flat-square)
![By](https://img.shields.io/badge/by-CK42X-000000?style=flat-square&labelColor=FFB300)

---

## What stingBEE Does

Plug into a target machine. It enumerates as a USB keyboard. Your script runs.

The T-Dongle C5 shows everything on its 0.96" display the whole time: script name, live progress bar, current state. The WebUI at `192.168.4.1` mirrors everything -- upload scripts, trigger runs, watch progress, pause at `INPUT` prompts, cancel mid-execution.

**Why stingBEE over Flipper Zero:**

Flipper uses a limited DuckyScript subset with an artificial cap on simultaneous key combos. Scripts written with `CTRL SHIFT ALT F4` or similar multi-modifier shortcuts fail silently or get truncated. stingBEE has no firmware-imposed combo limit. If the HID protocol supports it, stingBEE sends it.

---

## Hardware

| Spec | Value |
|------|-------|
| MCU | ESP32-C5HR8 (RISC-V 240MHz) |
| Wireless | WiFi 6 (2.4 + 5GHz), BT 5.0 LE |
| Display | ST7735 0.96" IPS, 80x160, 65K colors |
| Flash | 16MB |
| PSRAM | 8MB |
| USB | Native HID keyboard (GPIO13/14) |
| Storage | LittleFS internal + microSD (optional) |

---

## Features

- **Full Rubber Ducky syntax** -- 138 keys, all modifiers, F1-F24, numpad, arrows, nav keys
- **Unlimited key combos** -- `CTRL ALT SHIFT GUI F12` works. No Flipper ceiling.
- **`INPUT` command** -- pauses mid-execution, waits for button press or WebUI Continue
- **Live progress bar** -- updates per line executed, shows exact completion percentage
- **Cancel via long press** -- stops execution instantly, releases all keys, yellow display state
- **WebUI** -- upload `.txt` scripts over WiFi, run, monitor, pause, cancel, delete
- **SD card support** -- scripts on microSD load first; falls back to internal flash
- **Persistent storage** -- scripts survive power cycles in LittleFS

---

## Setup

### Requirements

- Arduino IDE 2.x
- arduino-esp32 board package **v3.3.0+**
  ```
  https://espressif.github.io/arduino-esp32/package_esp32_index.json
  ```
  Board: **ESP32C5 Dev Module**
- Libraries (Library Manager):
  - TFT_eSPI (Bodmer)
  - ESPAsyncWebServer
  - AsyncTCP

### Board Settings

| Setting | Value |
|---------|-------|
| USB CDC On Boot | Enabled |
| USB Mode | USB-OTG (TinyUSB) |
| Flash Size | 16MB |

### Flash

1. Clone this repo
2. Copy `User_Setup.h` into your TFT_eSPI library folder (overwrite existing)
3. Open `stingBEE.ino` in Arduino IDE
4. Select board + COM port, upload

### Upload Scripts

1. Connect to WiFi AP: **stingBEE** / `ck42x2600`
2. Open `http://192.168.4.1`
3. Upload `.txt` payload files via the WebUI

---

## Script Syntax

```
REM comment line (also //)

STRING text to type
STRINGLN text then ENTER

DELAY 500            pause (milliseconds)
DEFAULTDELAY 100     inter-command delay
DEFAULT_DELAY 100    alias
REPEAT 3             repeat previous command

GUI r                single key or chord
CTRL ALT DEL         simultaneous -- no combo limit
CTRL SHIFT ESC
F1 through F24

INPUT                pause, wait for button or WebUI Continue
INPUT Plug in drive, then continue.   pause with message on display
```

---

## Display States

| State | Color | Meaning |
|-------|-------|---------|
| READY | Teal | Idle, menu navigation |
| RUNNING | Cyan | Script executing |
| PAUSED | Yellow | INPUT reached |
| CANCELLED | Yellow | Cancelled by long press |
| DONE | Green | Completed |
| ERROR | Red | File or parse failure |

---

## Button Controls

| Action | Context | Result |
|--------|---------|--------|
| Short press | Idle / Done / Cancelled | Next script in menu |
| Long press | Idle | Execute selected script |
| Short press | Paused | Resume from INPUT |
| Long press | Running / Paused | Cancel script |

---

## SD Card

Create a `/scripts` folder on a FAT32-formatted microSD card and drop `.txt` scripts there. stingBEE reads SD first on every boot. WebUI shows a green **SD** badge when a card is detected. Uploading via WebUI always writes to internal flash -- swap the card to update SD scripts.

---

## CK42X Firmware Family

| Product | Device | Description |
|---------|--------|-------------|
| [nyanBEE](https://ck42x.com/nyanbee) | nyanBOX ESP32 | 50 source files, 27K+ lines, three radios |
| [houndBEE](https://ck42x.com/houndbee) | HaleHound CYD | BLE scanner, community release |
| **stingBEE** | LilyGO T-Dongle C5 | Keystroke injection, full Ducky syntax |

**ck42x.com** -- where code meets field work.

---

*For authorized penetration testing, security research, and education only.*
