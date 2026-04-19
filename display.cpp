#include "display.h"

static TFT_eSPI tft = TFT_eSPI();

#define Y_TITLE    0
#define Y_STATUS  18
#define Y_SCRIPT  36
#define Y_BAR     54
#define Y_MSG     76
#define Y_MENU    36
#define ROW_H     18
#define VISIBLE_ROWS 5

// Guards against full redraws when only progress changed
static ExecState sLastState = ExecState::IDLE;
static int       sLastPct   = -1;

static String truncate(const String& s, int maxLen) {
  if ((int)s.length() <= maxLen) return s;
  return s.substring(0, maxLen - 1) + ".";
}

static void drawHeader(const char* statusText, uint16_t statusColor) {
  tft.fillRect(0, Y_TITLE, 80, 17, DISPLAY_HDR_BG);
  tft.setTextColor(TFT_WHITE, DISPLAY_HDR_BG);
  tft.setTextSize(1);
  tft.setCursor(2, Y_TITLE + 3);
  tft.print("stingBEE by CK42X");
  tft.fillRect(0, Y_STATUS, 80, 17, statusColor);
  tft.setTextColor(TFT_BLACK, statusColor);
  tft.setCursor(2, Y_STATUS + 4);
  tft.print(statusText);
}

static void drawProgressBar(int pct, uint16_t fillColor) {
  char buf[6];
  int barW = 76;
  int filled = (barW * pct) / 100;
  tft.drawRect(2, Y_BAR, barW, 14, TFT_WHITE);
  tft.fillRect(3, Y_BAR + 1, filled - 1, 12, fillColor);
  tft.fillRect(3 + filled, Y_BAR + 1, barW - filled - 2, 12, DISPLAY_BG);
  snprintf(buf, sizeof(buf), "%3d%%", pct);
  tft.setTextColor(TFT_WHITE, DISPLAY_BG);
  tft.setCursor(60, Y_BAR + 3);
  tft.print(buf);
}

void Display::begin() {
  pinMode(PIN_BL, OUTPUT);
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(DISPLAY_BG);
  digitalWrite(PIN_BL, HIGH);
}

void Display::drawMenu(const String scripts[], int count, int selected, int scrollOffset) {
  tft.fillScreen(DISPLAY_BG);
  drawHeader("READY", DISPLAY_READY);
  sLastState = ExecState::IDLE;
  sLastPct   = -1;

  if (count == 0) {
    tft.setTextColor(TFT_DARKGREY, DISPLAY_BG);
    tft.setCursor(4, Y_MENU + 10); tft.print("No scripts");
    tft.setCursor(4, Y_MENU + 24); tft.print("Upload via WebUI");
    return;
  }

  for (int i = 0; i < VISIBLE_ROWS; i++) {
    int idx = scrollOffset + i;
    if (idx >= count) break;
    int y = Y_MENU + i * ROW_H;
    bool sel = (idx == selected);
    if (sel) {
      tft.fillRoundRect(1, y, 78, ROW_H - 2, 3, DISPLAY_SEL);
      tft.setTextColor(TFT_YELLOW, DISPLAY_SEL);
    } else {
      tft.setTextColor(TFT_WHITE, DISPLAY_BG);
    }
    tft.setCursor(4, y + 4);
    tft.print(truncate(scripts[idx], 13));
  }
  if (scrollOffset > 0) {
    tft.setTextColor(TFT_DARKGREY, DISPLAY_BG);
    tft.setCursor(72, Y_MENU); tft.print("^");
  }
  if (scrollOffset + VISIBLE_ROWS < count) {
    tft.setTextColor(TFT_DARKGREY, DISPLAY_BG);
    tft.setCursor(72, Y_MENU + (VISIBLE_ROWS - 1) * ROW_H); tft.print("v");
  }
}

static void drawExecBase(const String& scriptName, int pct,
                         const char* status, uint16_t statusColor,
                         ExecState state) {
  bool stateChanged = (state != sLastState);
  bool pctChanged   = (pct   != sLastPct);
  if (!stateChanged && !pctChanged) return;

  if (stateChanged) {
    // Full redraw only when state changes — avoids full fillScreen on every progress tick
    tft.fillScreen(DISPLAY_BG);
    drawHeader(status, statusColor);
    tft.setTextColor(TFT_WHITE, DISPLAY_BG);
    tft.setCursor(2, Y_SCRIPT + 3);
    tft.print(truncate(scriptName, 13));
    sLastState = state;
  }

  if (stateChanged || pctChanged) {
    drawProgressBar(pct, DISPLAY_BAR);
    sLastPct = pct;
  }
}

void Display::drawRunning(const String& scriptName, int pct) {
  drawExecBase(scriptName, pct, "RUNNING", DISPLAY_RUN, ExecState::RUNNING);
}

void Display::drawPaused(const String& scriptName, int pct, const String& prompt) {
  drawExecBase(scriptName, pct, "PAUSED", DISPLAY_HL, ExecState::PAUSED);
  // Prompt area: only redraw if state just changed
  if (sLastState == ExecState::PAUSED) return; // already drawn
  tft.setTextColor(DISPLAY_HL, DISPLAY_BG);
  // Print up to 2 lines of prompt without heap allocation
  const char* p = prompt.length() ? prompt.c_str() : "Press btn to continue";
  tft.setCursor(2, Y_MSG);
  for (int row = 0; row < 2 && *p; row++) {
    tft.setCursor(2, Y_MSG + row * 12);
    for (int col = 0; col < 13 && *p; col++, p++) tft.print(*p);
  }
}

void Display::drawCancelled(const String& scriptName, int pct) {
  drawExecBase(scriptName, pct, "CANCELLED", DISPLAY_HL, ExecState::CANCELLED);
  if (sLastState != ExecState::CANCELLED) {
    tft.setTextColor(DISPLAY_HL, DISPLAY_BG);
    tft.setCursor(2, Y_MSG);
    tft.print("Script cancelled");
  }
}

void Display::drawDone(const String& scriptName) {
  drawExecBase(scriptName, 100, "DONE", DISPLAY_OK, ExecState::DONE);
}

void Display::drawError(const String& scriptName, const String& msg) {
  drawExecBase(scriptName, 0, "ERROR", DISPLAY_ERR, ExecState::ERROR_STATE);
  if (sLastState != ExecState::ERROR_STATE) {
    tft.setTextColor(DISPLAY_ERR, DISPLAY_BG);
    tft.setCursor(2, Y_MSG);
    tft.print(truncate(msg, 26));
  }
}
