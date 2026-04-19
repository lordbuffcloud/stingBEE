#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include "config.h"

namespace Storage {
  bool   begin();
  bool   hasSD();           // true if SD card was detected at boot
  int    listScripts(String out[], int maxLen);
  // Write always goes to LittleFS (WebUI upload target)
  bool   writeFile(const String& path, const uint8_t* data, size_t len);
  bool   deleteFile(const String& path);
  int    countExecutableLines(const String& path);
  // Open a script for reading — checks SD first, then LittleFS
  File   openScript(const String& path);
  // Full path from bare script filename
  String scriptPath(const String& name);
}
