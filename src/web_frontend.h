// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

/*
 * web_frontend_green.h  –  MESHBridge Firmware
 * Industrial-themed web interface, no external dependencies.
 * Auto dark/light via prefers-color-scheme. Hamburger nav <=720px.
 *
 * Drop-in replacement for the original web_frontend.h:
 *   - Same function signatures (setupWebRoutes, WebCallbacks)
 *   - Same routes and POST field names
 *   - Same cfg fields (no main-program changes required)
 *
 * Routes:
 *   GET/POST /wifi    -> WiFi
 *   GET/POST /lora    -> LoRa
 *   GET/POST /bridge  -> TCP Bridge
 *   GET/POST /system  -> LED, Display, Duty Cycle, WDT
 *   GET/POST /filter  -> Receive filters
 *   GET/POST /auth    -> Web authentication
 *   GET      /airtime -> LoRa TX statistics per packet type
 *   GET      /messages-> Public channel messages
 *   GET      /msgdata -> Public channel messages raw data (XHR)
 *   GET      /log     -> Log
 *   GET      /logdata -> Log raw data (XHR)
 *   POST     /logclear-> Clear log
 *   POST     /reboot  -> Reboot
 *
 * All heavy actions are deferred until AFTER srv.send() (DeferredAction pattern).
 * WebCallbacks MUST be passed as a global variable (not a temporary).
 */
#pragma once
#include <WebServer.h>
#include <functional>
#include "config.h"

// Defined in meshbridge.ino: allow the server to change SF/CR/BW remotely
extern bool remoteLoraAllow;
// Defined in meshbridge.ino: skip low-priority packets when the duty cycle budget runs low
extern bool loadShedding;
extern bool filterUnknownType;
extern uint8_t filterMinHashSize;
extern String scopeListStr;
extern String hashtagListStr;
extern bool grpBlockPublic;
extern bool grpBlockOther;
void applyNameLists();

// Defined in meshbridge.ino: airtime statistics per payload type
#define AIRTIME_TX_COUNT 0 // transmitted packets
#define AIRTIME_TX_MS    1 // transmit time (ms)
#define AIRTIME_SHED     2 // skipped by load shedding
#define AIRTIME_BLOCKED  3 // blocked by duty cycle limit
float airtimeStat(uint8_t kind, uint8_t payloadType, bool sinceBoot);
float dutyBudgetUsedPct();
float dutyGetPct();
const char* mcTypeName(uint8_t pt);

// --- Callbacks --------------------------------------------------------------
struct WebCallbacks {
  std::function<void()> onSave;
  std::function<void()> onWifiChange;
  std::function<void()> onLoraChange;
  std::function<void()> onBridgeChange;
  std::function<void()> onSystemChange;
};

