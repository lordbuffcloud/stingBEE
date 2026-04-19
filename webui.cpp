#include "webui.h"
#include "executor.h"
#include "storage.h"
#include "config.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>

static AsyncWebServer server(80);
static AsyncEventSource events("/events");
static bool gSDPresent = false;

static const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>stingBEE by CK42X</title>
<style>
  body{font-family:monospace;background:#0a0a0a;color:#ccc;margin:0;padding:16px}
  h1{color:#0ff;margin:0 0 12px}
  .status{font-size:1.2em;padding:6px 12px;border-radius:4px;display:inline-block;margin-bottom:12px}
  .RUNNING{background:#007;color:#0ff}
  .PAUSED{background:#550;color:#ff0}
  .CANCELLED{background:#550;color:#ff0}
  .DONE{background:#050;color:#0f0}
  .ERROR_STATE{background:#500;color:#f00}
  .IDLE{background:#222;color:#888}
  .bar-wrap{background:#222;border-radius:4px;height:20px;margin:8px 0;overflow:hidden}
  .bar{height:100%;background:#09f;transition:width 0.3s;display:flex;align-items:center;padding-left:8px;font-size:12px;color:#000}
  .scripts{margin-top:16px}
  .script-row{display:flex;align-items:center;gap:8px;margin:4px 0;background:#111;padding:6px;border-radius:4px}
  .btn{background:#007;color:#0ff;border:none;padding:6px 12px;border-radius:3px;cursor:pointer;font-family:monospace}
  .btn:hover{background:#00a}
  .btn.danger{background:#500;color:#f88}
  .btn.danger:hover{background:#700}
  .btn.resume{background:#550;color:#ff0}
  #prompt{color:#ff0;margin:8px 0;font-size:1.1em}
  #cancel-btn,#resume-btn{display:none}
  input[type=file]{color:#ccc}
  #upload-status{margin-top:8px;color:#0f0}
</style>
</head>
<body>
<h1>stingBEE <span id="sd-badge" style="font-size:0.6em;background:#050;color:#0f0;padding:2px 6px;border-radius:3px;display:none">SD</span></h1>
<div id="state-badge" class="status IDLE">IDLE</div>
<div id="script-name" style="margin-bottom:4px;color:#aaa"></div>
<div class="bar-wrap"><div id="bar" class="bar" style="width:0%">0%</div></div>
<div id="prompt"></div>
<button id="resume-btn" class="btn resume" onclick="doResume()">Continue Script</button>
<button id="cancel-btn" class="btn danger" onclick="doCancel()">Cancel</button>
<div class="scripts">
  <h3 style="color:#0ff;margin:12px 0 6px">Scripts</h3>
  <div id="script-list">Loading...</div>
  <hr style="border-color:#333;margin:12px 0">
  <h3 style="color:#0ff;margin:8px 0">Upload Script (.txt)</h3>
  <input type="file" id="file-input" accept=".txt">
  <button class="btn" onclick="doUpload()">Upload</button>
  <div id="upload-status"></div>
</div>
<script>
function refreshScripts(){
  fetch('/api/scripts').then(r=>r.json()).then(scripts=>{
    const el=document.getElementById('script-list');
    if(!scripts.length){el.innerHTML='<span style="color:#555">No scripts yet.</span>';return;}
    el.innerHTML=scripts.map(s=>`
      <div class="script-row">
        <span style="flex:1">${s}</span>
        <button class="btn" onclick="doRun('${s}')">Run</button>
        <button class="btn danger" onclick="doDelete('${s}')">Del</button>
      </div>`).join('');
  });
}
function doRun(name){fetch('/api/run?name='+encodeURIComponent(name),{method:'POST'});}
function doDelete(name){
  if(!confirm('Delete '+name+'?'))return;
  fetch('/api/delete?name='+encodeURIComponent(name),{method:'POST'}).then(refreshScripts);
}
function doResume(){fetch('/api/resume',{method:'POST'});}
function doCancel(){fetch('/api/cancel',{method:'POST'});}
function doUpload(){
  const file=document.getElementById('file-input').files[0];
  if(!file){alert('Select a file first');return;}
  const fd=new FormData();fd.append('file',file);
  document.getElementById('upload-status').textContent='Uploading...';
  fetch('/api/upload',{method:'POST',body:fd})
    .then(r=>r.json())
    .then(d=>{
      document.getElementById('upload-status').textContent=d.ok?'Uploaded!':('Error: '+d.error);
      if(d.ok)refreshScripts();
    });
}
const es=new EventSource('/events');
es.onmessage=function(e){
  const d=JSON.parse(e.data);
  const badge=document.getElementById('state-badge');
  badge.textContent=d.state;badge.className='status '+d.state;
  document.getElementById('script-name').textContent=d.script||'';
  const bar=document.getElementById('bar');
  bar.style.width=d.pct+'%';bar.textContent=d.pct+'%';
  document.getElementById('prompt').textContent=d.prompt||'';
  document.getElementById('resume-btn').style.display=(d.state==='PAUSED')?'':'none';
  document.getElementById('cancel-btn').style.display=(d.state==='RUNNING'||d.state==='PAUSED')?'':'none';
};
refreshScripts();
fetch('/api/sdstatus').then(r=>r.json()).then(d=>{
  if(d.present) document.getElementById('sd-badge').style.display='';
});
</script>
</body></html>
)rawliteral";

// Single source of truth for status JSON — avoids duplicate switch blocks
static void buildStatusJson(char* buf, size_t bufLen, const ExecStatus& s) {
  const char* stateStr = "IDLE";
  switch (s.state) {
    case ExecState::RUNNING:     stateStr = "RUNNING";     break;
    case ExecState::PAUSED:      stateStr = "PAUSED";      break;
    case ExecState::CANCELLED:   stateStr = "CANCELLED";   break;
    case ExecState::DONE:        stateStr = "DONE";        break;
    case ExecState::ERROR_STATE: stateStr = "ERROR_STATE"; break;
    default: break;
  }
  snprintf(buf, bufLen,
    "{\"state\":\"%s\",\"script\":\"%s\",\"pct\":%d,\"prompt\":\"%s\"}",
    stateStr, s.scriptName.c_str(), s.progressPct, s.pausePrompt.c_str());
}

void WebUI::begin() {
  WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);

  events.onConnect([](AsyncEventSourceClient* client) {
    ExecStatus s = Executor::getStatus();
    char buf[128];
    buildStatusJson(buf, sizeof(buf), s);
    client->send(buf, nullptr, millis());
  });
  server.addHandler(&events);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", HTML_PAGE);
  });

  server.on("/api/scripts", HTTP_GET, [](AsyncWebServerRequest* req) {
    String names[MAX_SCRIPTS];
    int count = Storage::listScripts(names, MAX_SCRIPTS);
    // Build JSON array into a char buffer to avoid heap fragmentation
    String json = "[";
    for (int i = 0; i < count; i++) {
      if (i) json += ",";
      json += "\"" + names[i] + "\"";
    }
    json += "]";
    req->send(200, "application/json", json);
  });

  server.on("/api/run", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("name")) { req->send(400, "text/plain", "missing name"); return; }
    Executor::startScript(Storage::scriptPath(req->getParam("name")->value()));
    req->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/resume", HTTP_POST, [](AsyncWebServerRequest* req) {
    Executor::resume();
    req->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/cancel", HTTP_POST, [](AsyncWebServerRequest* req) {
    Executor::cancel();
    req->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("name")) { req->send(400, "text/plain", "missing name"); return; }
    bool ok = Storage::deleteFile(Storage::scriptPath(req->getParam("name")->value()));
    req->send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  // Multipart upload — close any stale handle on re-entry, close on disconnect/error
  server.on("/api/upload", HTTP_POST,
    [](AsyncWebServerRequest* req) {
      req->send(200, "application/json", "{\"ok\":true}");
    },
    [](AsyncWebServerRequest* req, const String& filename, size_t index,
       uint8_t* data, size_t len, bool final) {
      static File uploadFile;
      if (index == 0) {
        if (uploadFile) uploadFile.close(); // guard stale handle from prior failed upload
        uploadFile = LittleFS.open(Storage::scriptPath(filename), "w");
      }
      if (uploadFile) uploadFile.write(data, len);
      if (final) {
        if (uploadFile) uploadFile.close();
      }
    }
  );

  server.on("/api/sdstatus", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "application/json", gSDPresent ? "{\"present\":true}" : "{\"present\":false}");
  });

  server.begin();
}

void WebUI::setSDStatus(bool present) { gSDPresent = present; }

void WebUI::handle() {
  // AsyncWebServer is interrupt-driven — nothing to poll
}

void WebUI::pushStatus() {
  ExecStatus s = Executor::getStatus();
  char buf[128];
  buildStatusJson(buf, sizeof(buf), s);
  events.send(buf, "message", millis());
}
