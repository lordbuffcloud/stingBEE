#include "executor.h"
#include "parser.h"
#include "storage.h"
#include "config.h"
#include <LittleFS.h>
#include <USB.h>
#include <USBHIDKeyboard.h>

static USBHIDKeyboard Keyboard;
static volatile ExecState gState       = ExecState::IDLE;
static volatile bool      gResumeFlag  = false;
static volatile bool      gCancelFlag  = false;
static volatile int       gProgressPct = 0;
static String             gScriptPath;
static String             gScriptName;
static String             gPausePrompt;
static String             gErrorMsg;
static SemaphoreHandle_t  gMutex       = nullptr;

static void lock()   { xSemaphoreTake(gMutex, portMAX_DELAY); }
static void unlock() { xSemaphoreGive(gMutex); }

static void setStatus(ExecState s) { lock(); gState = s; unlock(); }

static void setError(const String& msg) {
  lock(); gErrorMsg = msg; gState = ExecState::ERROR_STATE; unlock();
}

static void typeString(const String& s) {
  for (int i = 0; i < (int)s.length() && !gCancelFlag; i++) {
    Keyboard.print(s[i]);
    delay(5);
  }
}

static void typeStringln(const String& s) {
  typeString(s);
  if (!gCancelFlag) { Keyboard.press(KEY_RETURN); delay(50); Keyboard.releaseAll(); }
}

static void pressChord(const std::vector<uint8_t>& keys) {
  for (uint8_t k : keys) Keyboard.press(k);
  delay(50);
  Keyboard.releaseAll();
}

static void execTask(void*) {
  int totalLines = Storage::countExecutableLines(gScriptPath);
  if (totalLines == 0) totalLines = 1;

  File f = Storage::openScript(gScriptPath);
  if (!f) { setError("File open failed"); vTaskDelete(nullptr); return; }

  setStatus(ExecState::RUNNING);

  Parser::ParsedLine lastLine;
  int defaultDelayMs = 0;
  int doneLines      = 0;

  while (f.available()) {
    if (gCancelFlag) {
      Keyboard.releaseAll();
      f.close();
      setStatus(ExecState::CANCELLED);
      vTaskDelete(nullptr);
      return;
    }

    Parser::ParsedLine pl = Parser::parseLine(f.readStringUntil('\n'));
    if (pl.type == Parser::ParsedLine::COMMENT) { vTaskDelay(1); continue; }

    switch (pl.type) {
      case Parser::ParsedLine::STRING_CMD:   typeString(pl.arg);   break;
      case Parser::ParsedLine::STRINGLN_CMD: typeStringln(pl.arg); break;

      case Parser::ParsedLine::DELAY_CMD: {
        int rem = pl.delayMs;
        while (rem > 0 && !gCancelFlag) {
          int chunk = min(rem, 50);
          vTaskDelay(pdMS_TO_TICKS(chunk));
          rem -= chunk;
        }
        break;
      }

      case Parser::ParsedLine::DEFAULT_DELAY_CMD:
        defaultDelayMs = pl.delayMs;
        break;

      case Parser::ParsedLine::REPEAT_CMD:
        for (int r = 0; r < pl.repeatN && !gCancelFlag; r++) {
          switch (lastLine.type) {
            case Parser::ParsedLine::CHORD:      pressChord(lastLine.chordKeys); break;
            case Parser::ParsedLine::STRING_CMD:  typeString(lastLine.arg);   break;
            case Parser::ParsedLine::STRINGLN_CMD: typeStringln(lastLine.arg); break;
            default: break;
          }
          if (defaultDelayMs > 0) vTaskDelay(pdMS_TO_TICKS(defaultDelayMs));
        }
        break;

      case Parser::ParsedLine::INPUT_CMD:
        lock();
        gPausePrompt = pl.arg.length() ? pl.arg : "Press to continue";
        gState       = ExecState::PAUSED;
        gResumeFlag  = false;
        unlock();
        while (!gResumeFlag && !gCancelFlag) vTaskDelay(pdMS_TO_TICKS(50));
        if (gCancelFlag) {
          Keyboard.releaseAll();
          f.close();
          setStatus(ExecState::CANCELLED);
          vTaskDelete(nullptr);
          return;
        }
        setStatus(ExecState::RUNNING);
        break;

      case Parser::ParsedLine::CHORD:
        pressChord(pl.chordKeys);
        break;

      default: break;
    }

    if (pl.type != Parser::ParsedLine::DEFAULT_DELAY_CMD
     && pl.type != Parser::ParsedLine::REPEAT_CMD) {
      lastLine = pl;
      lock(); gProgressPct = (++doneLines * 100) / totalLines; unlock();
    }

    if (defaultDelayMs > 0) vTaskDelay(pdMS_TO_TICKS(defaultDelayMs));
    vTaskDelay(1); // yield to WebServer task
  }

  f.close();
  lock(); gProgressPct = 100; gState = ExecState::DONE; unlock();
  vTaskDelete(nullptr);
}

void Executor::begin() {
  gMutex = xSemaphoreCreateMutex();
  USB.begin();
}

void Executor::startScript(const String& path) {
  gScriptPath = path;
  int slash   = path.lastIndexOf('/');
  gScriptName = (slash >= 0) ? path.substring(slash + 1) : path;
  gCancelFlag  = false;
  gResumeFlag  = false;
  gProgressPct = 0;
  gPausePrompt = "";
  gErrorMsg    = "";
  setStatus(ExecState::RUNNING);
  xTaskCreatePinnedToCore(execTask, "executor", 8192, nullptr, 1, nullptr, 0);
}

void Executor::resume() { gResumeFlag = true; }
void Executor::cancel() { gCancelFlag = true; }

ExecStatus Executor::getStatus() {
  ExecStatus s;
  lock();
  s.state       = gState;
  s.scriptName  = gScriptName;
  s.progressPct = gProgressPct;
  s.pausePrompt = gPausePrompt;
  s.errorMsg    = gErrorMsg;
  unlock();
  return s;
}
