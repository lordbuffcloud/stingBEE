#include "parser.h"

uint8_t Parser::lookupKey(const String& token) {
  if (token == "CTRL"    || token == "CONTROL"                        ) return KEY_LEFT_CTRL;
  if (token == "RCTRL"   || token == "RIGHTCTRL" || token == "RIGHTCONTROL") return KEY_RIGHT_CTRL;
  if (token == "SHIFT"                                                ) return KEY_LEFT_SHIFT;
  if (token == "RSHIFT"  || token == "RIGHTSHIFT"                    ) return KEY_RIGHT_SHIFT;
  if (token == "ALT"                                                  ) return KEY_LEFT_ALT;
  if (token == "RALT"    || token == "RIGHTALT"  || token == "ALTGR" ) return KEY_RIGHT_ALT;
  if (token == "GUI"     || token == "WINDOWS"   || token == "COMMAND" || token == "META") return KEY_LEFT_GUI;
  if (token == "RGUI"    || token == "RIGHTGUI"  || token == "RIGHTWINDOWS") return KEY_RIGHT_GUI;

  if (token == "ENTER"   || token == "RETURN"    ) return KEY_RETURN;
  if (token == "TAB"                             ) return KEY_TAB;
  if (token == "SPACE"                           ) return ' ';
  if (token == "BACKSPACE"|| token == "BKSP"    ) return KEY_BACKSPACE;
  if (token == "DELETE"  || token == "DEL"      ) return KEY_DELETE;
  if (token == "INSERT"  || token == "INS"      ) return KEY_INSERT;
  if (token == "HOME"                            ) return KEY_HOME;
  if (token == "END"                             ) return KEY_END;
  if (token == "PAGEUP"  || token == "PAGE_UP"  || token == "PGUP") return KEY_PAGE_UP;
  if (token == "PAGEDOWN"|| token == "PAGE_DOWN"|| token == "PGDN") return KEY_PAGE_DOWN;
  if (token == "ESCAPE"  || token == "ESC"      ) return KEY_ESC;

  if (token == "UP"      || token == "UPARROW"  ) return KEY_UP_ARROW;
  if (token == "DOWN"    || token == "DOWNARROW") return KEY_DOWN_ARROW;
  if (token == "LEFT"    || token == "LEFTARROW") return KEY_LEFT_ARROW;
  if (token == "RIGHT"   || token == "RIGHTARROW") return KEY_RIGHT_ARROW;

  if (token == "CAPSLOCK"   || token == "CAPS_LOCK"  ) return KEY_CAPS_LOCK;
  if (token == "NUMLOCK"    || token == "NUM_LOCK"   ) return KEY_NUM_LOCK;
  if (token == "SCROLLLOCK" || token == "SCROLL_LOCK") return KEY_SCROLL_LOCK;

  if (token == "PRINTSCREEN" || token == "PRINT_SCREEN" || token == "PRTSC") return KEY_PRINT_SCREEN;
  if (token == "PAUSE"       || token == "BREAK"                            ) return KEY_PAUSE;
  if (token == "MENU"        || token == "APP" || token == "CONTEXT_MENU"  ) return KEY_MENU;

  if (token == "F1" ) return KEY_F1;  if (token == "F2" ) return KEY_F2;
  if (token == "F3" ) return KEY_F3;  if (token == "F4" ) return KEY_F4;
  if (token == "F5" ) return KEY_F5;  if (token == "F6" ) return KEY_F6;
  if (token == "F7" ) return KEY_F7;  if (token == "F8" ) return KEY_F8;
  if (token == "F9" ) return KEY_F9;  if (token == "F10") return KEY_F10;
  if (token == "F11") return KEY_F11; if (token == "F12") return KEY_F12;
  if (token == "F13") return KEY_F13; if (token == "F14") return KEY_F14;
  if (token == "F15") return KEY_F15; if (token == "F16") return KEY_F16;
  if (token == "F17") return KEY_F17; if (token == "F18") return KEY_F18;
  if (token == "F19") return KEY_F19; if (token == "F20") return KEY_F20;
  if (token == "F21") return KEY_F21; if (token == "F22") return KEY_F22;
  if (token == "F23") return KEY_F23; if (token == "F24") return KEY_F24;

  if (token == "NUM0" || token == "KP0") return KEY_KP0;
  if (token == "NUM1" || token == "KP1") return KEY_KP1;
  if (token == "NUM2" || token == "KP2") return KEY_KP2;
  if (token == "NUM3" || token == "KP3") return KEY_KP3;
  if (token == "NUM4" || token == "KP4") return KEY_KP4;
  if (token == "NUM5" || token == "KP5") return KEY_KP5;
  if (token == "NUM6" || token == "KP6") return KEY_KP6;
  if (token == "NUM7" || token == "KP7") return KEY_KP7;
  if (token == "NUM8" || token == "KP8") return KEY_KP8;
  if (token == "NUM9" || token == "KP9") return KEY_KP9;
  if (token == "NUMENTER" || token == "KP_ENTER") return KEY_KP_ENTER;
  if (token == "NUMPLUS"  || token == "KP_PLUS" ) return KEY_KP_PLUS;
  if (token == "NUMMINUS" || token == "KP_MINUS") return KEY_KP_MINUS;
  if (token == "NUMDIV"   || token == "KP_DIV"  ) return KEY_KP_SLASH;
  if (token == "NUMDOT"   || token == "KP_DOT"  ) return KEY_KP_DOT;

  if (token.length() == 1) return (uint8_t)token[0];
  return 0;
}