// --- CSS --------------------------------------------------------------------
static const char CSS[] PROGMEM = R"css(
<style>
:root{
--bg:#1a1d21;--bg-panel:#23272c;--bg-elev:#2c3137;--bg-input:#1a1d21;--bg-log:#0f1114;
--border:#3a4047;--border-soft:#2c3137;
--text:#d4d7db;--text-strong:#fff;--text-mute:#8a9099;--text-dim:#6a7079;
--accent:#87A35C;--accent-hover:#9ab873;
--ok:#87A35C;--warn:#87A35C;--err:#ef4444;--danger:#dc2626;--danger-hover:#ef4444;
--shed1:#eab308;--shed2:#f97316;--shed3:#ef4444;
--shadow:0 2px 8px rgba(0,0,0,.3);
}
@media(prefers-color-scheme:light){:root{
--bg:#f4f5f7;--bg-panel:#fff;--bg-elev:#eef0f3;--bg-input:#fff;--bg-log:#0d1117;
--border:#cbd0d6;--border-soft:#e1e4e8;
--text:#1f2328;--text-strong:#000;--text-mute:#57606a;--text-dim:#8a9099;
--accent:#87A35C;--accent-hover:#6e8849;
--ok:#16a34a;--warn:#87A35C;--err:#dc2626;--danger:#dc2626;--danger-hover:#b91c1c;
--shed1:#ca8a04;--shed2:#ea580c;--shed3:#dc2626;
--shadow:0 1px 3px rgba(0,0,0,.08);
}}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'Segoe UI',Roboto,sans-serif;background:var(--bg);color:var(--text);min-height:100vh;display:flex;flex-direction:column;font-size:13px;line-height:1.4}
header{background:var(--bg-panel);border-bottom:2px solid var(--border);padding:0;display:flex;align-items:stretch;flex-wrap:wrap;box-shadow:var(--shadow)}
.brand{padding:8px 16px;display:flex;align-items:center;gap:12px;background:var(--bg-elev);border-right:1px solid var(--border)}
.logo{font-size:.95rem;color:var(--text-strong);font-weight:700;letter-spacing:.5px}
.logo span{color:var(--accent)}
.nodename{font-size:.78rem;color:var(--text-mute);font-family:Consolas,monospace;padding:2px 8px;background:var(--bg);border:1px solid var(--border);border-radius:2px}
nav{display:flex;flex:1;flex-wrap:wrap}
nav a{color:var(--text-mute);text-decoration:none;padding:10px 16px;font-size:.82rem;font-weight:500;border-right:1px solid var(--border);transition:all .1s;text-transform:uppercase;letter-spacing:.5px}
nav a:hover{background:var(--bg-elev);color:var(--text-strong)}
nav a.active{background:var(--bg);color:var(--accent);border-bottom:2px solid var(--accent);margin-bottom:-2px}
.navtoggle{display:none}
.hamburger{display:none;cursor:pointer;color:var(--accent);font-size:1.4rem;padding:10px 16px;user-select:none;margin-left:auto}
@media(max-width:720px){.hamburger{display:block}nav{display:none;flex-basis:100%;flex-direction:column;border-top:1px solid var(--border)}nav a{border-right:none;border-bottom:1px solid var(--border-soft)}nav a.active{margin-bottom:0;border-bottom:1px solid var(--accent)}.navtoggle:checked~nav{display:flex}}
main{max-width:1100px;margin:18px auto;padding:0 16px;flex:1;width:100%}
.page-head{display:flex;align-items:baseline;gap:12px;margin-bottom:14px;padding-bottom:8px;border-bottom:1px solid var(--border)}
h1{font-size:1.05rem;font-weight:600;color:var(--text-strong);text-transform:uppercase;letter-spacing:.8px}
.subtitle{color:var(--text-mute);font-size:.78rem}
.grid-2{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.grid-3{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}
@media(max-width:760px){.grid-2,.grid-3{grid-template-columns:1fr}}
.panel{background:var(--bg-panel);border:1px solid var(--border);margin-bottom:12px}
.panel-title{background:var(--bg-elev);border-bottom:1px solid var(--border);padding:6px 12px;font-size:.75rem;font-weight:600;color:var(--accent);text-transform:uppercase;letter-spacing:.8px;display:flex;justify-content:space-between;align-items:center}
.panel-body{padding:12px}
table{width:100%;border-collapse:collapse;font-size:.82rem}
table td{padding:5px 10px;border-bottom:1px solid var(--border-soft)}
table tr:last-child td{border-bottom:none}
table td:first-child{color:var(--text-mute);width:45%;font-size:.78rem;text-transform:uppercase;letter-spacing:.3px}
table td:last-child{color:var(--text-strong);font-family:Consolas,monospace}
.val-ok{color:var(--ok)!important}.val-warn{color:var(--warn)!important}.val-err{color:var(--err)!important}
label{display:block;font-size:.72rem;color:var(--text-mute);margin-bottom:3px;margin-top:10px;text-transform:uppercase;letter-spacing:.4px;font-weight:500}
.panel-body>label:first-child{margin-top:0}
input[type=text],input[type=password],input[type=number],select{width:100%;background:var(--bg-input);border:1px solid var(--border);color:var(--text-strong);padding:5px 8px;font-family:Consolas,monospace;font-size:.85rem;border-radius:2px}
input:focus,select:focus{outline:none;border-color:var(--accent)}
.row{display:flex;gap:8px}.row>div{flex:1}
.toggle{display:flex;align-items:center;gap:8px;margin-top:8px;font-size:.82rem}
.toggle input[type=checkbox]{width:14px;height:14px;accent-color:var(--accent);cursor:pointer}
.btn{margin-top:14px;background:var(--accent);border:1px solid var(--accent);color:#1a1d21;padding:6px 18px;border-radius:2px;font-family:inherit;font-size:.8rem;font-weight:600;cursor:pointer;text-transform:uppercase;letter-spacing:.5px}
.btn:hover{background:var(--accent-hover);border-color:var(--accent-hover)}
.btn-danger{background:var(--danger);border-color:var(--danger);color:#fff;margin-top:0}
.btn-danger:hover{background:var(--danger-hover);border-color:var(--danger-hover)}
.btn-secondary{background:var(--border);border-color:var(--border);color:var(--text-strong)}
.btn-secondary:hover{background:var(--text-mute)}
.btn.btn-done,.btn.btn-done:hover{background:var(--ok);border-color:var(--ok);color:#1a1d21}
.ok{background:rgba(34,197,94,.1);border:1px solid var(--ok);color:var(--ok);padding:8px 12px;font-size:.82rem;margin-bottom:12px}
.err{background:rgba(239,68,68,.1);border:1px solid var(--err);color:var(--err);padding:8px 12px;font-size:.82rem;margin-bottom:12px}
#logbox{background:var(--bg-log);border:1px solid var(--border);padding:10px;font-family:Consolas,monospace;font-size:.78rem;line-height:1.5;height:480px;overflow-y:auto;white-space:pre-wrap;word-break:break-all;color:#a0a6ad}
.msgcard{padding:8px 12px;border-bottom:1px solid var(--border-soft)}
.msgcard:last-child{border-bottom:none}
.msgtext{color:var(--text-strong);font-size:.9rem;word-break:break-word}
.msgtext strong{color:var(--accent)}
.msgmeta{color:var(--text-mute);font-size:.72rem;font-family:Consolas,monospace;margin-top:2px}
.hint{font-size:.72rem;color:var(--text-dim);margin-top:5px;font-style:italic}
.toolbar{display:flex;gap:6px;align-items:center;margin-bottom:8px;flex-wrap:wrap}
.toolbar .btn{margin-top:0;padding:5px 12px;font-size:.75rem}
footer{text-align:center;padding:10px;font-size:.72rem;color:var(--text-dim);border-top:1px solid var(--border);margin-top:24px;background:var(--bg-panel)}
footer a{color:var(--accent);text-decoration:none}
strong{color:var(--text-strong)}
.badge{display:inline-block;padding:1px 7px;border-radius:2px;font-size:.7rem;font-weight:600;text-transform:uppercase;letter-spacing:.5px}
.badge-ok{background:var(--ok);color:#1a1d21}.badge-warn{background:var(--warn);color:#1a1d21}.badge-off{background:var(--border);color:var(--text-mute)}
a.back{color:var(--accent);text-decoration:none;font-size:.82rem;display:inline-block;margin-top:10px}
a.btn{text-decoration:none;display:inline-block}
.barlbl{font-size:.72rem;color:var(--text-mute);text-transform:uppercase;letter-spacing:.4px;margin-top:10px}
.panel-body>.barlbl:first-child{margin-top:0}
.bar{display:flex;height:22px;border:1px solid var(--border);background:var(--bg-input);overflow:hidden;margin:4px 0 2px}
.bar div{height:100%}
.sw{display:inline-block;width:10px;height:10px;margin-right:6px;vertical-align:-1px}
table.leg{margin-top:12px}
table.leg th{font-size:.7rem;color:var(--text-mute);text-transform:uppercase;font-weight:500;padding:4px 10px;text-align:right;border-bottom:1px solid var(--border)}
table.leg th:first-child{text-align:left}
table.leg td{text-align:right}
table.leg td:first-child{width:auto;text-align:left;text-transform:none;letter-spacing:0;font-family:Consolas,monospace;color:var(--text-strong)}
.budget{position:relative;height:14px;background:var(--bg-input);border:1px solid var(--border);margin-top:4px}
.budget .fill{height:100%;background:var(--accent)}
.budget .mk{position:absolute;top:-3px;bottom:-3px;width:2px;background:var(--text-mute)}
.mkl{position:relative;height:14px;font-size:.68rem;color:var(--text-dim)}
.mkl span{position:absolute;transform:translateX(-50%);white-space:nowrap}
.budget .mk.s1{background:var(--shed1)}.budget .mk.s2{background:var(--shed2)}.budget .mk.s3{background:var(--shed3)}
.mkl span.s1{color:var(--shed1)}.mkl span.s2{color:var(--shed2)}.mkl span.s3{color:var(--shed3)}
.chips{display:flex;flex-wrap:wrap;gap:6px 16px;margin-top:8px;font-size:.78rem;color:var(--text-mute)}
.chips b{color:var(--text-strong);font-weight:600}
</style>
)css";

// --- Header + Nav -----------------------------------------------------------
static String buildHeader(const char* deviceName, const char* active) {
  String h = "<header><div class='brand'><div class='logo'>MESH<span>BRIDGE</span></div>";
  if (deviceName && strlen(deviceName) > 0)
    h += String("<div class='nodename'>") + deviceName + "</div>";
  h += "</div>"
       "<input type='checkbox' id='navtoggle' class='navtoggle'>"
       "<label for='navtoggle' class='hamburger'>&#9776;</label>"
       "<nav>";
  auto a = [&](const char* href, const char* lbl) {
    h += "<a href='";
    h += href;
    h += "'";
    if (active && strcmp(active, lbl) == 0) h += " class='active'";
    h += ">";
    h += lbl;
    h += "</a>";
  };
  a("/",       "Status");
  a("/airtime", "Airtime");
  a("/wifi",   "WiFi");
  a("/lora",   "LoRa");
  a("/bridge", "Bridge");
  a("/filter", "Filter");
  a("/system", "System");
  a("/auth",   "Auth");
  a("/messages", "Messages");
  a("/log",    "Log");
  h += "</nav></header>";
  return h;
}

// --- Helpers ----------------------------------------------------------------
static String htmlPage(const String &body, const char* deviceName, const char* active = nullptr) {
  return String("<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>"
                "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                "<title>MESHBridge [") + deviceName + "]</title>" + CSS +
         "</head><body>" + buildHeader(deviceName, active) +
         "<main>" + body + "</main>"
         "<footer>" MESHBRIDGE_FOOTER "</footer>"
         "</body></html>";
}
static String chk(bool v)          { return v ? " checked" : ""; }
static String val(const char* v)   { return String(" value='") + v + "'"; }
static String valn(float v, int d) { return String(" value='") + String(v, d) + "'"; }
static String vali(int v)          { return String(" value='") + v + "'"; }
static String selopt(int cur, int opt, const char* label) {
  return String("<option value='") + opt + "'" +
         (cur == opt ? " selected" : "") + ">" + label + "</option>";
}
static String pageHead(const char* h1, const char* sub) {
  return String("<div class='page-head'><h1>") + h1 +
         "</h1><div class='subtitle'>" + sub + "</div></div>";
}

// --- Basic Auth -------------------------------------------------------------
static bool checkAuth(WebServer &srv, Settings &cfg) {
  if (!cfg.webAuthEnable) return true;
  if (srv.authenticate("admin", cfg.webAuthPass)) return true;
  srv.requestAuthentication(BASIC_AUTH, "MESHBridge", "Authentication required");
  return false;
}

// --- setupWebRoutes ---------------------------------------------------------
// IMPORTANT: cb must live globally - never pass a temporary {}-object.
inline void setupWebRoutes(WebServer &srv, Settings &cfg, WebCallbacks &cb) {

  // GET / - Status
  srv.on("/", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;

    // WiFi state
    String wMode, wIP, wSSID, wRssiCls = "", wRssiTxt;
    if (WiFi.getMode() == WIFI_AP) {
      wMode = "Access Point"; wIP = WiFi.softAPIP().toString(); wSSID = cfg.apSSID;
      wRssiTxt = "-";
    } else if (WiFi.status() == WL_CONNECTED) {
      wMode = "Station"; wIP = WiFi.localIP().toString(); wSSID = WiFi.SSID();
      int r = WiFi.RSSI();
      const char* q = r > -65 ? "Very good" : r > -75 ? "Good" : r > -85 ? "OK" : r > -95 ? "Marginal" : "Weak";
      wRssiTxt = String(r) + " dBm (" + q + ")";
      wRssiCls = (r > -85) ? "val-ok" : (r > -95) ? "val-warn" : "val-err";
    } else {
      wMode = "Disconnected"; wIP = "-"; wSSID = "-"; wRssiTxt = "-";
    }

    // Bridge state
    extern WiFiClient tcpClient;
    String bMode, bStat, bStatCls = "", bSrv;
    if (cfg.bridgeMode == 0) {
      bMode = "Off"; bStat = "-"; bSrv = "-";
    } else if (cfg.bridgeMode == 1) {
      bMode = "Client";
      bStat = tcpClient.connected() ? "Connected" : "Disconnected";
      bStatCls = tcpClient.connected() ? "val-ok" : "val-warn";
      bSrv = String(cfg.bridgeHost) + ":" + cfg.bridgePort;
    } else {
      extern WiFiClient srvClient;
      bMode = "Server";
      bool con = srvClient && srvClient.connected();
      bStat = con ? "Client connected" : "Waiting";
      bStatCls = con ? "val-ok" : "val-warn";
      bSrv = String("Listen :") + cfg.bridgeListenPort;
    }

    // Build status body
    String b = pageHead("Status", "");
    b += "<div class='grid-3'>";

    // Network panel
    b += "<div class='panel'><div class='panel-title'>Network</div><table>";
    b += "<tr><td>WiFi mode</td><td>" + wMode + "</td></tr>";
    b += "<tr><td>SSID</td><td>" + wSSID + "</td></tr>";
    b += "<tr><td>IP</td><td>" + wIP + "</td></tr>";
    b += "<tr><td>RSSI</td><td class='" + wRssiCls + "'>" + wRssiTxt + "</td></tr>";
    b += "</table></div>";

    // LoRa panel
    b += "<div class='panel'><div class='panel-title'>LoRa</div><table>";
    b += "<tr><td>Frequency</td><td>" + String(cfg.loraFreq, 3) + " MHz</td></tr>";
    b += "<tr><td>SF / BW</td><td>" + String(cfg.loraSF) + " / " + String(cfg.loraBW, 1) + " kHz</td></tr>";
    b += "<tr><td>TX Power</td><td>" + String(cfg.loraPower) + " dBm</td></tr>";
    b += "<tr><td>Coding Rate</td><td>4/" + String(cfg.loraCR) + "</td></tr>";
    b += "</table></div>";

    // Bridge panel
    b += "<div class='panel'><div class='panel-title'>Bridge</div><table>";
    b += "<tr><td>Mode</td><td>" + bMode + "</td></tr>";
    b += "<tr><td>Status</td><td class='" + bStatCls + "'>" + bStat + "</td></tr>";
    b += "<tr><td>Server</td><td>" + bSrv + "</td></tr>";
    b += "<tr><td>Device Name</td><td>" + String(cfg.deviceName) + "</td></tr>";
    b += "</table></div>";

    // System panel
    b += "<div class='panel'><div class='panel-title'>System</div><table>";
    b += "<tr><td>Uptime</td><td>" + String(millis() / 1000) + " s</td></tr>";
    b += "<tr><td>Free heap</td><td>" + String(ESP.getFreeHeap()) + " B</td></tr>";
    b += "<tr><td>Watchdog</td><td>" + String(cfg.wdtTimeoutS) + " s</td></tr>";
    b += "<tr><td>Duty-Cycle Limit</td><td>" + String(cfg.dutyCycleMaxPct, 1) + " %</td></tr>";
    b += "</table></div>";

    // Security panel
    b += "<div class='panel'><div class='panel-title'>Security</div><table>";
    b += "<tr><td>Web Auth</td><td><span class='badge " +
         String(cfg.webAuthEnable ? "badge-ok'>enabled" : "badge-off'>disabled") + "</span></td></tr>";
    b += "<tr><td>User</td><td>admin</td></tr>";
    b += "<tr><td>AP Fallback</td><td><span class='badge " +
         String(cfg.apEnable ? "badge-warn'>enabled" : "badge-off'>disabled") + "</span></td></tr>";
    b += "</table></div>";

    // Firmware panel
    b += "<div class='panel'><div class='panel-title'>Firmware</div><table>";
    b += "<tr><td>Version</td><td>v" MESHBRIDGE_VERSION "</td></tr>";
    b += "<tr><td>Chip</td><td>" + String(ESP.getChipModel()) + "</td></tr>";
    b += "<tr><td>Build</td><td>" __DATE__ "</td></tr>";
    b += "</table></div>";

    b += "</div>"; // /grid-3

    // Reboot
    b += "<form method='POST' action='/reboot' style='margin-top:14px'>"
         "<button type='submit' class='btn btn-danger'>&#8635; Restart device</button>"
         "</form>";

    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Status"));
  });

  // POST /reboot
  srv.on("/reboot", HTTP_POST, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; Restarting...</div>"
      "<script>setTimeout(()=>location.href='/',5000);</script>",
      cfg.deviceName, nullptr));
    delay(500);
    ESP.restart();
  });

  // GET /wifi
  srv.on("/wifi", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("WiFi configuration", "");
    b += "<form method='POST' action='/wifi'><div class='grid-3'>"
         "<div class='panel'><div class='panel-title'>Network 1</div><div class='panel-body'>"
         "<label>SSID</label><input type='text' name='ssid1'" + val(cfg.wifi1SSID) + ">"
         "<label>Password</label><input type='password' name='pass1'" + val(cfg.wifi1Pass) + ">"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Network 2</div><div class='panel-body'>"
         "<label>SSID</label><input type='text' name='ssid2'" + val(cfg.wifi2SSID) + ">"
         "<label>Password</label><input type='password' name='pass2'" + val(cfg.wifi2Pass) + ">"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Network 3</div><div class='panel-body'>"
         "<label>SSID</label><input type='text' name='ssid3'" + val(cfg.wifi3SSID) + ">"
         "<label>Password</label><input type='password' name='pass3'" + val(cfg.wifi3Pass) + ">"
         "</div></div></div>"
         "<div class='panel'><div class='panel-title'>Access Point Fallback</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='apen'" + chk(cfg.apEnable) + ">"
         "<span>Enable AP mode as fallback</span></div>"
         "<div class='row' style='margin-top:8px'>"
         "<div><label>AP SSID</label><input type='text' name='apssid'" + val(cfg.apSSID) + "></div>"
         "<div><label>AP password</label><input type='password' name='appass'" + val(cfg.apPass) + "></div>"
         "</div><p class='hint'>Leave empty for an open AP network</p>"
         "</div></div>"
         "<button type='submit' class='btn'>Save &amp; connect</button></form>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "WiFi"));
  });

  srv.on("/wifi", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    strlcpy(cfg.wifi1SSID, srv.arg("ssid1").c_str(), sizeof(cfg.wifi1SSID));
    strlcpy(cfg.wifi1Pass, srv.arg("pass1").c_str(), sizeof(cfg.wifi1Pass));
    strlcpy(cfg.wifi2SSID, srv.arg("ssid2").c_str(), sizeof(cfg.wifi2SSID));
    strlcpy(cfg.wifi2Pass, srv.arg("pass2").c_str(), sizeof(cfg.wifi2Pass));
    strlcpy(cfg.wifi3SSID, srv.arg("ssid3").c_str(), sizeof(cfg.wifi3SSID));
    strlcpy(cfg.wifi3Pass, srv.arg("pass3").c_str(), sizeof(cfg.wifi3Pass));
    cfg.apEnable = srv.hasArg("apen");
    strlcpy(cfg.apSSID, srv.arg("apssid").c_str(), sizeof(cfg.apSSID));
    strlcpy(cfg.apPass, srv.arg("appass").c_str(), sizeof(cfg.apPass));
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; WiFi saved.</div><a class='back' href='/wifi'>&larr; Back</a>",
      cfg.deviceName, "WiFi"));
    cb.onWifiChange();
  });

  // GET /lora
  srv.on("/lora", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("LoRa parameters", "");
    b += "<form method='POST' action='/lora'>"
         "<div class='panel'><div class='panel-title'>Radio</div><div class='panel-body'>"
         "<div class='grid-2'><div>"
         "<label>Frequency (MHz)</label><input type='text' name='freq'" + valn(cfg.loraFreq, 3) + ">"
         "<label>Spreading Factor (5-12)</label><input type='number' name='sf' min='5' max='12'" + vali(cfg.loraSF) + ">"
         "<label>Coding Rate (5=4/5 .. 8=4/8)</label><input type='number' name='cr' min='5' max='8'" + vali(cfg.loraCR) + ">"
         "</div><div>"
         "<label>TX Power (dBm, 2-22)</label><input type='number' name='power' min='2' max='22'" + vali(cfg.loraPower) + ">"
         "<label>Bandwidth (kHz)</label><input type='text' name='bw'" + valn(cfg.loraBW, 1) + ">"
         "<div class='toggle' style='margin-top:24px'><input type='checkbox' name='rxboosted'" + chk(cfg.loraRxBoosted) + ">"
         "<span>RX Boosted Gain</span></div>"
         "</div></div></div></div>"
         "<button type='submit' class='btn'>Save &amp; apply</button></form>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "LoRa"));
  });

  srv.on("/lora", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    int   sf = srv.arg("sf").toInt();
    int   cr = srv.arg("cr").toInt();
    float bw = srv.arg("bw").toFloat();
    if (!loraParamsValid(sf, cr, bw)) {
      srv.send(400, "text/html", htmlPage(
        "<div class='err'>&#10007; Invalid LoRa parameters - nothing saved. "
        "SF 5-12, CR 5-8, bandwidth one of 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500 kHz.</div>"
        "<a class='back' href='/lora'>&larr; Back</a>",
        cfg.deviceName, "LoRa"));
      return;
    }
    cfg.loraFreq      = srv.arg("freq").toFloat();
    cfg.loraSF        = sf;
    cfg.loraBW        = bw;
    cfg.loraPower     = constrain(srv.arg("power").toInt(), 2, 22);
    cfg.loraCR        = cr;
    cfg.loraRxBoosted = srv.hasArg("rxboosted");
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; LoRa saved.</div><a class='back' href='/lora'>&larr; Back</a>",
      cfg.deviceName, "LoRa"));
    cb.onLoraChange();
  });

  // GET /bridge
  srv.on("/bridge", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    auto modeRb = [&](int v, const char* lbl) {
      return String("<label class='toggle' style='cursor:pointer;flex:1'>"
                    "<input type='radio' name='mode' value='") + v + "'" +
             (cfg.bridgeMode == v ? " checked" : "") +
             "><span>" + lbl + "</span></label>";
    };
    String b = pageHead("TCP bridge", "");
    b += "<form method='POST' action='/bridge'>"
         "<div class='panel'><div class='panel-title'>Mode</div><div class='panel-body'>"
         "<div class='row'>" + modeRb(0, "Disabled") + modeRb(1, "Client") + modeRb(2, "Server") + "</div>"
         "<p class='hint'>Client and server are mutually exclusive - only one mode is active.</p>"
         "<label>Device name (max 15 characters)</label>"
         "<input type='text' name='devname' maxlength='15'" + val(cfg.deviceName) + ">"
         "</div></div>"
         "<div class='panel' id='ccfg' style='display:none'><div class='panel-title'>Client</div><div class='panel-body'>"
         "<div class='grid-2'>"
         "<div><label>Server-Host</label><input type='text' name='host'" + val(cfg.bridgeHost) + "></div>"
         "<div><label>Server-Port</label><input type='number' name='port' min='1' max='65535'" + vali(cfg.bridgePort) + "></div>"
         "</div>"
         "<div class='toggle' style='margin-top:12px'><input type='checkbox' name='rlora'" + chk(remoteLoraAllow) + ">"
         "<span>Allow remote LoRa changes (SF/CR/BW)</span></div>"
         "<p class='hint'>The server may change SF, CR and BW of this client. The values are stored permanently.</p>"
         "</div></div>"
         "<div class='panel' id='scfg' style='display:none'><div class='panel-title'>Server</div><div class='panel-body'>"
         "<p class='hint'>At most one connection at a time.</p>"
         "<label>Listen port</label>"
         "<input type='number' name='srvport' min='1' max='65535'" + vali(cfg.bridgeListenPort) + ">"
         "<h3 style='margin-top:16px;margin-bottom:8px;font-size:.85rem;letter-spacing:1px;text-transform:uppercase;color:var(--accent)'>Loop detection</h3>"
         "<div class='grid-2'><div>"
         "<label>Cache size (8-256)</label><input type='number' name='lpcache' min='8' max='256'" + vali(cfg.loopDetectCacheSize) + ">"
         "<label>Time window ms (1000-30000)</label><input type='number' name='lpwindow' min='1000' max='30000'" + vali(cfg.loopDetectWindowMs) + ">"
         "</div><div>"
         "<label>Threshold (2-10)</label><input type='number' name='lpthresh' min='2' max='10'" + vali(cfg.loopDetectThreshold) + ">"
         "<label>Consecutive hop threshold (2-8)</label><input type='number' name='lpconsec' min='2' max='8'" + vali(cfg.loopDetectConsecHops) + ">"
         "</div></div>"
         "<p class='hint'>Detects loops when the same node hash appears N times in a row in the hop path (FLOOD only).</p>"
         "<h3 style='margin-top:16px;margin-bottom:8px;font-size:.85rem;letter-spacing:1px;text-transform:uppercase;color:var(--accent)'>Payload dedup</h3>"
         "<div class='grid-2'>"
         "<div><label>Time window ms (1000-60000)</label><input type='number' name='pddwindow' min='1000' max='60000'" + vali(cfg.payloadDedupWindowMs) + "></div>"
         "<div><label>Threshold (2-10)</label><input type='number' name='pddthresh' min='2' max='10'" + vali(cfg.payloadDedupThreshold) + "></div>"
         "</div>"
         "<p class='hint'>Detects identical messages arriving over different relay paths. ACK, RESP and PATH are excluded. The cache size is taken from loop detection.</p>"
         "</div></div>"
         "<button type='submit' class='btn'>Save</button></form>"
         "<script>function upd(){var m=document.querySelector('input[name=mode]:checked');var v=m?parseInt(m.value):0;"
         "document.getElementById('ccfg').style.display=v==1?'block':'none';"
         "document.getElementById('scfg').style.display=v==2?'block':'none';}"
         "document.querySelectorAll('input[name=mode]').forEach(r=>r.addEventListener('change',upd));upd();</script>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Bridge"));
  });

  srv.on("/bridge", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    cfg.bridgeMode = constrain(srv.arg("mode").toInt(), 0, 2);
    String dn = srv.arg("devname"); dn.trim();
    if (dn.length() == 0) dn = "meshbridge-node";
    strlcpy(cfg.deviceName, dn.c_str(), sizeof(cfg.deviceName));
    strlcpy(cfg.bridgeHost, srv.arg("host").c_str(), sizeof(cfg.bridgeHost));
    remoteLoraAllow          = srv.hasArg("rlora");
    cfg.bridgePort           = constrain(srv.arg("port").toInt(),     1,    65535);
    cfg.bridgeListenPort     = constrain(srv.arg("srvport").toInt(),  1,    65535);
    cfg.loopDetectCacheSize  = constrain(srv.arg("lpcache").toInt(),  8,      256);
    cfg.loopDetectThreshold  = constrain(srv.arg("lpthresh").toInt(), 2,       10);
    cfg.loopDetectWindowMs   = constrain(srv.arg("lpwindow").toInt(), 1000, 30000);
    cfg.loopDetectConsecHops = constrain(srv.arg("lpconsec").toInt(), 2,        8);
    cfg.payloadDedupWindowMs  = constrain(srv.arg("pddwindow").toInt(), 1000, 60000);
    cfg.payloadDedupThreshold = constrain(srv.arg("pddthresh").toInt(), 2,       10);
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; Bridge saved.</div><a class='back' href='/bridge'>&larr; Back</a>",
      cfg.deviceName, "Bridge"));
    cb.onBridgeChange();
  });

  // GET /system
  srv.on("/system", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("System", "");
    b += "<form method='POST' action='/system'><div class='grid-2'>"
         "<div class='panel'><div class='panel-title'>LED</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='leden'" + chk(cfg.ledEnable) + ">"
         "<span>Enable LED (GPIO 35, active HIGH)</span></div>"
         "<label>LED mode</label><select name='ledmode'>" +
         selopt(cfg.ledMode, 0, "0 - off") +
         selopt(cfg.ledMode, 1, "1 - LoRa RX") +
         selopt(cfg.ledMode, 2, "2 - LoRa TX") +
         selopt(cfg.ledMode, 3, "3 - LoRa RX + TX") +
         selopt(cfg.ledMode, 4, "4 - TCP RX") +
         selopt(cfg.ledMode, 5, "5 - TCP TX") +
         selopt(cfg.ledMode, 6, "6 - TCP RX + TX") +
         "</select>"
         "<label>Blink duration (ms)</label>"
         "<input type='number' name='ledblink' min='10' max='5000'" + vali(cfg.ledBlinkMs) + ">"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Display</div><div class='panel-body'>"
         "<label>Auto-off (seconds, 0 = always on)</label>"
         "<input type='number' name='dispto' min='0' max='3600'" + vali(cfg.displayTimeout) + ">"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Duty Cycle</div><div class='panel-body'>"
         "<label>Limit (%, 0 = disabled)</label>"
         "<input type='text' name='duty'" + valn(cfg.dutyCycleMaxPct, 1) + ">"
         "<div class='toggle' style='margin-top:12px'><input type='checkbox' name='lshed'" + chk(loadShedding) + ">"
         "<span>Load shedding</span></div>"
         "<p class='hint'>Used duty cycle budget from which packets are no longer sent: 50% ADVERT, REQ, CTRL, TRACE and undefined types (0x0C-0x0E); 75% RESP, ANON, RAW; 90% GRP_TXT, GRP_DATA. TXT, ACK, PATH and MULTI are sent until the budget is exhausted. Only active with a duty cycle limit.</p>"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Watchdog</div><div class='panel-body'>"
         "<label>Timeout (seconds, 10-300)</label>"
         "<input type='number' name='wdt' min='10' max='300'" + vali(cfg.wdtTimeoutS) + ">"
         "</div></div></div>"
         "<button type='submit' class='btn'>Save</button></form>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "System"));
  });

  srv.on("/system", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    cfg.ledEnable       = srv.hasArg("leden");
    cfg.ledMode         = constrain((int)srv.arg("ledmode").toInt(),  0,    6);
    cfg.ledBlinkMs      = constrain((int)srv.arg("ledblink").toInt(), 10, 5000);
    cfg.displayTimeout  = max(0, (int)srv.arg("dispto").toInt());
    cfg.dutyCycleMaxPct = srv.arg("duty").toFloat();
    loadShedding        = srv.hasArg("lshed");
    cfg.wdtTimeoutS     = constrain(srv.arg("wdt").toInt(), 10, 300);
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; System saved.</div><a class='back' href='/system'>&larr; Back</a>",
      cfg.deviceName, "System"));
    cb.onSystemChange();
  });

  // GET /airtime  (?p=boot: since boot, otherwise last hour)
  srv.on("/airtime", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    bool boot = srv.arg("p") == "boot";
    // Display order and colours grouped by packet kind: advert, group/raw, direct, ack/path, other
    static const uint8_t order[16] = { 4, 5, 6, 15, 2, 0, 1, 7, 3, 8, 10, 9, 11, 12, 13, 14 };
    // Colour per payload type (index = type)
    static const char* const color[16] = {
      "#4ade80", "#86efac", "#16a34a", "#a855f7", "#e0912f", "#3b82f6", "#93c5fd", "#bbf7d0",
      "#c084fc", "#9ca3af", "#e9d5ff", "#6b7280", "#d1d5db", "#d1d5db", "#d1d5db", "#1d4ed8" };
    auto typeName = [](uint8_t t) {
      const char* n = mcTypeName(t);
      return strcmp(n, "?") == 0 ? String("0x") + String(t, HEX) : String(n);
    };
    float cnt[16], ms[16], totCnt = 0, totMs = 0;
    for (uint8_t t = 0; t < 16; t++) {
      cnt[t] = airtimeStat(AIRTIME_TX_COUNT, t, boot);
      ms[t]  = airtimeStat(AIRTIME_TX_MS, t, boot);
      totCnt += cnt[t];
      totMs  += ms[t];
    }
    auto bar = [&](const float* v, float tot) {
      String s = "<div class='bar'>";
      for (uint8_t i = 0; i < 16; i++) {
        uint8_t t = order[i];
        if (v[t] <= 0.0f || tot <= 0.0f) continue;
        s += String("<div title='") + typeName(t) + "' style='width:" + String(v[t] / tot * 100.0f, 2) +
             "%;background:" + color[t] + "'></div>";
      }
      return s + "</div>";
    };
    auto dropped = [&](uint8_t kind) {
      String s;
      for (uint8_t i = 0; i < 16; i++) {
        uint8_t t = order[i];
        int n = (int)(airtimeStat(kind, t, boot) + 0.5f);
        if (n <= 0) continue;
        if (s.length() > 0) s += ", ";
        s += typeName(t) + " " + n;
      }
      return s.length() > 0 ? s : String("none");
    };
    const char* period = boot ? "since boot" : "last hour";

    String b = pageHead("Airtime", (String("LoRa TX by packet type &middot; ") + period).c_str());
    b += String("<div class='toolbar'>"
                "<a class='btn") + (boot ? " btn-secondary" : "") + "' href='/airtime'>Last hour</a>"
         "<a class='btn" + (boot ? "" : " btn-secondary") + "' href='/airtime?p=boot'>Since boot</a></div>";

    // Duty cycle budget (only with a duty cycle limit)
    if (cfg.dutyCycleMaxPct > 0.0f) {
      float used = dutyBudgetUsedPct();
      b += "<div class='panel'><div class='panel-title'>Duty cycle budget</div><div class='panel-body'>"
           "<div class='barlbl'>Budget used: " + String(used, 0) + " % &middot; TX last hour: " +
           String(dutyGetPct(), 1) + " % of " + String(cfg.dutyCycleMaxPct, 1) + " % limit</div>"
           "<div class='budget'><div class='fill' style='width:" + String(used, 1) + "%'></div>";
      if (loadShedding) {
        const int stage[3]       = { LOAD_SHED_STAGE1_PCT, LOAD_SHED_STAGE2_PCT, LOAD_SHED_STAGE3_PCT };
        const char* stageTypes[3] = { "ADVERT, REQ, CTRL, TRACE", "RESP, ANON, RAW", "GRP" };
        for (int i = 0; i < 3; i++)
          b += "<div class='mk s" + String(i + 1) + "' style='left:" + String(stage[i]) + "%'></div>";
        b += "</div><div class='mkl'>";
        for (int i = 0; i < 3; i++)
          b += "<span class='s" + String(i + 1) + "' style='left:" + String(stage[i]) + "%'>" + String(stage[i]) +
               " %</span>";
        b += "</div><div class='chips'><span>Dropped from</span>";
        for (int i = 0; i < 3; i++)
          b += "<span><span class='sw' style='background:var(--shed" + String(i + 1) + ")'></span><b>" +
               String(stage[i]) + " %</b> " + stageTypes[i] + "</span>";
        b += "</div>";
      } else {
        b += "</div>";
      }
      b += "</div></div>";
    }

    // Transmitted packets
    b += String("<div class='panel'><div class='panel-title'>Transmitted packets (") + period +
         ")</div><div class='panel-body'>";
    if (totCnt < 0.5f) {
      b += "<p class='hint'>No transmissions yet.</p>";
    } else {
      b += "<div class='barlbl'>Airtime share</div>" + bar(ms, totMs);
      b += "<div class='barlbl'>Packet count share</div>" + bar(cnt, totCnt);
      b += "<table class='leg'><tr><th>Type</th><th>Packets</th><th>Airtime</th><th>Share</th></tr>";
      for (uint8_t i = 0; i < 16; i++) {
        uint8_t t = order[i];
        if (cnt[t] <= 0.0f) continue;
        b += String("<tr><td><span class='sw' style='background:") + color[t] + "'></span>" + typeName(t) +
             "</td><td>" + (int)(cnt[t] + 0.5f) + "</td><td>" + String(ms[t] / 1000.0f, 1) + " s</td><td>" +
             String(totMs > 0.0f ? ms[t] / totMs * 100.0f : 0.0f, 1) + " %</td></tr>";
      }
      b += String("<tr><td><b>Total</b></td><td>") + (int)(totCnt + 0.5f) + "</td><td>" +
           String(totMs / 1000.0f, 1) + " s</td><td>100 %</td></tr></table>";
    }
    if (loadShedding) b += "<p class='hint'>Dropped by load shedding: " + dropped(AIRTIME_SHED) + "</p>";
    if (cfg.dutyCycleMaxPct > 0.0f)
      b += "<p class='hint'>Blocked by duty cycle limit: " + dropped(AIRTIME_BLOCKED) + "</p>";
    b += "</div></div>";
    b += "<script>setTimeout(()=>location.reload(),30000);</script>";

    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Airtime"));
  });

  // GET /filter
  srv.on("/filter", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("Receive filter", "");
    b += "<form method='POST' action='/filter'><div class='grid-2'>"
         "<div class='panel'><div class='panel-title'>RX filter</div><div class='panel-body'>"
         "<label>Max hops (0 = disabled)</label>"
         "<input type='number' name='maxhops' min='0' max='255'" + vali(cfg.filterMaxHops) + ">"
         "<div class='row'>"
         "<div><label>Min RSSI dBm</label><input type='number' name='minrssi' min='-140' max='0'" + vali(cfg.filterMinRssi) + "></div>"
         "<div><label>Max RSSI dBm</label><input type='number' name='maxrssi' min='-140' max='0'" + vali(cfg.filterMaxRssi) + "></div>"
         "</div>"
         "<label>Min SNR dB (-999 = disabled)</label>"
         "<input type='number' name='minsnr' min='-999' max='50'" + vali(cfg.filterMinSnr) + ">"
         "<p class='hint'>RSSI: &gt;-85 good &middot; &gt;-100 fair &middot; &gt;-115 weak<br>"
         "SNR: &gt;+5 good &middot; 0 marginal &middot; &lt;-10 bad (SF8 ~-10 dB)</p>"
         "<div class='toggle' style='margin-top:12px'><input type='checkbox' name='fblkunk'" + chk(filterUnknownType) + ">"
         "<span>Block payload types not defined by MeshCore (0x0C&ndash;0x0E)</span></div>"
         "<label>Min path hash size</label><select name='fhashmin'>" +
         selopt(filterMinHashSize, 1, "1 byte (off)") +
         selopt(filterMinHashSize, 2, "2 bytes") +
         selopt(filterMinHashSize, 3, "3 bytes") +
         "</select>"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>ADVERT-Filter</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='fblkzero'" + chk(cfg.filterBlockZerohopAdvert) + ">"
         "<span>Block zero-hop ADVERTs (hop_count = 0)</span></div>"
         "<label>ADVERT Max hops (0 = disabled)</label>"
         "<input type='number' name='fadmaxhops' min='0' max='255'" + vali(cfg.filterAdvertMaxHops) + ">"
         "<p class='hint' style='margin-top:8px'>Block node types:</p>"
         "<div class='toggle'><input type='checkbox' name='fblkchat'" + chk(cfg.filterBlockAdvertChat) + "><span>Chat</span></div>"
         "<div class='toggle'><input type='checkbox' name='fblkrep'" + chk(cfg.filterBlockAdvertRepeater) + "><span>Repeater</span></div>"
         "<div class='toggle'><input type='checkbox' name='fblkroom'" + chk(cfg.filterBlockAdvertRoom) + "><span>Room</span></div>"
         "<div class='toggle'><input type='checkbox' name='fblksens'" + chk(cfg.filterBlockAdvertSensor) + "><span>Sensor</span></div>"
         "</div></div></div>"
         "<div class='panel'><div class='panel-title'>Scope filter</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='fscopegrp'" + chk(cfg.filterRequireScopeGrp) + ">"
         "<span>Block GRP_TXT &amp; GRP_DATA without transport scope</span></div>"
         "<p class='hint'>Only group messages with a transport scope (region) are forwarded.</p>"
         "<label>Allowed scopes (comma separated, max. 8, empty = all)</label>"
         "<input type='text' name='scopes' maxlength='" + String(FLT_LIST_STR_MAX) + "'" + val(scopeListStr.c_str()) + ">"
         "</div></div>"
         "<div class='panel'><div class='panel-title'>Group filter</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='gblkpub'" + chk(grpBlockPublic) + ">"
         "<span>Block public channel</span></div>"
         "<div class='toggle'><input type='checkbox' name='gblkoth'" + chk(grpBlockOther) + ">"
         "<span>Block other groups (private or not listed)</span></div>"
         "<label>Hashtag channels (comma separated, max. 8)</label>"
         "<input type='text' name='hashtags' maxlength='" + String(FLT_LIST_STR_MAX) + "'" + val(hashtagListStr.c_str()) + ">"
         "</div></div>"
         "<button type='submit' class='btn'>Save</button></form>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Filter"));
  });

  srv.on("/filter", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    cfg.filterMaxHops = constrain((int)srv.arg("maxhops").toInt(),   0,  255);
    cfg.filterMinRssi = constrain((int)srv.arg("minrssi").toInt(), -140,   0);
    cfg.filterMaxRssi = constrain((int)srv.arg("maxrssi").toInt(), -140,   0);
    cfg.filterMinSnr  = constrain((int)srv.arg("minsnr").toInt(),  -999,  50);
    cfg.filterBlockZerohopAdvert  = srv.hasArg("fblkzero");
    cfg.filterAdvertMaxHops       = constrain((int)srv.arg("fadmaxhops").toInt(), 0, 255);
    cfg.filterBlockAdvertChat     = srv.hasArg("fblkchat");
    cfg.filterBlockAdvertRepeater = srv.hasArg("fblkrep");
    cfg.filterBlockAdvertRoom     = srv.hasArg("fblkroom");
    cfg.filterBlockAdvertSensor   = srv.hasArg("fblksens");
    cfg.filterRequireScopeGrp     = srv.hasArg("fscopegrp");
    filterUnknownType             = srv.hasArg("fblkunk");
    filterMinHashSize             = constrain((int)srv.arg("fhashmin").toInt(), 1, 3);
    grpBlockPublic                = srv.hasArg("gblkpub");
    grpBlockOther                 = srv.hasArg("gblkoth");
    scopeListStr                  = srv.arg("scopes");
    hashtagListStr                = srv.arg("hashtags");
    applyNameLists();
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; Filter saved.</div><a class='back' href='/filter'>&larr; Back</a>",
      cfg.deviceName, "Filter"));
  });

  // GET /auth
  srv.on("/auth", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("Web authentication", "");
    b += "<form method='POST' action='/auth'>"
         "<div class='panel'><div class='panel-title'>Basic Auth</div><div class='panel-body'>"
         "<div class='toggle'><input type='checkbox' name='authen'" + chk(cfg.webAuthEnable) + ">"
         "<span>Enable Basic Auth</span></div>"
         "<p class='hint' style='margin-top:8px'>The username is always: <strong>admin</strong></p>"
         "<label>Password</label><input type='password' name='authpass'" + val(cfg.webAuthPass) + ">"
         "<p class='hint'>Default: meshbridge</p>"
         "</div></div>"
         "<button type='submit' class='btn'>Save</button></form>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Auth"));
  });

  srv.on("/auth", HTTP_POST, [&srv, &cfg, &cb]() {
    if (!checkAuth(srv, cfg)) return;
    cfg.webAuthEnable = srv.hasArg("authen");
    String p = srv.arg("authpass"); p.trim();
    if (p.length() > 0)
      strlcpy(cfg.webAuthPass, p.c_str(), sizeof(cfg.webAuthPass));
    cb.onSave();
    srv.send(200, "text/html", htmlPage(
      "<div class='ok'>&#10003; Auth saved.</div><a class='back' href='/auth'>&larr; Back</a>",
      cfg.deviceName, "Auth"));
  });

  // GET /messages
  srv.on("/messages", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("Channel messages", "");
    b += "<div class='panel'>"
         "<div class='panel-body' style='padding:0'><div id='msgbox'><div class='msgcard msgmeta'>Loading...</div></div></div>"
         "</div>"
         "<script>"
         // Message text is untrusted: build the DOM with textContent only, never innerHTML
         R"js(
var mb=document.getElementById('msgbox');
function el(c,t){var d=document.createElement('div');d.className=c;if(t)d.textContent=t;return d;}
function card(l){
  var i=l.indexOf('\t'),m=l.slice(0,i),t=l.slice(i+1),k=t.indexOf(': '),x=el('msgtext');
  if(k>0){var s=document.createElement('strong');s.textContent=t.slice(0,k);x.append(s,t.slice(k));}
  else x.textContent=t;
  var c=el('msgcard');c.append(x,el('msgmeta',m));return c;
}
function f(){fetch('/msgdata').then(r=>r.text()).then(t=>{
  var L=t.split('\n').filter(Boolean);
  mb.replaceChildren(...(L.length?L.map(card):[el('msgcard msgmeta','No messages yet.')]));
}).catch(()=>{});}
f();setInterval(f,3000);
)js"
         "</script>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Messages"));
  });

  // GET /msgdata - one line per message "meta<TAB>text", newest first
  // (text never contains a tab: msgStoreGroup() replaces control characters)
  srv.on("/msgdata", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    extern PublicMsg msgBuf[];
    extern int msgHead, msgCount;
    String out = "";
    char line[MSG_TEXT_MAX + FLT_NAME_MAX + 80];
    for (int i = 0; i < msgCount; i++) {
      const PublicMsg &m = msgBuf[(msgHead - 1 - i + MSG_BUF_COUNT) % MSG_BUF_COUNT];
      uint32_t age = (millis() - m.rxMs) / 1000;
      char ageStr[12];
      if (age < 60)        snprintf(ageStr, sizeof(ageStr), "%lus", (unsigned long)age);
      else if (age < 3600) snprintf(ageStr, sizeof(ageStr), "%lum", (unsigned long)(age / 60));
      else                 snprintf(ageStr, sizeof(ageStr), "%luh", (unsigned long)(age / 3600));
      if (m.src & MSG_SRC_LORA)
        snprintf(line, sizeof(line), "%s ago · %s · RSSI %d · SNR %.1f · hops %d · %s\t%s\n", ageStr,
                 (m.src & MSG_SRC_TCP) ? "LoRa + TCP" : "LoRa", m.rssi, m.snr, m.hops, m.chan, m.text);
      else
        snprintf(line, sizeof(line), "%s ago · TCP · hops %d · %s\t%s\n", ageStr, m.hops, m.chan, m.text);
      out += line;
    }
    srv.send(200, "text/plain", out);
  });

  // GET /log
  srv.on("/log", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    String b = pageHead("Log", "");
    b += "<div class='panel'><div class='panel-title'><span>Output</span>"
         "<div class='toolbar' style='margin:0'>"
         "<button onclick='clearLog()' class='btn btn-danger'>&#128465; Clear</button>"
         "<button onclick='copyLog(this)' class='btn btn-secondary'>&#128203; Copy</button>"
         "<label class='toggle' style='margin:0'><input type='checkbox' id='autoscroll' checked><span>Auto-Scroll</span></label>"
         "</div></div>"
         "<div class='panel-body' style='padding:0'><div id='logbox' style='border:none'>Loading...</div></div>"
         "</div>"
         "<script>"
         "var lb=document.getElementById('logbox');var as=document.getElementById('autoscroll');"
         "function f(){fetch('/logdata').then(r=>r.text()).then(t=>{lb.textContent=t;if(as.checked)lb.scrollTop=lb.scrollHeight;}).catch(()=>{});}"
         "f();setInterval(f,2000);"
         "function clearLog(){if(!confirm('Clear log?'))return;fetch('/logclear',{method:'POST'}).then(()=>{lb.textContent='';});}"
         // The frontend is served over plain HTTP, where navigator.clipboard is not available:
         // copy via a hidden textarea and execCommand instead
         "function copyLog(btn){var a=document.createElement('textarea');a.value=lb.textContent;a.style.position='fixed';a.style.opacity='0';"
         "document.body.appendChild(a);a.select();var ok=false;try{ok=document.execCommand('copy');}catch(e){}a.remove();"
         "if(ok){btn.classList.add('btn-done');setTimeout(()=>btn.classList.remove('btn-done'),1500);}}"
         "</script>";
    srv.send(200, "text/html", htmlPage(b, cfg.deviceName, "Log"));
  });

  srv.on("/logdata", HTTP_GET, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    extern char logBuf[];
    extern int  logHead, logTail;
    String out = "";
    int i = logTail;
    while (i != logHead) { out += logBuf[i]; i = (i + 1) % 4096; }
    srv.send(200, "text/plain", out);
  });

  // POST /logclear
  srv.on("/logclear", HTTP_POST, [&srv, &cfg]() {
    if (!checkAuth(srv, cfg)) return;
    extern char logBuf[];
    extern int  logHead, logTail;
    logHead = 0; logTail = 0;
    logBuf[0] = 0;
    srv.send(200, "text/plain", "ok");
  });
}
