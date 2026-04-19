#pragma once
#include <Arduino.h>

enum class ExecState { IDLE, RUNNING, PAUSED, CANCELLED, DONE, ERROR_STATE };

struct ExecStatus {
  ExecState state = ExecState::IDLE;
  String    scriptName;
  int       progressPct = 0;
  String    pausePrompt;
  String    errorMsg;
};

namespace Executor {
  void begin();   // Call from setup() — inits mutex and USB HID
  void startScript(const String& path);
  void resume();
  void cancel();
  ExecStatus getStatus();
}
