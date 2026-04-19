#pragma once
#include <Arduino.h>

namespace WebUI {
  void begin();
  void handle();
  void pushStatus();
  void setSDStatus(bool present);
}
