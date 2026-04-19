#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "executor.h"

namespace Display {
  void begin();
  void drawMenu(const String scripts[], int count, int selected, int scrollOffset);
  void drawRunning(const String& scriptName, int pct);
  void drawPaused(const String& scriptName, int pct, const String& prompt);
  void drawCancelled(const String& scriptName, int pct);
  void drawDone(const String& scriptName);
  void drawError(const String& scriptName, const String& msg);
}
