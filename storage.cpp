#include "storage.h"
#include "parser.h"
#include <SD.h>

static bool gHasSD = false;

bool Storage::begin() {
  // SD shares the SPI bus already initialized by TFT_eSPI — just provide the CS pin.
  // begin() is non-destructive if no card is present.
  gHasSD = SD.begin(PIN_SD_CS);
  if (gHasSD && !SD.exists(SCRIPTS_DIR)) SD.mkdir(SCRIPTS_DIR);

  if (!LittleFS.begin(true)) return false;
  if (!LittleFS.exists(SCRIPTS_DIR)) LittleFS.mkdir(SCRIPTS_DIR);
  return true;
}

bool Storage::hasSD() { return gHasSD; }

String Storage::scriptPath(const String& name) {
  return String(SCRIPTS_DIR) + "/" + name;
}

// Merge SD + LittleFS script lists. SD scripts listed first.
int Storage::listScripts(String out[], int maxLen) {
  int count = 0;

  auto scanDir = [&](fs::FS& fs) {
    File dir = fs.open(SCRIPTS_DIR);
    if (!dir || !dir.isDirectory()) return;
    File f = dir.openNextFile();
    while (f && count < maxLen) {
      if (!f.isDirectory()) {
        String name = String(f.name());
        if (name.endsWith(".txt")) {
          // Deduplicate: skip if already in list (SD wins, LittleFS skips dupes)
          bool dup = false;
          for (int i = 0; i < count; i++) if (out[i] == name) { dup = true; break; }
          if (!dup) out[count++] = name;
        }
      }
      f.close();
      f = dir.openNextFile();
    }
    dir.close();
  };

  if (gHasSD) scanDir(SD);
  scanDir(LittleFS);

  // Sort
  for (int i = 1; i < count; i++) {
    String key = out[i]; int j = i - 1;
    while (j >= 0 && out[j] > key) { out[j+1] = out[j]; j--; }
    out[j+1] = key;
  }
  return count;
}

// Open for reading: SD first, then LittleFS
File Storage::openScript(const String& path) {
  if (gHasSD) {
    File f = SD.open(path, "r");
    if (f) return f;
  }
  return LittleFS.open(path, "r");
}

// Upload always writes to LittleFS (WebUI target)
bool Storage::writeFile(const String& path, const uint8_t* data, size_t len) {
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  bool ok = (f.write(data, len) == len);
  f.close();
  return ok;
}

// Delete from wherever it lives
bool Storage::deleteFile(const String& path) {
  bool deleted = false;
  if (gHasSD && SD.exists(path))       { deleted |= SD.remove(path); }
  if (LittleFS.exists(path))           { deleted |= LittleFS.remove(path); }
  return deleted;
}

int Storage::countExecutableLines(const String& path) {
  File f = openScript(path);
  if (!f) return 0;
  int count = 0;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    if (Parser::parseLine(line).type != Parser::ParsedLine::COMMENT) count++;
  }
  f.close();
  return count;
}
