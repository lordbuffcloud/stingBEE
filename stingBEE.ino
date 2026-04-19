/*
 * stingBEE — CK42X Keystroke Injection Firmware for LilyGO T-Dongle C5
 * ck42x.com/stingbee | github.com/lordbuffcloud/stingBEE
 * Board: ESP32C5 Dev Module (arduino-esp32 v3.3.0+)
 * Tools > USB CDC On Boot: Enabled
 * Tools > USB Mode: USB-OTG (TinyUSB)
 *
 * Libraries: TFT_eSPI (Bodmer), ESPAsyncWebServer, AsyncTCP
 * Copy User_Setup.h from this project into your TFT_eSPI library folder.
 */

#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "storage.h"
#include "executor.h"
#include "webui.h"

static String    scripts[MAX_SCRIPTS];
static int       scriptCount  = 0;
static int       menuSelected = 0;
static int       menuScroll   = 0;
static ExecState lastState    = ExecState::IDLE;
static int       lastPct      = -1;

// Non-blocking 3-second return-to-menu after terminal states
static uint32_t returnToMenuAt = 0;

static bool   btnWasLow     = false;
static uint32_t btnPressStart = 0;
static bool   btnLongFired  = false;

static void refreshScriptList() {
  scriptCount   = Storage::listScripts(scripts, MAX_SCRIPTS);
  menuSelected  = min(menuSelected, max(0, scriptCount - 1));
  menuScroll    = 0;
}

static void handleButtonEvents() {
  bool btnLow = (digitalRead(PIN_BTN) == LOW);

  if (btnLow && !btnWasLow) {
    btnPressStart = millis();
    btnLongFired  = false;
    btnWasLow     = true;
  }

  if (btnLow && btnWasLow && !btnLongFired) {
    if (millis() - btnPressStart >= BTN_LONG_MIN_MS) {
      btnLongFired = true;
      ExecState st = Executor::getStatus().state;
      if (st == ExecState::IDLE || st == ExecState::DONE
          || st == ExecState::CANCELLED || st == ExecState::ERROR_STATE) {
        if (scriptCount > 0)
          Executor::startScript(Storage::scriptPath(scripts[menuSelected]));
      } else {
        Executor::cancel();
      }
    }
  }

  if (!btnLow && btnWasLow) {
    uint32_t held = millis() - btnPressStart;
    btnWasLow = false;
    if (btnLongFired) return;

    if (held >= BTN_DEBOUNCE_MS && held < BTN_SHORT_MAX_MS) {
      ExecState st = Executor::getStatus().state;
      if (st == ExecState::PAUSED) {
        Executor::resume();
      } else if (st == ExecState::IDLE || st == ExecState::DONE
                 || st == ExecState::CANCELLED || st == ExecState::ERROR_STATE) {
        menuSelected = (menuSelected + 1) % max(1, scriptCount);
        if (menuSelected >= menuScroll + 5) menuScroll = menuSelected - 4;
        if (menuSelected < menuScroll)      menuScroll = menuSelected;
        Display::drawMenu(scripts, scriptCount, menuSelected, menuScroll);
      }
    }
  }
}

static void updateDisplay() {
  ExecStatus s = Executor::getStatus();
  bool stateChanged = (s.state != lastState);
  bool pctChanged   = (s.progressPct != lastPct);
  if (!stateChanged && !pctChanged) return;

  lastState = s.state;
  lastPct   = s.progressPct;

  switch (s.state) {
    case ExecState::IDLE:       Display::drawMenu(scripts, scriptCount, menuSelected, menuScroll); break;
    case ExecState::RUNNING:    Display::drawRunning(s.scriptName, s.progressPct); break;
    case ExecState::PAUSED:     Display::drawPaused(s.scriptName, s.progressPct, s.pausePrompt); break;
    case ExecState::CANCELLED:  Display::drawCancelled(s.scriptName, s.progressPct); break;
    case ExecState::DONE:       Display::drawDone(s.scriptName); break;
    case ExecState::ERROR_STATE:Display::drawError(s.scriptName, s.errorMsg); break;
  }

  WebUI::pushStatus();

  // Schedule non-blocking return to menu after terminal states
  if (stateChanged && (s.state == ExecState::DONE
      || s.state == ExecState::CANCELLED || s.state == ExecState::ERROR_STATE)) {
    returnToMenuAt = millis() + 3000;
  }
}

void setup() {
  Executor::begin(); // inits mutex + USB HID, must be first
  delay(500);        // allow USB enumeration

  Display::begin();
  Storage::begin();
  refreshScriptList();
  Display::drawMenu(scripts, scriptCount, menuSelected, menuScroll);

  WebUI::begin();
  WebUI::setSDStatus(Storage::hasSD()); // let WebUI know if SD is present
  pinMode(PIN_BTN, INPUT_PULLUP);
}

void loop() {
  handleButtonEvents();
  updateDisplay();
  WebUI::handle();

  // Non-blocking return to menu after DONE/CANCELLED/ERROR
  if (returnToMenuAt && millis() >= returnToMenuAt) {
    returnToMenuAt = 0;
    refreshScriptList();
    Display::drawMenu(scripts, scriptCount, menuSelected, menuScroll);
    lastState = ExecState::IDLE;
    lastPct   = -1;
  }

  delay(10);
}