// Splits a trimmed line into space-separated uppercase tokens.
// Returns count. Modifies `out` in place (max `maxTok` entries).
static int tokenize(const String& line, String out[], int maxTok) {
  int count = 0, start = 0, len = line.length();
  while (start < len && count < maxTok) {
    while (start < len && line[start] == ' ') start++;
    int end = start;
    while (end < len && line[end] != ' ') end++;
    if (end > start) {
      String tok = line.substring(start, end);
      tok.toUpperCase();
      out[count++] = tok;
    }
    start = end;
  }
  return count;
}

Parser::ParsedLine Parser::parseLine(const String& rawLine) {
  ParsedLine result;
  String line = rawLine;
  line.trim();

  if (line.length() == 0 || line.startsWith("REM") || line.startsWith("//")) {
    result.type = ParsedLine::COMMENT;
    return result;
  }

  // Tokenize once — reused for both command dispatch and chord key lookup
  String tokens[32];
  int    tCount = tokenize(line, tokens, 32);
  if (tCount == 0) { result.type = ParsedLine::COMMENT; return result; }

  const String& cmd = tokens[0]; // already uppercase

  // Reconstruct arg (everything after first token, preserving original case for STRING)
  int sp = line.indexOf(' ');
  String arg = (sp == -1) ? "" : line.substring(sp + 1);
  arg.trim();

  if (cmd == "STRING") {
    result.type = ParsedLine::STRING_CMD; result.arg = arg; return result;
  }
  if (cmd == "STRINGLN") {
    result.type = ParsedLine::STRINGLN_CMD; result.arg = arg; return result;
  }
  if (cmd == "DELAY") {
    result.type = ParsedLine::DELAY_CMD; result.delayMs = arg.toInt(); return result;
  }
  if (cmd == "DEFAULTDELAY" || cmd == "DEFAULT_DELAY") {
    result.type = ParsedLine::DEFAULT_DELAY_CMD; result.delayMs = arg.toInt(); return result;
  }
  if (cmd == "REPEAT") {
    result.type = ParsedLine::REPEAT_CMD; result.repeatN = arg.toInt(); return result;
  }
  if (cmd == "INPUT") {
    result.type = ParsedLine::INPUT_CMD; result.arg = arg; return result;
  }

  // Chord: use already-tokenized (uppercase) token list — no second parse
  result.type = ParsedLine::CHORD;
  for (int i = 0; i < tCount; i++) {
    uint8_t code = lookupKey(tokens[i]);
    if (code != 0) result.chordKeys.push_back(code);
  }
  return result;
}
