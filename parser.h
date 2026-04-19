#pragma once
#include <Arduino.h>
#include <vector>

namespace Parser {
  // Returns HID keycode for a token string (e.g. "CTRL", "a", "F5")
  // Returns 0 if unrecognized (treat as printable char)
  uint8_t lookupKey(const String& token);

  struct ParsedLine {
    enum Type { COMMENT, STRING_CMD, STRINGLN_CMD, DELAY_CMD,
                DEFAULT_DELAY_CMD, REPEAT_CMD, INPUT_CMD, CHORD, UNKNOWN };
    Type type;
    String arg;              // For STRING/STRINGLN/DELAY/INPUT: the argument
    std::vector<uint8_t> chordKeys;  // For CHORD: resolved key codes
    int   delayMs = 0;       // For DELAY
    int   repeatN = 0;       // For REPEAT
  };

  // Parse a single line into a ParsedLine struct
  ParsedLine parseLine(const String& line);
}
