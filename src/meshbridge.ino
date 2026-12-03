// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

/*
 * MESHBridge Firmware
 *
 * Supported hardware:
 *   BOARD_HELTEC_V3  – Heltec WiFi LoRa 32 V3.1 / V3.2  (ESP32-S3 + SX1262, OLED, button)
 *   BOARD_HELTEC_V4  – Heltec WiFi LoRa 32 V4, 868 MHz  (ESP32-S3 + SX1262 + PA/LNA,
 *                      OLED, button)
 *   BOARD_XIAO_S3    – Seeed XIAO ESP32S3 + Wio-SX1262  (no display, no button)
 *
 * Build    : Arduino IDE 2.x (ESP32 Arduino Core 3.x) or PlatformIO
 *            (see platformio.ini, envs heltec_v3 / heltec_v4 / xiao_s3)
 * Pins/Board-Settings: src/variants/<board>/board.h (one variant per board)
 * Libraries: Adafruit SSD1306 + GFX (Heltec only), RadioLib, Preferences, esp_task_wdt
 *
 * ┌─────────────────────────────────────────────────────────────────────┐
 * │  Select board:                                                     │
 * │   - PlatformIO : per env (sets -DBOARD_xxx automatically)          │
 * │   - Arduino IDE: uncomment exactly one of the lines below:         │
 * │       #define BOARD_HELTEC_V3                                      │
 * │       #define BOARD_HELTEC_V4                                      │
 * │       #define BOARD_XIAO_S3                                        │
 * └─────────────────────────────────────────────────────────────────────┘
 */

// ═══════════════════════════════════════════════════════════════════════
//  BOARD SELECTION  ← change here (Arduino IDE only; PlatformIO sets it via build flag)
// ═══════════════════════════════════════════════════════════════════════
#if !defined(BOARD_HELTEC_V3) && !defined(BOARD_HELTEC_V4) && !defined(BOARD_XIAO_S3)
#define BOARD_HELTEC_V3
// #define BOARD_HELTEC_V4
// #define BOARD_XIAO_S3
#endif

// ─── Validation ─────────────────────────────────────────────────────────────
#if (defined(BOARD_HELTEC_V3) + defined(BOARD_HELTEC_V4) + defined(BOARD_XIAO_S3)) > 1
#error "Define only one board at a time: BOARD_HELTEC_V3, BOARD_HELTEC_V4 or BOARD_XIAO_S3"
#endif

// ═══════════════════════════════════════════════════════════════════════
//  BOARD-SPECIFIC PIN DEFINITIONS
// ═══════════════════════════════════════════════════════════════════════

#if defined(BOARD_HELTEC_V3)
#include "variants/heltec_v3/board.h"
#elif defined(BOARD_HELTEC_V4)
#include "variants/heltec_v4/board.h"
#elif defined(BOARD_XIAO_S3)
#include "variants/xiao_s3/board.h"
#endif

// ─── TCP bridge frame types ───────────────────────────────────────────────────
#define FRAME_TYPE_LORA           0x01
#define FRAME_TYPE_CONTROL        0x02
#define FRAME_TYPE_HEARTBEAT      0x03
#define FRAME_MAX                 256

#define CTRL_CMD_SET_FILTER       0x01
#define CTRL_CMD_SET_LORA         0x02
#define CTRL_CMD_CLIENT_HELLO     0x10
#define CLIENT_HELLO_VERSION      0x01

// ─── MeshCore packet header ────────────────────────────────────────────────────
#define MC_ROUTE_MASK             0x03
#define MC_PAYLOAD_TYPE_SHIFT     2
#define MC_PAYLOAD_TYPE_MASK      0x0F
#define MC_VERSION_SHIFT          6
#define MC_MAX_PATH_SIZE          64  // MeshCore MAX_PATH_SIZE
#define MC_MAX_PAYLOAD            184 // MeshCore MAX_PACKET_PAYLOAD
#define MC_ROUTE_TRANSPORT_FLOOD  0x00
#define MC_ROUTE_FLOOD            0x01
#define MC_ROUTE_DIRECT           0x02
#define MC_ROUTE_TRANSPORT_DIRECT 0x03
#define MC_PAYLOAD_REQ            0x00
#define MC_PAYLOAD_RESP           0x01
#define MC_PAYLOAD_TXT_MSG        0x02
#define MC_PAYLOAD_ACK            0x03
#define MC_PAYLOAD_ADVERT         0x04
#define MC_PAYLOAD_GRP_TXT        0x05
#define MC_PAYLOAD_GRP_DATA       0x06
#define MC_PAYLOAD_ANON_REQ       0x07
#define MC_PAYLOAD_PATH           0x08
#define MC_PAYLOAD_TRACE          0x09
#define MC_PAYLOAD_MULTIPART      0x0A
#define MC_PAYLOAD_CONTROL        0x0B
#define MC_PAYLOAD_RAW_CUSTOM     0x0F
#define MC_PATH_HASH_SIZE(b)      (((b) >> 6) + 1)
#define MC_PATH_HOP_COUNT(b)      ((b) & 63)
#define MC_ADVERT_PUBKEY_OFFSET   0
#define LOG_HEX_BYTES             24 // bytes logged for packets of unknown payload type

// MeshCore public channel: well-known 16-byte PSK (base64 "izOH6cXN6mrJ5e26oRXNcg==").
// Channel hash = first byte of SHA-256(PSK). GRP_TXT payload: [hash 1B][MAC 2B][AES-128-ECB data].
#define MC_GRP_HDR_LEN            3
#define MC_PUBLIC_GRP_HASH        0x11

// ─── Timing ───────────────────────────────────────────────────────────────────
#define LONG_PRESS_MS             3000
#define TCP_RECONNECT_BASE_MS     5000
#define TCP_RECONNECT_MAX_MS      300000
#define TCP_RECONNECT_FACTOR      2
#define HEARTBEAT_INTERVAL_MS     30000
#define HEARTBEAT_TIMEOUT_MS      75000
#define HEARTBEAT_LEN             23
#define WIFI_CONNECT_TIMEOUT_MS   10000
#define TX_RX_TURNAROUND_MS       5
#define DUTY_WINDOW_MS            3600000UL
#define DUTY_EST_PACKET_LEN       255 // MeshCore MAX_TRANS_UNIT
#define DUTY_MIN_RESERVE_MS       100
// Load shedding: used budget % from which a stage of packet types is skipped (see loadShedSkip())
#define LOAD_SHED_STAGE1_PCT      50 // ADVERT, REQ, CONTROL, TRACE, types 0x0C-0x0E
#define LOAD_SHED_STAGE2_PCT      75 // RESP, ANON_REQ, RAW_CUSTOM
#define LOAD_SHED_STAGE3_PCT      90 // GRP_TXT, GRP_DATA

// ─── Includes ────────────────────────────────────────────────────────────────
#include <Arduino.h>
#include <Preferences.h>
#include <RadioLib.h>
#include <SPI.h>
#include <WebServer.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <esp_task_wdt.h>
#include <mbedtls/aes.h>
#include <mbedtls/md.h>

#ifdef HAS_DISPLAY
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#define OLED_WIDTH  128
#define OLED_HEIGHT 64
#define OLED_ADDR   0x3C
#endif

#include "config.h"
#include "web_frontend.h"

// ─── Objects ─────────────────────────────────────────────────────────────────
Preferences prefs;
SPIClass loraSPI(SPI_BUS);

// readRegister/writeRegister are protected in RadioLib – make them accessible via a
// subclass, as MeshCore does (CustomSX1262).
class MeshSX1262 : public SX1262 {
public:
  MeshSX1262(Module* mod) : SX1262(mod) {}
  void rxPatch() { // Register 0x8B5 |= 1 (better RX, Heltec V4)
    uint8_t r = 0;
    readRegister(0x8B5, &r, 1);
    r |= 0x01;
    writeRegister(0x8B5, &r, 1);
  }
};

MeshSX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_RST, LORA_BUSY, loraSPI);
WebServer webServer(80);
WiFiClient tcpClient;
bool loraSpiReady = false;
bool loraInitialized = false;

#ifdef HAS_DISPLAY
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, PIN_OLED_RST);
#endif

WebCallbacks webCb;
Settings cfg;

// Allow the server to change SF/CR/BW via SET_LORA. Stored in its own NVS key ("rlora"),
// not in Settings, so existing stored settings stay valid. Default: false.
bool remoteLoraAllow = false;

// Skip low-priority packets when the duty cycle budget runs low. Stored in its own
// NVS key ("lshed"), not in Settings, so existing stored settings stay valid. Default: false.
bool loadShedding = false;

// Block payload types not defined by MeshCore (0x0C-0x0E) in the LoRa receive path. Stored in its
// own NVS key ("funknown"), not in Settings, so existing stored settings stay valid. Default: false.
bool filterUnknownType = false;

// Minimum path hash size (1-3 bytes) for flood packets in the LoRa receive path. 1 = filter off.
// Stored in its own NVS key ("fhashmin"), not in Settings, so existing stored settings stay valid.
uint8_t filterMinHashSize = 1;

// Scope whitelist and group filter (/filter page). Stored in their own NVS keys ("scopes",
// "hashtags", "gblkpub", "gblkoth"), not in Settings, so existing stored settings stay valid.
// The lists are comma-separated names ("#de,#hamburg"); empty list = filter off.
String scopeListStr = "";
String hashtagListStr = "";
bool grpBlockPublic = false; // block the public channel
bool grpBlockOther = false;  // block group channels that are neither public nor in the hashtag list

// ─── Runtime State ────────────────────────────────────────────────────────────
#ifdef HAS_DISPLAY
bool displayOn = true;
uint32_t displayOnAt = 0;
#endif
volatile bool loraReceived = false;
String loraLastInfo = "";
int loraLastRSSI = 0;
float loraLastSNR = 0.0f;

#ifdef HAS_BUTTON
bool btnHeld = false;
uint32_t btnPressedAt = 0;
#endif

uint32_t ledOffAt = 0;

enum DeferredAction { DEFER_NONE = 0, DEFER_WIFI = 1, DEFER_LORA = 2, DEFER_BRIDGE = 3, DEFER_SYSTEM = 4 };
volatile DeferredAction deferredAction = DEFER_NONE;

// TCP Bridge Client State
uint8_t rxBuf[FRAME_MAX + 3];
uint16_t rxLen = 0;
uint16_t rxExpect = 0;
uint8_t rxType = 0;
uint32_t lastReconnectMs = 0;
uint32_t tcpReconnectMs = TCP_RECONNECT_BASE_MS;
uint32_t lastHbSentMs = 0;
uint32_t lastHbRecvMs = 0;

// TCP Bridge Server State
WiFiServer* bridgeServer = nullptr;
WiFiClient srvClient;
uint8_t srvRxBuf[FRAME_MAX + 3];
uint16_t srvRxLen = 0;
uint16_t srvRxExpect = 0;
uint8_t srvRxType = 0;
uint32_t srvLastHbSentMs = 0;
uint32_t srvLastHbRecvMs = 0;
char srvClientName[16] = "";

// Loop-Detection
#define LOOP_CACHE_MAX 256
struct LoopEntry {
  uint32_t hash;
  uint32_t firstSeen;
  uint32_t lastSeen;
  uint8_t count;
};
static LoopEntry loopRxCache[LOOP_CACHE_MAX];
static int loopRxIdx = 0;
static LoopEntry loopTxCache[LOOP_CACHE_MAX];
static int loopTxIdx = 0;
static LoopEntry payloadRxCache[LOOP_CACHE_MAX]; // Payload-Dedup: LoRa→TCP
static int payloadRxIdx = 0;
static LoopEntry payloadTxCache[LOOP_CACHE_MAX]; // Payload-Dedup: TCP→LoRa
static int payloadTxIdx = 0;

// Filter (can be overridden via server control frame)
// read directly from cfg.filter*

// Duty Cycle
uint32_t dutyTxStart = 0;
uint32_t dutyBudgetMs = 0;
uint32_t dutyLastUpdateMs = 0;
uint32_t dutyCurMs = 0;  // measured TX time in the current window (display only)
uint32_t dutyPrevMs = 0; // measured TX time in the previous window (display only)
uint32_t dutyWindowStart = 0;

// Airtime statistics per payload type (display only). "cur"/"prev" follow the
// duty cycle display window, "boot" counts since start.
#define MC_PAYLOAD_TYPES 16
struct TxStats {
  uint32_t cur[MC_PAYLOAD_TYPES];
  uint32_t prev[MC_PAYLOAD_TYPES];
  uint32_t boot[MC_PAYLOAD_TYPES];
};
TxStats statTxCount;
TxStats statTxMs;
TxStats statShed;
TxStats statBlocked;

// Watchdog
uint32_t lastWdtResetMs = 0;

// Log ring buffer
#define LOG_BUF 4096
char logBuf[LOG_BUF];
int logHead = 0, logTail = 0;

// Channel messages: public + hashtag list (ring buffer, newest entry at msgHead - 1)
PublicMsg msgBuf[MSG_BUF_COUNT];
int msgHead = 0, msgCount = 0;

// ─── MeshCore packet info ──────────────────────────────────────────────────────
struct McPacketInfo {
  uint8_t route_type;
  uint8_t payload_type;
  uint8_t path_len;
  uint8_t src_hash;
  uint8_t dst_hash;
  bool src_is_forwarder;
  uint16_t payload_offset;
  uint16_t transport_code;
  uint8_t next_hash;    // DIRECT: first path entry = next hop
  uint8_t hash_size;    // bytes per path entry (1-3)
  uint8_t hop_entry[3]; // full path entry: FLOOD last forwarder, DIRECT next hop
};

// Scope or channel with its key. Hashtag scopes and channels: key = first 16 bytes of SHA-256("#name").
struct NamedKey {
  char name[FLT_NAME_MAX];
  uint8_t key[16];
  uint8_t hash; // channel hash = first byte of SHA-256(key)
};
NamedKey scopeKeys[FLT_LIST_MAX], hashtagKeys[FLT_LIST_MAX];
int scopeKeyCount = 0, hashtagKeyCount = 0;

// ─── Forward Declarations ────────────────────────────────────────────────────
void loadSettings();
void saveSettings();
void applyNameLists();
void applyDefaults();
void startWiFi();
void setupLoRa();
void loopLoRa();
void logLine(const String& s);
void ledBlink(int mode);
void ledLoop();
void tcpClientConnect();
void tcpLoop();
void tcpSendFrame(uint8_t type, const uint8_t* data, uint16_t len);
uint16_t buildHeartbeat(uint8_t* buf);
void sendHeartbeat();
void sendClientHello();
void handleControlFrame(const uint8_t* buf, uint16_t len);
void handleHeartbeat(const uint8_t* buf, uint16_t len);
void serverBegin();
void serverStop();
void serverLoop();
void srvSendFrame(uint8_t type, const uint8_t* data, uint16_t len);
uint32_t crc32buf(const uint8_t* data, int len);
bool loopDetectCheck(LoopEntry* cache, int& idx, const uint8_t* data, int len);
bool payloadDedupCheck(LoopEntry* cache, int& idx, const uint8_t* buf, int len, const McPacketInfo& info);
bool checkConsecHops(const uint8_t* buf, int len, const McPacketInfo& info, const uint8_t** out_entry);
void hashHex(const uint8_t* p, uint8_t size, char* out);
McPacketInfo parseMcPacket(const uint8_t* buf, int len);
const char* mcRouteName(uint8_t rt);
const char* mcTypeName(uint8_t pt);
void mcAddrStr(const McPacketInfo& info, char* out, int out_len);
void msgStoreGroup(const uint8_t* buf, int len, const McPacketInfo& info, const NamedKey& ch, float rssi,
                   float snr, uint8_t src);
float dutyGetPct();
bool dutyTxAllowed();
void dutyTxBegin();
void dutyTxEnd(uint8_t payloadType);
void statAdd(TxStats& s, uint8_t payloadType, uint32_t value);
#ifdef HAS_DISPLAY
void displayPower(bool on);
void updateDisplay();
#endif
#ifdef HAS_BUTTON
void handleButton();
void goDeepSleep();
#endif
void releaseHolds();

// ─────────────────────────────────────────────────────────────────────────────
//  Log helper
// ─────────────────────────────────────────────────────────────────────────────
void logLine(const String& s) {
  String line = s + "\n";
  Serial.print(line);
  for (char c : line) {
    logBuf[logHead] = c;
    logHead = (logHead + 1) % LOG_BUF;
    if (logHead == logTail) logTail = (logTail + 1) % LOG_BUF;
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  NVS
// ─────────────────────────────────────────────────────────────────────────────
void applyDefaults() {
  memcpy(&cfg, &DEFAULT_SETTINGS, sizeof(Settings));
  remoteLoraAllow = false;
  loadShedding = false;
  filterUnknownType = false;
  filterMinHashSize = 1;
  scopeListStr = "";
  hashtagListStr = "";
  grpBlockPublic = false;
  grpBlockOther = false;
  applyNameLists();
}

void loadSettings() {
  applyDefaults();
  prefs.begin("cfg", true);
  size_t storedSize = prefs.getBytesLength("s");
  if (storedSize == sizeof(Settings)) {
    prefs.getBytes("s", &cfg, sizeof(cfg));
  } else if (storedSize > 0) {
    logLine(String("[NVS] Size changed (") + storedSize + " -> " + sizeof(Settings) + ") – defaults loaded.");
  }
  remoteLoraAllow = prefs.getBool("rlora", false);
  loadShedding = prefs.getBool("lshed", false);
  filterUnknownType = prefs.getBool("funknown", false);
  filterMinHashSize = constrain(prefs.getUChar("fhashmin", 1), 1, 3);
  scopeListStr = prefs.getString("scopes", "");
  hashtagListStr = prefs.getString("hashtags", "");
  grpBlockPublic = prefs.getBool("gblkpub", false);
  grpBlockOther = prefs.getBool("gblkoth", false);
  applyNameLists();
  prefs.end();
}

void saveSettings() {
  prefs.begin("cfg", false);
  prefs.putBytes("s", &cfg, sizeof(cfg));
  prefs.putBool("rlora", remoteLoraAllow);
  prefs.putBool("lshed", loadShedding);
  prefs.putBool("funknown", filterUnknownType);
  prefs.putUChar("fhashmin", filterMinHashSize);
  prefs.putString("scopes", scopeListStr);
  prefs.putString("hashtags", hashtagListStr);
  prefs.putBool("gblkpub", grpBlockPublic);
  prefs.putBool("gblkoth", grpBlockOther);
  prefs.end();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Duty Cycle
// ─────────────────────────────────────────────────────────────────────────────
// Token bucket as in MeshCore's Dispatcher: the budget is the allowed share of
// the window, it refills continuously and is full after boot.
float dutyFactor() {
  return cfg.dutyCycleMaxPct / 100.0f;
}

uint32_t dutyMaxBudgetMs() {
  return (uint32_t)(DUTY_WINDOW_MS * dutyFactor());
}

void dutyUpdateBudget() {
  uint32_t now = millis();
  uint32_t refill = (uint32_t)((now - dutyLastUpdateMs) * dutyFactor());
  if (refill > 0) {
    dutyBudgetMs += refill;
    uint32_t maxBudget = dutyMaxBudgetMs();
    if (dutyBudgetMs > maxBudget) dutyBudgetMs = maxBudget;
    dutyLastUpdateMs = now;
  }
}

void dutyBegin() {
  dutyBudgetMs = dutyMaxBudgetMs();
  dutyLastUpdateMs = millis();
  dutyWindowStart = dutyLastUpdateMs;
}

void statRoll(TxStats& s, bool keep) {
  for (int i = 0; i < MC_PAYLOAD_TYPES; i++) {
    s.prev[i] = keep ? s.cur[i] : 0;
    s.cur[i] = 0;
  }
}

// Display only: moves the current window to the previous one once an hour has passed.
void dutyRollWindow() {
  uint32_t age = millis() - dutyWindowStart;
  if (age < DUTY_WINDOW_MS) return;
  bool keep = age < 2 * DUTY_WINDOW_MS;
  dutyPrevMs = keep ? dutyCurMs : 0;
  dutyCurMs = 0;
  statRoll(statTxCount, keep);
  statRoll(statTxMs, keep);
  statRoll(statShed, keep);
  statRoll(statBlocked, keep);
  dutyWindowStart += age - age % DUTY_WINDOW_MS;
}

void statAdd(TxStats& s, uint8_t payloadType, uint32_t value) {
  dutyRollWindow();
  uint8_t t = payloadType & (MC_PAYLOAD_TYPES - 1);
  s.cur[t] += value;
  s.boot[t] += value;
}

// Web frontend: value of one statistic for one payload type, either since boot
// or for approx. the last hour (current window plus share of the previous one).
float airtimeStat(uint8_t kind, uint8_t payloadType, bool sinceBoot) {
  TxStats* s = &statTxCount;
  if (kind == AIRTIME_TX_MS)
    s = &statTxMs;
  else if (kind == AIRTIME_SHED)
    s = &statShed;
  else if (kind == AIRTIME_BLOCKED)
    s = &statBlocked;
  uint8_t t = payloadType & (MC_PAYLOAD_TYPES - 1);
  if (sinceBoot) return (float)s->boot[t];
  dutyRollWindow();
  uint32_t elapsed = millis() - dutyWindowStart;
  return (float)s->cur[t] + (float)s->prev[t] * (float)(DUTY_WINDOW_MS - elapsed) / (float)DUTY_WINDOW_MS;
}

// Requires half the airtime of a max-size packet, but at least the reserve.
bool dutyTxAllowed() {
  dutyUpdateBudget();
  uint32_t needed = (uint32_t)(radio.getTimeOnAir(DUTY_EST_PACKET_LEN) / 1000) / 2;
  if (needed < DUTY_MIN_RESERVE_MS) needed = DUTY_MIN_RESERVE_MS;
  return dutyBudgetMs >= needed;
}

void dutyTxBegin() {
  dutyTxStart = millis();
}

void dutyTxEnd(uint8_t payloadType) {
  if (dutyTxStart == 0) return;
  uint32_t txMs = millis() - dutyTxStart;
  dutyTxStart = 0;
  dutyUpdateBudget();
  dutyBudgetMs = (txMs > dutyBudgetMs) ? 0 : dutyBudgetMs - txMs;
  dutyRollWindow();
  dutyCurMs += txMs;
  statAdd(statTxCount, payloadType, 1);
  statAdd(statTxMs, payloadType, txMs);
}

// Display only: measured TX time of approx. the last hour in percent
// (current window plus the remaining share of the previous window).
float dutyGetPct() {
  dutyRollWindow();
  uint32_t elapsed = millis() - dutyWindowStart;
  float prevShare = (float)dutyPrevMs * (float)(DUTY_WINDOW_MS - elapsed) / (float)DUTY_WINDOW_MS;
  return 100.0f * ((float)dutyCurMs + prevShare) / (float)DUTY_WINDOW_MS;
}

// Used share of the maximum budget in percent.
float dutyBudgetUsedPct() {
  dutyUpdateBudget();
  uint32_t maxBudget = dutyMaxBudgetMs();
  if (maxBudget == 0 || dutyBudgetMs >= maxBudget) return 0.0f;
  return 100.0f * (float)(maxBudget - dutyBudgetMs) / (float)maxBudget;
}

// Load shedding: true if this payload type must be skipped at the given used budget.
// TXT, ACK, PATH and MULTIPART are never skipped (sent until the budget is exhausted).
bool loadShedSkip(uint8_t payloadType, float usedPct) {
  switch (payloadType) {
  case MC_PAYLOAD_ADVERT:
  case MC_PAYLOAD_REQ:
  case MC_PAYLOAD_CONTROL:
  case MC_PAYLOAD_TRACE:
  case 0x0C: // payload types not defined by MeshCore
  case 0x0D:
  case 0x0E:
    return usedPct >= LOAD_SHED_STAGE1_PCT;
  case MC_PAYLOAD_RESP:
  case MC_PAYLOAD_ANON_REQ:
  case MC_PAYLOAD_RAW_CUSTOM:
    return usedPct >= LOAD_SHED_STAGE2_PCT;
  case MC_PAYLOAD_GRP_TXT:
  case MC_PAYLOAD_GRP_DATA:
    return usedPct >= LOAD_SHED_STAGE3_PCT;
  default:
    return false;
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  LED
// ─────────────────────────────────────────────────────────────────────────────
void ledBlink(int eventMode) {
  if (!cfg.ledEnable || cfg.ledMode == 0) return;
  bool trigger = (cfg.ledMode == eventMode) || (cfg.ledMode == 3 && eventMode <= 2) ||
                 (cfg.ledMode == 6 && eventMode >= 4);
  if (!trigger) return;
  digitalWrite(PIN_LED, LED_ACTIVE);
  ledOffAt = millis() + (uint32_t)cfg.ledBlinkMs;
}

void ledLoop() {
  if (ledOffAt && millis() >= ledOffAt) {
    digitalWrite(PIN_LED, LED_INACTIVE);
    ledOffAt = 0;
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  MeshCore packet parsing
// ─────────────────────────────────────────────────────────────────────────────
McPacketInfo parseMcPacket(const uint8_t* buf, int len) {
  McPacketInfo info = { 0, 0, 0, 0xFF, 0xFF, false, 0, 0, 0xFF, 1, { 0 } };
  if (len < 2) return info;
  uint8_t header = buf[0];
  info.route_type = header & MC_ROUTE_MASK;
  info.payload_type = (header >> MC_PAYLOAD_TYPE_SHIFT) & MC_PAYLOAD_TYPE_MASK;
  int pos = 1;
  if (info.route_type == MC_ROUTE_TRANSPORT_FLOOD || info.route_type == MC_ROUTE_TRANSPORT_DIRECT) {
    if (pos + 1 < len) info.transport_code = (uint16_t)buf[pos] | ((uint16_t)buf[pos + 1] << 8);
    pos += 4;
  }
  if (pos >= len) return info;
  uint8_t path_len_byte = buf[pos++];
  uint8_t hash_size = MC_PATH_HASH_SIZE(path_len_byte);
  uint8_t hop_count = MC_PATH_HOP_COUNT(path_len_byte);
  info.path_len = hop_count;
  info.hash_size = hash_size;
  if (hop_count > 0 && pos + (int)(hop_count * hash_size) <= len) {
    // FLOOD: the path grows, the last entry is the last forwarder.
    // DIRECT: the path holds the remaining route, the first entry is the next hop.
    int entry = pos;
    if (info.route_type == MC_ROUTE_DIRECT || info.route_type == MC_ROUTE_TRANSPORT_DIRECT) {
      info.next_hash = buf[pos];
    } else {
      entry = pos + (hop_count - 1) * hash_size;
      info.src_hash = buf[entry];
      info.src_is_forwarder = true;
    }
    memcpy(info.hop_entry, &buf[entry], hash_size < 3 ? hash_size : 3);
  }
  int payload_offset = pos + hop_count * hash_size;
  info.payload_offset = (uint16_t)payload_offset;
  if (payload_offset >= len) return info;
  const uint8_t* pay = &buf[payload_offset];
  int pay_len = len - payload_offset;
  switch (info.payload_type) {
  case MC_PAYLOAD_ADVERT:
    if (pay_len > MC_ADVERT_PUBKEY_OFFSET) {
      info.src_hash = pay[MC_ADVERT_PUBKEY_OFFSET];
      info.src_is_forwarder = false;
      info.dst_hash = 0xFF;
    }
    break;
  case MC_PAYLOAD_REQ:
  case MC_PAYLOAD_RESP:
  case MC_PAYLOAD_TXT_MSG:
  case MC_PAYLOAD_PATH:
    if (pay_len >= 2) {
      info.dst_hash = pay[0];
      info.src_hash = pay[1];
      info.src_is_forwarder = false;
    }
    break;
  case MC_PAYLOAD_GRP_TXT:
  case MC_PAYLOAD_GRP_DATA:
    if (pay_len >= 1) info.dst_hash = pay[0];
    break;
  case MC_PAYLOAD_ANON_REQ:
    if (pay_len >= 1) info.dst_hash = pay[0];
    break;
  default:
    break;
  }
  return info;
}

const char* mcRouteName(uint8_t rt) {
  switch (rt) {
  case MC_ROUTE_TRANSPORT_FLOOD:
    return "T-FLOOD";
  case MC_ROUTE_FLOOD:
    return "FLOOD";
  case MC_ROUTE_DIRECT:
    return "DIRECT";
  case MC_ROUTE_TRANSPORT_DIRECT:
    return "T-DIRECT";
  default:
    return "?";
  }
}

const char* mcTypeName(uint8_t pt) {
  switch (pt) {
  case MC_PAYLOAD_REQ:
    return "REQ";
  case MC_PAYLOAD_RESP:
    return "RESP";
  case MC_PAYLOAD_TXT_MSG:
    return "TXT";
  case MC_PAYLOAD_ACK:
    return "ACK";
  case MC_PAYLOAD_ADVERT:
    return "ADVERT";
  case MC_PAYLOAD_GRP_TXT:
    return "GRP_TXT";
  case MC_PAYLOAD_GRP_DATA:
    return "GRP_DATA";
  case MC_PAYLOAD_ANON_REQ:
    return "ANON";
  case MC_PAYLOAD_PATH:
    return "PATH";
  case MC_PAYLOAD_TRACE:
    return "TRACE";
  case MC_PAYLOAD_MULTIPART:
    return "MULTI";
  case MC_PAYLOAD_CONTROL:
    return "CTRL";
  case MC_PAYLOAD_RAW_CUSTOM:
    return "RAW";
  default:
    return "?";
  }
}

void mcAddrStr(const McPacketInfo& info, char* out, int out_len) {
  int n = 0;
  out[0] = 0;
  // Path entries (forwarder, next hop) in full width, payload hashes are 1 byte
  char src[7] = "";
  if (info.src_is_forwarder)
    hashHex(info.hop_entry, info.hash_size, src);
  else
    snprintf(src, sizeof(src), "%02x", info.src_hash);
  if (info.src_hash != 0xFF && info.dst_hash != 0xFF)
    n = snprintf(out, out_len, " %s->%02x", src, info.dst_hash);
  else if (info.dst_hash != 0xFF)
    n = snprintf(out, out_len, " dst=%02x", info.dst_hash);
  else if (info.src_hash != 0xFF)
    n = snprintf(out, out_len, " src=%s", src);
  if (info.next_hash != 0xFF && n >= 0 && n < out_len) {
    char next[7] = "";
    hashHex(info.hop_entry, info.hash_size, next);
    snprintf(out + n, out_len - n, " next=%s", next);
  }
}

// Logs the first bytes of packets whose payload type MeshCore does not define (0x0C-0x0E)
void logUnknownHex(const uint8_t* buf, int len, uint8_t payloadType) {
  if (payloadType <= MC_PAYLOAD_CONTROL || payloadType >= MC_PAYLOAD_RAW_CUSTOM) return;
  char line[24 + LOG_HEX_BYTES * 3];
  int n = snprintf(line, sizeof(line), "[HEX] 0x%02x %dB:", payloadType, len);
  for (int i = 0; i < len && i < LOG_HEX_BYTES && n < (int)sizeof(line); i++)
    n += snprintf(line + n, sizeof(line) - n, " %02x", buf[i]);
  logLine(line);
}

// Checks that MeshCore applies before processing a received packet (Dispatcher::tryParsePacket).
// Returns the filter reason, or nullptr if MeshCore would accept the packet.
const char* mcRejectReason(const uint8_t* buf, int len) {
  if ((buf[0] >> MC_VERSION_SHIFT) != 0) return "version";
  uint8_t route = buf[0] & MC_ROUTE_MASK;
  int pos = (route == MC_ROUTE_TRANSPORT_FLOOD || route == MC_ROUTE_TRANSPORT_DIRECT) ? 5 : 1;
  if (pos >= len) return "bad path";
  uint8_t pathLenByte = buf[pos++];
  if ((pathLenByte >> 6) == 3) return "bad path"; // hash size 4 is reserved
  int pathBytes = MC_PATH_HOP_COUNT(pathLenByte) * MC_PATH_HASH_SIZE(pathLenByte);
  if (pathBytes > MC_MAX_PATH_SIZE || pos + pathBytes > len) return "bad path";
  if (len - pos - pathBytes > MC_MAX_PAYLOAD) return "too big";
  return nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Group channels: scope whitelist, channel detection, channel messages
// ─────────────────────────────────────────────────────────────────────────────
static const NamedKey MC_PUBLIC_GRP = { "Public",
                                        { 0x8b, 0x33, 0x87, 0xe9, 0xc5, 0xcd, 0xea, 0x6a, 0xc9, 0xe5, 0xed,
                                          0xba, 0xa1, 0x15, 0xcd, 0x72 },
                                        MC_PUBLIC_GRP_HASH };

// Splits a comma-separated list into names (spaces removed, missing '#' added) and derives the keys.
// Names that are too long or contain HTML special characters are dropped. Returns the cleaned list.
static String parseNameList(const String& in, NamedKey* keys, int& count) {
  const mbedtls_md_info_t* sha = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  String out = "";
  count = 0;
  int start = 0;
  while (start < (int)in.length() && count < FLT_LIST_MAX) {
    int end = in.indexOf(',', start);
    if (end < 0) end = in.length();
    String n = in.substring(start, end);
    start = end + 1;
    n.replace(" ", "");
    if (n.length() == 0) continue;
    if (n[0] != '#') n = "#" + n;
    if (n.length() >= FLT_NAME_MAX || strpbrk(n.c_str(), "'\"<>&")) continue;
    NamedKey& k = keys[count++];
    strlcpy(k.name, n.c_str(), sizeof(k.name));
    uint8_t h[32];
    mbedtls_md(sha, (const uint8_t*)k.name, strlen(k.name), h);
    memcpy(k.key, h, sizeof(k.key));
    mbedtls_md(sha, k.key, sizeof(k.key), h);
    k.hash = h[0];
    if (out.length()) out += ",";
    out += k.name;
  }
  return out;
}

// Parses scopeListStr and hashtagListStr into their keys (after loading or changing the lists)
void applyNameLists() {
  scopeListStr = parseNameList(scopeListStr, scopeKeys, scopeKeyCount);
  hashtagListStr = parseNameList(hashtagListStr, hashtagKeys, hashtagKeyCount);
}

// Scope whitelist as in MeshCore repeaters (RegionMap::findMatch): a T-FLOOD packet with a transport
// code must match one of the allowed scopes. Code = first 2 bytes of HMAC-SHA256(key, type + payload),
// 0000 and FFFF are reserved. Packets without transport code are not checked here.
bool scopeAllowed(const uint8_t* buf, int len, const McPacketInfo& info) {
  if (scopeKeyCount == 0 || info.route_type != MC_ROUTE_TRANSPORT_FLOOD || info.transport_code == 0)
    return true;
  int payLen = len - info.payload_offset;
  if (info.payload_offset == 0 || payLen < 0) return false;
  uint8_t msg[FRAME_MAX + 1];
  msg[0] = info.payload_type;
  memcpy(msg + 1, buf + info.payload_offset, payLen);
  uint8_t mac[32];
  for (int i = 0; i < scopeKeyCount; i++) {
    mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), scopeKeys[i].key, sizeof(scopeKeys[i].key),
                    msg, payLen + 1, mac);
    uint16_t code = (uint16_t)mac[0] | ((uint16_t)mac[1] << 8);
    if (code == 0)
      code = 1;
    else if (code == 0xFFFF)
      code = 0xFFFE;
    if (code == info.transport_code) return true;
  }
  return false;
}

// MAC of a group packet: HMAC-SHA256 over the ciphertext, key = channel key padded with zeros
// to 32 bytes, first 2 bytes
static bool grpMacMatch(const uint8_t* pay, int payLen, const NamedKey& ch) {
  int cipherLen = payLen - MC_GRP_HDR_LEN;
  if (pay[0] != ch.hash || cipherLen < 16 || cipherLen % 16 != 0) return false;
  uint8_t macKey[32] = { 0 };
  memcpy(macKey, ch.key, sizeof(ch.key));
  uint8_t mac[32];
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), macKey, sizeof(macKey), pay + MC_GRP_HDR_LEN,
                  cipherLen, mac);
  return mac[0] == pay[1] && mac[1] == pay[2];
}

// Channel of a GRP_TXT / GRP_DATA packet: the public channel, a channel of the hashtag list, or
// nullptr (other packet type, private channel or hashtag channel not in the list)
const NamedKey* grpChannel(const uint8_t* buf, int len, const McPacketInfo& info) {
  if (info.payload_type != MC_PAYLOAD_GRP_TXT && info.payload_type != MC_PAYLOAD_GRP_DATA) return nullptr;
  if (info.payload_offset == 0 || info.payload_offset >= len) return nullptr;
  const uint8_t* pay = buf + info.payload_offset;
  int payLen = len - info.payload_offset;
  if (grpMacMatch(pay, payLen, MC_PUBLIC_GRP)) return &MC_PUBLIC_GRP;
  for (int i = 0; i < hashtagKeyCount; i++)
    if (grpMacMatch(pay, payLen, hashtagKeys[i])) return &hashtagKeys[i];
  return nullptr;
}

// Appends the channel name to the address string of the log line
static void addrAddChannel(char* addr, int addrLen, const NamedKey* ch) {
  if (!ch) return;
  strlcat(addr, " ", addrLen);
  strlcat(addr, ch->name, addrLen);
}

// Decrypts a GRP_TXT packet of a known channel (MAC checked by grpChannel()) and stores it in msgBuf.
// Other text types are ignored. A duplicate only adds its source (src: MSG_SRC_*); RSSI, SNR and hops
// are taken from the LoRa reception.
void msgStoreGroup(const uint8_t* buf, int len, const McPacketInfo& info, const NamedKey& ch, float rssi,
                   float snr, uint8_t src) {
  const uint8_t* pay = buf + info.payload_offset;
  int cipherLen = len - info.payload_offset - MC_GRP_HDR_LEN;
  const uint8_t* cipher = pay + MC_GRP_HDR_LEN;

  uint8_t plain[FRAME_MAX];
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_dec(&aes, ch.key, 128);
  for (int i = 0; i < cipherLen; i += 16)
    mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_DECRYPT, cipher + i, plain + i);
  mbedtls_aes_free(&aes);

  // Plaintext: [timestamp 4B LE][flags 1B: text type << 2][text, zero-padded]
  if ((plain[4] >> 2) != 0 || plain[5] == 0) return;
  uint32_t sentTs = (uint32_t)plain[0] | ((uint32_t)plain[1] << 8) | ((uint32_t)plain[2] << 16) |
                    ((uint32_t)plain[3] << 24);
  uint16_t macId = (uint16_t)pay[1] | ((uint16_t)pay[2] << 8);
  for (int i = 0; i < msgCount; i++) {
    PublicMsg& d = msgBuf[i];
    if (d.sentTs != sentTs || d.mac != macId) continue;
    if (src == MSG_SRC_LORA && !(d.src & MSG_SRC_LORA)) {
      d.rssi = (int16_t)rssi;
      d.snr = snr;
      d.hops = info.path_len;
    }
    d.src |= src;
    return;
  }

  PublicMsg& m = msgBuf[msgHead];
  int n = 0;
  for (int i = 5; i < cipherLen && plain[i] != 0 && n < MSG_TEXT_MAX - 1; i++)
    m.text[n++] = plain[i] < 0x20 ? ' ' : (char)plain[i];
  m.text[n] = 0;
  m.rxMs = millis();
  m.sentTs = sentTs;
  m.mac = macId;
  m.rssi = (int16_t)rssi;
  m.snr = snr;
  m.hops = info.path_len;
  m.src = src;
  strlcpy(m.chan, ch.name, sizeof(m.chan));
  msgHead = (msgHead + 1) % MSG_BUF_COUNT;
  if (msgCount < MSG_BUF_COUNT) msgCount++;
}

// ─────────────────────────────────────────────────────────────────────────────
//  WiFi
// ─────────────────────────────────────────────────────────────────────────────
//  WiFi – robust connection logic
//  Flow:
//   1. No network configured + AP enabled → start AP immediately
//   2. Up to WIFI_MAX_ATTEMPTS passes:
//      – try primary (if configured)
//      – try fallback (if configured)
//      – wait 5s (WDT + handleClient)
//   3. After WIFI_MAX_ATTEMPTS failures:
//      a) AP enabled: start AP, 3-minute timer. Timer stops while a client is connected.
//         Timer restarts when the last client disconnects. Timer expired → AP
//         stopped, back to step 2.
//      b) AP not enabled: wait 30s, back to step 2 (endless).
// ─────────────────────────────────────────────────────────────────────────────

#define WIFI_MAX_ATTEMPTS  3
#define WIFI_RETRY_WAIT_MS 5000
#define WIFI_AP_TIMEOUT_MS 180000 // 3 minutes
#define WIFI_NOAP_WAIT_MS  30000

// WiFi progress on the display (only with a display that is switched on)
#ifdef HAS_DISPLAY
static void wifiShow(const String& l2, const String& l3) {
  if (!displayOn) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("MESHBridge v" MESHBRIDGE_VERSION);
  display.setCursor(0, 16);
  display.print(l2.substring(0, 21));
  display.setCursor(0, 28);
  display.print(l3.substring(0, 21));
  display.display();
}
#else
static inline void wifiShow(const String&, const String&) {}
#endif

// Helper: blocks for ms milliseconds, feeds the WDT and calls handleClient
static void wifiWait(uint32_t ms) {
  uint32_t end = millis() + ms;
  while (millis() < end) {
    esp_task_wdt_reset();
    webServer.handleClient();
    delay(200);
  }
}

// Helper: one connection attempt, returns true on success
static bool wifiTryConnect(const char* ssid, const char* pass, int net, int attempt) {
  if (strlen(ssid) == 0) return false;
  logLine(String("[WiFi] Connecting: ") + ssid);
  wifiShow(String("Try ") + attempt + "/" + WIFI_MAX_ATTEMPTS + "  Network " + net, ssid);
  // Hostname from deviceName: special characters → '-', only a-z/0-9/'-' allowed
  char hostname[32];
  int hi = 0;
  for (int i = 0; cfg.deviceName[i] && hi < 31; i++) {
    char c = tolower((unsigned char)cfg.deviceName[i]);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
      hostname[hi++] = c;
    else if (hi > 0 && hostname[hi - 1] != '-')
      hostname[hi++] = '-';
  }
  // Remove trailing '-'
  while (hi > 0 && hostname[hi - 1] == '-')
    hi--;
  hostname[hi] = '\0';
  if (hi == 0) {
    strlcpy(hostname, "meshbridge", sizeof(hostname));
  }
  WiFi.setHostname(hostname);
  WiFi.disconnect(false);
  delay(100);
  WiFi.begin(ssid, pass);
  uint32_t t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < WIFI_CONNECT_TIMEOUT_MS) {
    esp_task_wdt_reset();
    webServer.handleClient();
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

// Start AP + block until the timeout without a client has expired
static void wifiStartAP() {
  logLine(String("[WiFi] Starting AP: ") + cfg.apSSID);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(cfg.apSSID, strlen(cfg.apPass) > 0 ? cfg.apPass : nullptr);
  logLine(String("[WiFi] AP-IP: ") + WiFi.softAPIP().toString());
  wifiShow(String("AP: ") + cfg.apSSID, WiFi.softAPIP().toString());

  uint32_t apTimer = millis();
  bool hadClient = false;
  logLine("[WiFi] AP active – waiting for client (3 min timeout)...");

  while (true) {
    esp_task_wdt_reset();
    webServer.handleClient();
    delay(200);

    // New WiFi credentials saved → stop AP and start connection attempt
    if (deferredAction == DEFER_WIFI) {
      deferredAction = DEFER_NONE;
      logLine("[WiFi] AP: new WiFi credentials – starting connection attempt.");
      WiFi.softAPdisconnect(true);
      delay(500); // give the stack time to clean up
      return;
    }

    uint8_t clients = WiFi.softAPgetStationNum();
    if (clients > 0) {
      if (!hadClient) {
        logLine("[WiFi] AP: client connected – timer stopped.");
        hadClient = true;
      }
      apTimer = millis(); // reset timer while a client is present
    } else {
      if (hadClient) {
        logLine("[WiFi] AP: last client disconnected – timer started.");
        hadClient = false;
        apTimer = millis();
      }
      if (millis() - apTimer >= WIFI_AP_TIMEOUT_MS) {
        logLine("[WiFi] AP timeout – retrying WiFi connection.");
        WiFi.softAPdisconnect(true);
        delay(500); // give the stack time to clean up
        return;     // returns → startWiFi restarts the loop
      }
    }
  }
}

void startWiFi() {
  bool has1 = strlen(cfg.wifi1SSID) > 0;
  bool has2 = strlen(cfg.wifi2SSID) > 0;
  bool has3 = strlen(cfg.wifi3SSID) > 0;

  // No networks configured → AP immediately or nothing
  if (!has1 && !has2 && !has3) {
    if (cfg.apEnable) {
      logLine("[WiFi] No networks configured – starting AP directly.");
      wifiShow("No WiFi configured", String("AP: ") + cfg.apSSID);
      wifiStartAP();
    } else {
      logLine("[WiFi] No networks configured, AP disabled.");
    }
    return;
  }

  // Connection attempts (max. WIFI_MAX_ATTEMPTS passes)
  while (true) {
    WiFi.mode(WIFI_STA);
    for (int attempt = 1; attempt <= WIFI_MAX_ATTEMPTS; attempt++) {
      logLine(String("[WiFi] Attempt ") + attempt + "/" + WIFI_MAX_ATTEMPTS);

      if (has1 && wifiTryConnect(cfg.wifi1SSID, cfg.wifi1Pass, 1, attempt)) {
        logLine(String("[WiFi] Connected (network 1): ") + WiFi.localIP().toString());
        wifiShow("Connected (net 1)", WiFi.localIP().toString());
        return;
      }
      if (has2 && wifiTryConnect(cfg.wifi2SSID, cfg.wifi2Pass, 2, attempt)) {
        logLine(String("[WiFi] Connected (network 2): ") + WiFi.localIP().toString());
        wifiShow("Connected (net 2)", WiFi.localIP().toString());
        return;
      }
      if (has3 && wifiTryConnect(cfg.wifi3SSID, cfg.wifi3Pass, 3, attempt)) {
        logLine(String("[WiFi] Connected (network 3): ") + WiFi.localIP().toString());
        wifiShow("Connected (net 3)", WiFi.localIP().toString());
        return;
      }

      if (attempt < WIFI_MAX_ATTEMPTS) {
        logLine("[WiFi] No network reachable – waiting 5s...");
        wifiShow("No network found", "Waiting 5s...");
        wifiWait(WIFI_RETRY_WAIT_MS);
      }
    }

    logLine("[WiFi] All attempts failed.");

    if (cfg.apEnable) {
      wifiStartAP();
    } else {
      logLine("[WiFi] Waiting 30s before retrying...");
      wifiWait(WIFI_NOAP_WAIT_MS);
    }
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  LoRa
// ─────────────────────────────────────────────────────────────────────────────
void IRAM_ATTR onLoRaReceive() {
  loraReceived = true;
}

#ifdef HAS_LORA_FEM
// ── Heltec V4: external PA/LNA (FEM) ─────────────────────────────────────────
enum FemType { FEM_GC1109, FEM_KCT8103L };
FemType femType = FEM_GC1109;

void femInit() {
  pinMode(LORA_PA_POWER, OUTPUT);
  digitalWrite(LORA_PA_POWER, HIGH);
  delay(1); // FEM start-up time
  // Type detection: GPIO2 has a pull-down (LOW) on the GC1109 and a pull-up (HIGH) on the KCT8103L
  pinMode(LORA_PA_EN, INPUT);
  delay(1);
  if (digitalRead(LORA_PA_EN) == HIGH) {
    femType = FEM_KCT8103L;
    pinMode(LORA_PA_EN, OUTPUT);
    digitalWrite(LORA_PA_EN, HIGH);
    pinMode(LORA_KCT_CTX, OUTPUT);
    digitalWrite(LORA_KCT_CTX, HIGH); // LNA bypass
  } else {
    femType = FEM_GC1109;
    pinMode(LORA_PA_EN, OUTPUT);
    digitalWrite(LORA_PA_EN, HIGH);
    pinMode(LORA_PA_TX_EN, OUTPUT);
    digitalWrite(LORA_PA_TX_EN, LOW);
  }
}
void femTxMode() {
  if (femType == FEM_GC1109) {
    digitalWrite(LORA_PA_EN, HIGH);
    digitalWrite(LORA_PA_TX_EN, HIGH);
  } else {
    digitalWrite(LORA_PA_EN, HIGH);
    digitalWrite(LORA_KCT_CTX, HIGH);
  }
}
void femRxMode() {
  if (femType == FEM_GC1109) {
    digitalWrite(LORA_PA_EN, HIGH);
    digitalWrite(LORA_PA_TX_EN, LOW);
  } else {
    digitalWrite(LORA_PA_EN, HIGH);
    digitalWrite(LORA_KCT_CTX, HIGH);
  } // LNA bypass as MeshCore default
}
#else
inline void femTxMode() {}
inline void femRxMode() {}
#endif

// Transmits with correct FEM switching (no-op on boards without FEM)
int loraTransmit(uint8_t* buf, size_t len) {
  femTxMode();
  int err = radio.transmit(buf, len);
  femRxMode();
  return err;
}

void setupLoRa() {
  if (!loraSpiReady) {
    // Do NOT pass NSS to spi.begin() – RadioLib manages NSS itself
    loraSPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI);
    loraSpiReady = true;
  }

  // begin() exactly like CustomSX1262::std_init() from MeshCore
  int state = radio.begin(cfg.loraFreq, cfg.loraBW, cfg.loraSF, cfg.loraCR, RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                          cfg.loraPower, LORA_PREAMBLE(cfg.loraSF), SX126X_TCXO_VOLTAGE);

  if (state != RADIOLIB_ERR_NONE) {
    logLine(String("[LoRa] Init failed: ") + state);
    return;
  }

  // Order exactly like CustomSX1262::std_init()
  radio.setCRC(1);
  radio.setCurrentLimit(SX126X_CURRENT_LIMIT);

#ifdef SX126X_USE_DIO2_RF_SWITCH
  // Heltec V3/V4: DIO2 controls the RF switch, no separate RXEN pin
  radio.setDio2AsRfSwitch(true);
#else
  // XIAO S3: separate RXEN pin, no DIO2 RF switch
  radio.setRfSwitchPins(LORA_RXEN, RADIOLIB_NC);
#endif

  radio.setRxBoostedGainMode(cfg.loraRxBoosted);

#ifdef SX126X_REGISTER_PATCH
  radio.rxPatch();
#endif
  femRxMode();

  if (loraInitialized) radio.clearDio1Action();
  radio.setPacketReceivedAction(onLoRaReceive);
  int rxState = radio.startReceive();
  if (rxState != RADIOLIB_ERR_NONE) logLine(String("[LoRa] startReceive failed: ") + rxState);
  loraInitialized = true;

  String femInfo = "";
#ifdef HAS_LORA_FEM
  femInfo = String(" FEM=") + (femType == FEM_GC1109 ? "GC1109" : "KCT8103L");
#endif
  logLine(String("[LoRa] Ready | ") + cfg.loraFreq + "MHz SF" + cfg.loraSF + " BW" + cfg.loraBW + " CR4/" +
          cfg.loraCR + " boost=" + (cfg.loraRxBoosted ? "on" : "off") + femInfo);
}

void loopLoRa() {
  if (!loraReceived) return;
  loraReceived = false;

  int pktLen = radio.getPacketLength();
  if (pktLen <= 0) {
    radio.startReceive();
    return;
  }
  if (pktLen > FRAME_MAX) pktLen = FRAME_MAX;

  uint8_t loraBuf[FRAME_MAX];
  int err = radio.readData(loraBuf, pktLen);

  if (err == RADIOLIB_ERR_CRC_MISMATCH) {
    logLine("[LoRa] CRC error – discarded");
    radio.startReceive();
    return;
  }
  if (err != RADIOLIB_ERR_NONE) {
    logLine(String("[LoRa] RX error: ") + err);
    radio.startReceive();
    return;
  }

  float rssi = radio.getRSSI();
  float snr = radio.getSNR();
  McPacketInfo info = parseMcPacket(loraBuf, pktLen);
  logUnknownHex(loraBuf, pktLen, info.payload_type);
  bool isGrp = info.payload_type == MC_PAYLOAD_GRP_TXT || info.payload_type == MC_PAYLOAD_GRP_DATA;
  const NamedKey* ch = grpChannel(loraBuf, pktLen, info);

  char addr[24 + FLT_NAME_MAX] = "";
  mcAddrStr(info, addr, sizeof(addr));
  addrAddChannel(addr, sizeof(addr), ch);

  // Runtime filter
  const char* filterReason = mcRejectReason(loraBuf, pktLen);
  if (filterReason) {
    // packet MeshCore would discard, reason already set
  } else if (filterUnknownType && info.payload_type > MC_PAYLOAD_CONTROL &&
             info.payload_type < MC_PAYLOAD_RAW_CUSTOM)
    filterReason = "unknown type";
  else if (filterMinHashSize > 1 && info.hash_size < filterMinHashSize &&
           (info.route_type == MC_ROUTE_FLOOD || info.route_type == MC_ROUTE_TRANSPORT_FLOOD))
    filterReason = "hash size";
  else if (cfg.filterMaxHops > 0 && info.path_len > cfg.filterMaxHops)
    filterReason = "hops";
  else if (cfg.filterMinRssi != 0 && rssi < cfg.filterMinRssi)
    filterReason = "RSSI low";
  else if (cfg.filterMaxRssi != 0 && rssi > cfg.filterMaxRssi)
    filterReason = "RSSI high";
  else if (cfg.filterMinSnr > -999 && snr < cfg.filterMinSnr)
    filterReason = "SNR low";
  // Filter A: ADVERT
  else if (info.payload_type == MC_PAYLOAD_ADVERT) {
    if (cfg.filterBlockZerohopAdvert && info.path_len == 0)
      filterReason = "advert zerohop";
    else if (cfg.filterAdvertMaxHops > 0 && info.path_len > cfg.filterAdvertMaxHops)
      filterReason = "advert hops";
    else if ((int)(info.payload_offset) + 101 <= pktLen) {
      uint8_t nodeType = loraBuf[info.payload_offset + 100] & 0x0F;
      if (nodeType == ADV_TYPE_CHAT && cfg.filterBlockAdvertChat)
        filterReason = "advert chat";
      else if (nodeType == ADV_TYPE_REPEATER && cfg.filterBlockAdvertRepeater)
        filterReason = "advert repeater";
      else if (nodeType == ADV_TYPE_ROOM && cfg.filterBlockAdvertRoom)
        filterReason = "advert room";
      else if (nodeType == ADV_TYPE_SENSOR && cfg.filterBlockAdvertSensor)
        filterReason = "advert sensor";
    }
  }
  // Filter B: Scope-GRP (transport code 0000 = no scope)
  else if (cfg.filterRequireScopeGrp && isGrp && info.transport_code == 0)
    filterReason = "no scope";
  // Filter C: scope whitelist
  else if (!scopeAllowed(loraBuf, pktLen, info))
    filterReason = "scope";
  // Filter D: group channels
  else if (isGrp && ch == &MC_PUBLIC_GRP && grpBlockPublic)
    filterReason = "public ch";
  else if (isGrp && !ch && grpBlockOther)
    filterReason = "other ch";

  // Display info: e.g. "FLOOD RESP 69->d8 (3)"
  {
    char dispBuf[24];
    const char* rn = (info.route_type == MC_ROUTE_TRANSPORT_FLOOD || info.route_type == MC_ROUTE_FLOOD)
                         ? "FLOOD"
                         : "DIRECT";
    if (info.src_hash != 0xFF && info.dst_hash != 0xFF)
      snprintf(dispBuf, sizeof(dispBuf), "%s %s %02x->%02x (%d)", rn, mcTypeName(info.payload_type),
               info.src_hash, info.dst_hash, info.path_len);
    else if (info.src_hash != 0xFF)
      snprintf(dispBuf, sizeof(dispBuf), "%s %s %02x (%d)", rn, mcTypeName(info.payload_type), info.src_hash,
               info.path_len);
    else if (info.next_hash != 0xFF)
      snprintf(dispBuf, sizeof(dispBuf), "%s %s >%02x (%d)", rn, mcTypeName(info.payload_type),
               info.next_hash, info.path_len);
    else
      snprintf(dispBuf, sizeof(dispBuf), "%s %s (%d)", rn, mcTypeName(info.payload_type), info.path_len);
    loraLastInfo = String(dispBuf);
  }
  loraLastRSSI = (int)rssi;
  loraLastSNR = snr;

  // Formatted log (original format: column-aligned via snprintf)
  char pktLogBuf[144];
  if (filterReason) {
    snprintf(pktLogBuf, sizeof(pktLogBuf), "[FLT]       %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s  -> %s",
             mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
             info.path_len, addr, filterReason);
    logLine(pktLogBuf);
  } else {
    if (ch && info.payload_type == MC_PAYLOAD_GRP_TXT)
      msgStoreGroup(loraBuf, pktLen, info, *ch, rssi, snr, MSG_SRC_LORA);
    const char* tag = (cfg.bridgeMode == 1)   ? "[LoRa->TCP]"
                      : (cfg.bridgeMode == 2) ? "[LoRa->SRV]"
                                              : "[LoRa RX ] ";

    if (cfg.bridgeMode == 2 && srvClient && srvClient.connected()) {
      // 1. Consecutive-hop loop (path-based, FLOOD only)
      const uint8_t* consecEntry = nullptr;
      if (cfg.loopDetectConsecHops >= 2 && checkConsecHops(loraBuf, pktLen, info, &consecEntry)) {
        char consecHex[7] = "";
        hashHex(consecEntry, info.hash_size, consecHex);
        snprintf(pktLogBuf, sizeof(pktLogBuf),
                 "[LoRa->SRV] %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s  -> consec (%sx%d)",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
                 info.path_len, addr, consecHex, cfg.loopDetectConsecHops);
        logLine(pktLogBuf);
        ledBlink(1);
        radio.startReceive();
        return;
      }
      // 2. CRC-based loop (content duplicate)
      if (loopDetectCheck(loopRxCache, loopRxIdx, loraBuf, pktLen)) {
        snprintf(pktLogBuf, sizeof(pktLogBuf),
                 "[LoRa->SRV] %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s  -> dup",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
                 info.path_len, addr);
        logLine(pktLogBuf);
        ledBlink(1);
        radio.startReceive();
        return;
      }
      // 3. Payload-Dedup
      if (payloadDedupCheck(payloadRxCache, payloadRxIdx, loraBuf, pktLen, info)) {
        snprintf(pktLogBuf, sizeof(pktLogBuf),
                 "[LoRa->SRV] %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s  -> payload-dup",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
                 info.path_len, addr);
        logLine(pktLogBuf);
        ledBlink(1);
        radio.startReceive();
        return;
      }
      // 4. Forward
      snprintf(pktLogBuf, sizeof(pktLogBuf), "%s %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s", tag,
               mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
               info.path_len, addr);
      logLine(pktLogBuf);
      ledBlink(1);
      srvSendFrame(FRAME_TYPE_LORA, loraBuf, (uint16_t)pktLen);
      ledBlink(5);
    } else {
      snprintf(pktLogBuf, sizeof(pktLogBuf), "%s %-8s %-8s %3dB  RSSI=%d SNR=%.1f  hops=%d%s", tag,
               mcRouteName(info.route_type), mcTypeName(info.payload_type), pktLen, (int)rssi, snr,
               info.path_len, addr);
      logLine(pktLogBuf);
      ledBlink(1);
      if (cfg.bridgeMode == 1 && tcpClient.connected()) {
        tcpSendFrame(FRAME_TYPE_LORA, loraBuf, (uint16_t)pktLen);
        ledBlink(5);
      }
    }
  }

  radio.startReceive();
}

// ─────────────────────────────────────────────────────────────────────────────
//  TCP Bridge – Client
// ─────────────────────────────────────────────────────────────────────────────
void tcpSendFrame(uint8_t type, const uint8_t* data, uint16_t len) {
  if (!tcpClient.connected()) return;
  uint8_t hdr[3] = { type, (uint8_t)(len >> 8), (uint8_t)(len & 0xFF) };
  tcpClient.write(hdr, 3);
  if (len > 0) tcpClient.write(data, len);
}

// Parses MESHBridge_VERSION "X.Y.Z" into three uint8_t
static void versionBytes(uint8_t& major, uint8_t& minor, uint8_t& patch) {
  int ma = 0, mi = 0, pa = 0;
  sscanf(MESHBRIDGE_VERSION, "%d.%d.%d", &ma, &mi, &pa);
  major = (uint8_t)ma;
  minor = (uint8_t)mi;
  patch = (uint8_t)pa;
}

// HB format (23 bytes, backward compatible through staged len check):
//  0- 3  uptime      uint32  seconds
//  4- 7  heap        uint32  bytes
//  8- 9  LoRa RSSI   int16   dBm
// 10-11  duty×100    uint16  e.g. 123 = 1.23%
// 12-13  WiFi RSSI   int16   dBm  (0 if not connected)
// 14-15  LoRa SNR×10 int16   e.g. 52 = 5.2 dB
// 16     version major uint8
// 17     version minor uint8
// 18     version patch uint8
// 19     LoRa SF     uint8
// 20     LoRa CR     uint8   5..8 = 4/5..4/8
// 21-22  LoRa BW×100 uint16  kHz, e.g. 6250 = 62.5 kHz
// Fills buf (at least HEARTBEAT_LEN bytes) and returns the payload length.
uint16_t buildHeartbeat(uint8_t* buf) {
  uint32_t uptime = millis() / 1000;
  uint32_t heap = ESP.getFreeHeap();
  int16_t loraRssi = (int16_t)radio.getRSSI();
  uint16_t duty = (uint16_t)(dutyGetPct() * 100.0f);
  int16_t wifiRssi = (WiFi.status() == WL_CONNECTED) ? (int16_t)WiFi.RSSI() : 0;
  int16_t lorSnr = (int16_t)(radio.getSNR() * 10.0f);
  uint8_t vMaj, vMin, vPat;
  versionBytes(vMaj, vMin, vPat);
  memcpy(&buf[0], &uptime, 4);
  memcpy(&buf[4], &heap, 4);
  memcpy(&buf[8], &loraRssi, 2);
  memcpy(&buf[10], &duty, 2);
  memcpy(&buf[12], &wifiRssi, 2);
  memcpy(&buf[14], &lorSnr, 2);
  buf[16] = vMaj;
  buf[17] = vMin;
  buf[18] = vPat;
  buf[19] = (uint8_t)cfg.loraSF;
  buf[20] = (uint8_t)cfg.loraCR;
  uint16_t loraBw = (uint16_t)lroundf(cfg.loraBW * 100.0f);
  memcpy(&buf[21], &loraBw, 2);
  return HEARTBEAT_LEN;
}

void sendHeartbeat() {
  uint8_t buf[HEARTBEAT_LEN];
  tcpSendFrame(FRAME_TYPE_HEARTBEAT, buf, buildHeartbeat(buf));
  lastHbSentMs = millis();
}

void sendClientHello() {
  char name[16];
  strlcpy(name, cfg.deviceName, sizeof(name));
  uint8_t nameLen = (uint8_t)strlen(name) + 1;
  uint8_t payload[2 + 16];
  payload[0] = CTRL_CMD_CLIENT_HELLO;
  payload[1] = CLIENT_HELLO_VERSION;
  memcpy(&payload[2], name, nameLen);
  tcpSendFrame(FRAME_TYPE_CONTROL, payload, 2 + nameLen);
  logLine(String("[TCP] CLIENT_HELLO: \"") + name + "\"");
}

// SET_LORA: [0x02][sf uint8][cr uint8][bw uint16, kHz×100]
// Applied only if remote LoRa changes are allowed and the values are plausible.
// The result is reported only through the heartbeat.
static void handleSetLora(const uint8_t* buf, uint16_t len) {
  if (len < 5) {
    logLine("[CTL] SET_LORA rejected: frame too short");
    return;
  }
  if (!remoteLoraAllow) {
    logLine("[CTL] SET_LORA rejected: remote changes disabled");
    return;
  }
  uint16_t bw100;
  memcpy(&bw100, &buf[3], 2);
  int sf = buf[1];
  int cr = buf[2];
  float bw = bw100 / 100.0f;
  char msg[80];
  if (!loraParamsValid(sf, cr, bw)) {
    snprintf(msg, sizeof(msg), "[CTL] SET_LORA rejected: invalid values sf=%d cr=%d bw=%g", sf, cr, bw);
    logLine(msg);
    return;
  }
  bool changed = (sf != cfg.loraSF || cr != cfg.loraCR || fabsf(bw - cfg.loraBW) > 0.001f);
  snprintf(msg, sizeof(msg), "[CTL] LoRa: sf=%d cr=4/%d bw=%g%s", sf, cr, bw,
           changed ? " -> saved to NVS" : " -> unchanged");
  logLine(msg);
  if (!changed) return;
  cfg.loraSF = sf;
  cfg.loraCR = cr;
  cfg.loraBW = bw;
  saveSettings();
  deferredAction = DEFER_LORA;
  sendHeartbeat();
}

void handleControlFrame(const uint8_t* buf, uint16_t len) {
  if (len < 1) return;
  if (buf[0] == CTRL_CMD_SET_FILTER && len >= 8) {
    int8_t newMaxHops;
    int16_t newMinRssi, newMaxRssi, newMinSnr;
    newMaxHops = (int8_t)buf[1];
    memcpy(&newMinRssi, &buf[2], 2);
    memcpy(&newMaxRssi, &buf[4], 2);
    memcpy(&newMinSnr, &buf[6], 2);
    bool changed = (newMaxHops != (int8_t)cfg.filterMaxHops || newMinRssi != (int16_t)cfg.filterMinRssi ||
                    newMaxRssi != (int16_t)cfg.filterMaxRssi || newMinSnr != (int16_t)cfg.filterMinSnr);
    cfg.filterMaxHops = newMaxHops;
    cfg.filterMinRssi = newMinRssi;
    cfg.filterMaxRssi = newMaxRssi;
    cfg.filterMinSnr = newMinSnr;
    logLine(String("[CTL] Filter: hops=") + cfg.filterMaxHops + " rssi=" + cfg.filterMinRssi + ".." +
            cfg.filterMaxRssi + " snr=" + cfg.filterMinSnr +
            (changed ? " -> saved to NVS" : " -> unchanged"));
    if (changed) saveSettings();
  } else if (buf[0] == CTRL_CMD_SET_LORA) {
    handleSetLora(buf, len);
  }
}

void handleHeartbeat(const uint8_t* buf, uint16_t len) {
  lastHbRecvMs = millis();
  // Client side: server HBs are NOT logged (only the timeout is reported)
  (void)buf;
  (void)len;
}

// ─────────────────────────────────────────────────────────────────────────────
//  CRC32 + Loop-Detection
// ─────────────────────────────────────────────────────────────────────────────
uint32_t crc32buf(const uint8_t* data, int len) {
  uint32_t crc = 0xFFFFFFFF;
  for (int i = 0; i < len; i++) {
    crc ^= data[i];
    for (int j = 0; j < 8; j++)
      crc = (crc >> 1) ^ (0xEDB88320 & -(int32_t)(crc & 1));
  }
  return ~crc;
}

bool loopDetectCheck(LoopEntry* cache, int& idx, const uint8_t* data, int len) {
  int sz = constrain(cfg.loopDetectCacheSize, 8, LOOP_CACHE_MAX);
  uint32_t h = crc32buf(data, len);
  uint32_t now = millis();
  for (int i = 0; i < sz; i++) {
    if (cache[i].hash == h && cache[i].lastSeen > 0) {
      if (now - cache[i].firstSeen > (uint32_t)cfg.loopDetectWindowMs) {
        cache[i].firstSeen = now;
        cache[i].count = 1;
      } else {
        cache[i].count++;
      }
      cache[i].lastSeen = now;
      return cache[i].count >= (uint8_t)cfg.loopDetectThreshold;
    }
  }
  cache[idx] = { h, now, now, 1 };
  idx = (idx + 1) % sz;
  return false;
}

// Payload dedup: CRC32 over the payload part only (without path bytes).
// Detects identical messages arriving over different relay paths.
// Hard-coded exclusions: RESP (0x01), ACK (0x03), PATH (0x08)
bool payloadDedupCheck(LoopEntry* cache, int& idx, const uint8_t* buf, int len, const McPacketInfo& info) {
  uint8_t pt = info.payload_type;
  if (pt == MC_PAYLOAD_RESP || pt == MC_PAYLOAD_ACK || pt == MC_PAYLOAD_PATH) return false;
  if (info.payload_offset >= len) return false;

  int sz = constrain(cfg.loopDetectCacheSize, 8, LOOP_CACHE_MAX);
  uint32_t h = crc32buf(buf + info.payload_offset, len - info.payload_offset);
  uint32_t now = millis();

  for (int i = 0; i < sz; i++) {
    if (cache[i].hash == h && cache[i].lastSeen > 0) {
      if (now - cache[i].firstSeen > (uint32_t)cfg.payloadDedupWindowMs) {
        cache[i].firstSeen = now;
        cache[i].count = 1;
      } else {
        cache[i].count++;
      }
      cache[i].lastSeen = now;
      return cache[i].count >= (uint8_t)cfg.payloadDedupThreshold;
    }
  }
  cache[idx] = { h, now, now, 1 };
  idx = (idx + 1) % sz;
  return false;
}

// Returns true if a hop hash appears >= loopDetectConsecHops times in a row
// in the path. Only useful for FLOOD/T-FLOOD.
// out_entry: the repeated path entry (info.hash_size bytes, nullptr if no loop)
bool checkConsecHops(const uint8_t* buf, int len, const McPacketInfo& info, const uint8_t** out_entry) {
  if (out_entry) *out_entry = nullptr;
  int thresh = constrain(cfg.loopDetectConsecHops, 2, 8);
  if (info.route_type != MC_ROUTE_FLOOD && info.route_type != MC_ROUTE_TRANSPORT_FLOOD) return false;
  if (info.path_len < thresh) return false;

  int path_start = 1;
  if (info.route_type == MC_ROUTE_TRANSPORT_FLOOD) path_start += 4;
  path_start += 1; // skip the path_len byte
  uint8_t hs = info.hash_size;

  int consec = 1;
  for (int i = 1; i < info.path_len; i++) {
    int pos_cur = path_start + i * hs;
    int pos_prev = path_start + (i - 1) * hs;
    if (pos_cur + hs > len) break;
    if (memcmp(&buf[pos_cur], &buf[pos_prev], hs) == 0) {
      consec++;
      if (consec >= thresh) {
        if (out_entry) *out_entry = &buf[pos_cur];
        return true;
      }
    } else {
      consec = 1;
    }
  }
  return false;
}

// Writes a path entry of 1-3 bytes as hex (out: at least 7 chars)
void hashHex(const uint8_t* p, uint8_t size, char* out) {
  for (uint8_t i = 0; i < size && i < 3; i++)
    snprintf(out + i * 2, 3, "%02x", p[i]);
}

// ─────────────────────────────────────────────────────────────────────────────
//  TCP Bridge – Server
// ─────────────────────────────────────────────────────────────────────────────
void srvSendFrame(uint8_t type, const uint8_t* data, uint16_t len) {
  if (!srvClient || !srvClient.connected()) return;
  uint8_t hdr[3] = { type, (uint8_t)(len >> 8), (uint8_t)(len & 0xFF) };
  srvClient.write(hdr, 3);
  if (len > 0) srvClient.write(data, len);
}

void serverBegin() {
  if (bridgeServer) {
    bridgeServer->close();
    delete bridgeServer;
  }
  bridgeServer = new WiFiServer(cfg.bridgeListenPort);
  bridgeServer->begin();
  bridgeServer->setNoDelay(true);
  memset(loopRxCache, 0, sizeof(loopRxCache));
  memset(loopTxCache, 0, sizeof(loopTxCache));
  memset(payloadRxCache, 0, sizeof(payloadRxCache));
  memset(payloadTxCache, 0, sizeof(payloadTxCache));
  loopRxIdx = 0;
  loopTxIdx = 0;
  payloadRxIdx = 0;
  payloadTxIdx = 0;
  srvClientName[0] = 0;
  logLine(String("[SRV] Server mode | port:") + cfg.bridgeListenPort);
}

void serverStop() {
  if (srvClient) srvClient.stop();
  if (bridgeServer) {
    bridgeServer->close();
    delete bridgeServer;
    bridgeServer = nullptr;
  }
  srvClientName[0] = 0;
  srvRxLen = 0;
  srvRxExpect = 0;
  srvRxType = 0;
}

void serverLoop() {
  if (cfg.bridgeMode != 2 || !bridgeServer) return;

  // Accept a new client if none is connected
  if (!srvClient || !srvClient.connected()) {
    if (srvClient) {
      logLine("[SRV] Client disconnected");
      srvClientName[0] = 0;
      srvClient.stop();
      srvRxLen = 0;
      srvRxExpect = 0;
      srvRxType = 0;
      srvLastHbRecvMs = 0;
    }
    if (bridgeServer->hasClient()) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      srvClient = bridgeServer->accept();
#else
      srvClient = bridgeServer->available();
#endif
      srvRxLen = 0;
      srvRxExpect = 0;
      srvRxType = 0;
      srvLastHbRecvMs = millis();
      srvLastHbSentMs = 0;
      logLine(String("[SRV] Client connected: ") + srvClient.remoteIP().toString());
    }
    return;
  }

  // Send heartbeat
  if (millis() - srvLastHbSentMs > HEARTBEAT_INTERVAL_MS) {
    uint8_t buf[HEARTBEAT_LEN];
    srvSendFrame(FRAME_TYPE_HEARTBEAT, buf, buildHeartbeat(buf));
    srvLastHbSentMs = millis();
  }

  // Heartbeat timeout
  if (srvLastHbRecvMs > 0 && millis() - srvLastHbRecvMs > HEARTBEAT_TIMEOUT_MS) {
    logLine("[SRV] HB timeout – client disconnected");
    srvClient.stop();
    srvLastHbRecvMs = 0;
    return;
  }

  // Receive frames
  while (srvClient.connected() && srvClient.available()) {
    if (srvRxExpect == 0) {
      if (srvRxLen < 3) {
        srvRxBuf[srvRxLen++] = (uint8_t)srvClient.read();
        continue;
      }
      srvRxType = srvRxBuf[0];
      srvRxExpect = ((uint16_t)srvRxBuf[1] << 8) | srvRxBuf[2];
      srvRxLen = 0;
      if (srvRxExpect > FRAME_MAX) {
        logLine(String("[SRV] Invalid frame length: ") + srvRxExpect);
        srvRxExpect = 0;
        srvRxLen = 0;
        srvRxType = 0;
        break;
      }
      if (srvRxExpect == 0) {
        if (srvRxType == FRAME_TYPE_HEARTBEAT) srvLastHbRecvMs = millis();
        srvRxLen = 0;
        srvRxType = 0;
      }
      continue;
    }
    srvRxBuf[srvRxLen++] = (uint8_t)srvClient.read();
    if (srvRxLen < srvRxExpect) continue;

    switch (srvRxType) {
    case FRAME_TYPE_LORA: {
      McPacketInfo info = parseMcPacket(srvRxBuf, srvRxExpect);
      logUnknownHex(srvRxBuf, srvRxExpect, info.payload_type);
      bool isGrp = info.payload_type == MC_PAYLOAD_GRP_TXT || info.payload_type == MC_PAYLOAD_GRP_DATA;
      const NamedKey* ch = grpChannel(srvRxBuf, srvRxExpect, info);
      if (ch && info.payload_type == MC_PAYLOAD_GRP_TXT)
        msgStoreGroup(srvRxBuf, srvRxExpect, info, *ch, 0, 0, MSG_SRC_TCP);
      char addr[24 + FLT_NAME_MAX] = "";
      mcAddrStr(info, addr, sizeof(addr));
      addrAddChannel(addr, sizeof(addr), ch);
      char srvLogBuf[128];
      ledBlink(4); // TCP RX

      // Filter A: ADVERT
      const char* srvFilterReason = nullptr;
      if (info.payload_type == MC_PAYLOAD_ADVERT) {
        if (cfg.filterBlockZerohopAdvert && info.path_len == 0)
          srvFilterReason = "advert zerohop";
        else if (cfg.filterAdvertMaxHops > 0 && info.path_len > cfg.filterAdvertMaxHops)
          srvFilterReason = "advert hops";
        else if ((int)(info.payload_offset) + 101 <= srvRxExpect) {
          uint8_t nodeType = srvRxBuf[info.payload_offset + 100] & 0x0F;
          if (nodeType == ADV_TYPE_CHAT && cfg.filterBlockAdvertChat)
            srvFilterReason = "advert chat";
          else if (nodeType == ADV_TYPE_REPEATER && cfg.filterBlockAdvertRepeater)
            srvFilterReason = "advert repeater";
          else if (nodeType == ADV_TYPE_ROOM && cfg.filterBlockAdvertRoom)
            srvFilterReason = "advert room";
          else if (nodeType == ADV_TYPE_SENSOR && cfg.filterBlockAdvertSensor)
            srvFilterReason = "advert sensor";
        }
      }
      // Filter B: Scope-GRP
      else if (cfg.filterRequireScopeGrp && isGrp && info.transport_code == 0)
        srvFilterReason = "no scope";
      // Filter C: scope whitelist
      else if (!scopeAllowed(srvRxBuf, srvRxExpect, info))
        srvFilterReason = "scope";
      // Filter D: group channels
      else if (isGrp && ch == &MC_PUBLIC_GRP && grpBlockPublic)
        srvFilterReason = "public ch";
      else if (isGrp && !ch && grpBlockOther)
        srvFilterReason = "other ch";

      if (srvFilterReason) {
        snprintf(srvLogBuf, sizeof(srvLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s  -> %s",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), srvRxExpect, info.path_len,
                 addr, srvFilterReason);
        logLine(srvLogBuf);
        radio.startReceive();
        break;
      }

      // 1. Consecutive-hop loop (path-based, FLOOD only)
      const uint8_t* consecEntry = nullptr;
      if (cfg.loopDetectConsecHops >= 2 && checkConsecHops(srvRxBuf, srvRxExpect, info, &consecEntry)) {
        char consecHex[7] = "";
        hashHex(consecEntry, info.hash_size, consecHex);
        snprintf(srvLogBuf, sizeof(srvLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s  -> consec (%sx%d)",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), srvRxExpect, info.path_len,
                 addr, consecHex, cfg.loopDetectConsecHops);
        logLine(srvLogBuf);
        radio.startReceive();
        break;
      }
      // 2. CRC-based loop (content duplicate)
      if (loopDetectCheck(loopTxCache, loopTxIdx, srvRxBuf, srvRxExpect)) {
        snprintf(srvLogBuf, sizeof(srvLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s  -> dup",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), srvRxExpect, info.path_len,
                 addr);
        logLine(srvLogBuf);
        radio.startReceive();
        break;
      }
      // 3. Payload-Dedup
      if (payloadDedupCheck(payloadTxCache, payloadTxIdx, srvRxBuf, srvRxExpect, info)) {
        snprintf(srvLogBuf, sizeof(srvLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s  -> payload-dup",
                 mcRouteName(info.route_type), mcTypeName(info.payload_type), srvRxExpect, info.path_len,
                 addr);
        logLine(srvLogBuf);
        radio.startReceive();
        break;
      }
      snprintf(srvLogBuf, sizeof(srvLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s",
               mcRouteName(info.route_type), mcTypeName(info.payload_type), srvRxExpect, info.path_len, addr);
      logLine(srvLogBuf);
      if (cfg.dutyCycleMaxPct > 0.0f && !dutyTxAllowed()) {
        logLine(String("[DUTY] TX blocked: ") + dutyGetPct() + "%, budget " + dutyBudgetMs + " ms");
        statAdd(statBlocked, info.payload_type, 1);
        radio.startReceive();
        break;
      }
      if (cfg.dutyCycleMaxPct > 0.0f && loadShedding) {
        float usedPct = dutyBudgetUsedPct();
        if (loadShedSkip(info.payload_type, usedPct)) {
          logLine(String("[DUTY] Load shedding: ") + mcTypeName(info.payload_type) + " skipped (budget " +
                  (int)usedPct + "% used)");
          statAdd(statShed, info.payload_type, 1);
          radio.startReceive();
          break;
        }
      }
      // Handle pending RX before TX – prevents a race between loopLoRa() and transmit()
      if (loraReceived) loopLoRa();
      radio.standby();
      dutyTxBegin();
      int txErr = loraTransmit(srvRxBuf, srvRxExpect);
      dutyTxEnd(info.payload_type);
      loraReceived = false; // discard spurious TX-DONE ISR / FIFO echo
      if (txErr != RADIOLIB_ERR_NONE)
        logLine(String("[LoRa] TX error: ") + txErr);
      else
        ledBlink(2);
      delay(TX_RX_TURNAROUND_MS);
      radio.startReceive();
      break;
    }
    case FRAME_TYPE_CONTROL:
      if (srvRxExpect >= 3 && srvRxBuf[0] == CTRL_CMD_CLIENT_HELLO) {
        strlcpy(srvClientName, (char*)&srvRxBuf[2], min((int)sizeof(srvClientName), (int)srvRxExpect - 1));
        logLine(String("[SRV] CLIENT_HELLO: \"") + srvClientName + "\" v" + srvRxBuf[1]);
      }
      break;
    case FRAME_TYPE_HEARTBEAT: {
      srvLastHbRecvMs = millis();
      if (srvRxExpect >= 12) {
        uint32_t uptime, heap;
        int16_t loraRssi;
        uint16_t duty;
        memcpy(&uptime, &srvRxBuf[0], 4);
        memcpy(&heap, &srvRxBuf[4], 4);
        memcpy(&loraRssi, &srvRxBuf[8], 2);
        memcpy(&duty, &srvRxBuf[10], 2);
        int16_t wifiRssi = 0, lorSnr = 0;
        if (srvRxExpect >= 14) memcpy(&wifiRssi, &srvRxBuf[12], 2);
        if (srvRxExpect >= 16) memcpy(&lorSnr, &srvRxBuf[14], 2);
        char verStr[12] = "";
        if (srvRxExpect >= 19)
          snprintf(verStr, sizeof(verStr), " v%d.%d.%d", srvRxBuf[16], srvRxBuf[17], srvRxBuf[18]);
        char radioStr[40] = "";
        if (srvRxExpect >= 23) {
          uint16_t loraBw;
          memcpy(&loraBw, &srvRxBuf[21], 2);
          snprintf(radioStr, sizeof(radioStr), " sf=%d cr=4/%d bw=%g", srvRxBuf[19], srvRxBuf[20],
                   loraBw / 100.0f);
        }
        char hbBuf[160];
        snprintf(hbBuf, sizeof(hbBuf),
                 "[HB] Client: uptime=%lus heap=%lu lora=%ddBm snr=%.1f wifi=%ddBm duty=%.2f%%%s%s",
                 (unsigned long)uptime, (unsigned long)heap, (int)loraRssi, lorSnr / 10.0f, (int)wifiRssi,
                 duty / 100.0f, radioStr, verStr);
        logLine(hbBuf);
      }
      break;
    }
    default:
      logLine(String("[SRV] Unknown frame: 0x") + String(srvRxType, HEX));
      break;
    }
    srvRxLen = 0;
    srvRxExpect = 0;
    srvRxType = 0;
  }
}

void tcpClientConnect() {
  tcpClient.stop();
  rxLen = 0;
  rxExpect = 0;
  rxType = 0;
  lastHbRecvMs = 0;
  logLine(String("[TCP] Connecting -> ") + cfg.bridgeHost + ":" + cfg.bridgePort + " (Backoff " +
          (tcpReconnectMs / 1000) + "s)");
  if (tcpClient.connect(cfg.bridgeHost, cfg.bridgePort)) {
    logLine("[TCP] Connected!");
    lastHbRecvMs = millis();
    tcpReconnectMs = TCP_RECONNECT_BASE_MS;
    sendClientHello();
  } else {
    tcpReconnectMs = min((uint32_t)(tcpReconnectMs * TCP_RECONNECT_FACTOR), (uint32_t)TCP_RECONNECT_MAX_MS);
    logLine(String("[TCP] Failed – next attempt in ") + (tcpReconnectMs / 1000) + "s");
  }
  lastReconnectMs = millis();
}

void tcpLoop() {
  if (cfg.bridgeMode != 1) return;

  if (!tcpClient.connected()) {
    if (millis() - lastReconnectMs > tcpReconnectMs) tcpClientConnect();
    return;
  }

  if (millis() - lastHbSentMs > HEARTBEAT_INTERVAL_MS) sendHeartbeat();

  if (lastHbRecvMs > 0 && millis() - lastHbRecvMs > HEARTBEAT_TIMEOUT_MS) {
    logLine("[HB] Timeout – connection closed");
    tcpClient.stop();
    lastHbRecvMs = 0;
    return;
  }

  while (tcpClient.connected() && tcpClient.available()) {
    if (rxExpect == 0) {
      if (rxLen < 3) {
        rxBuf[rxLen++] = (uint8_t)tcpClient.read();
        continue;
      }
      rxType = rxBuf[0];
      rxExpect = ((uint16_t)rxBuf[1] << 8) | rxBuf[2];
      rxLen = 0;
      if (rxExpect > FRAME_MAX) {
        logLine(String("[TCP] Invalid frame length: ") + rxExpect);
        rxExpect = 0;
        rxLen = 0;
        rxType = 0;
        break;
      }
      if (rxExpect == 0) {
        if (rxType == FRAME_TYPE_HEARTBEAT) lastHbRecvMs = millis();
        rxLen = 0;
        rxType = 0;
      }
      continue;
    }
    rxBuf[rxLen++] = (uint8_t)tcpClient.read();
    if (rxLen < rxExpect) continue;

    switch (rxType) {
    case FRAME_TYPE_LORA: {
      McPacketInfo info = parseMcPacket(rxBuf, rxExpect);
      logUnknownHex(rxBuf, rxExpect, info.payload_type);
      const NamedKey* ch = grpChannel(rxBuf, rxExpect, info);
      if (ch && info.payload_type == MC_PAYLOAD_GRP_TXT)
        msgStoreGroup(rxBuf, rxExpect, info, *ch, 0, 0, MSG_SRC_TCP);
      char addr[24 + FLT_NAME_MAX] = "";
      mcAddrStr(info, addr, sizeof(addr));
      addrAddChannel(addr, sizeof(addr), ch);
      char tcpLogBuf[128];
      snprintf(tcpLogBuf, sizeof(tcpLogBuf), "[TCP->LoRa] %-8s %-8s %3dB  hops=%d%s",
               mcRouteName(info.route_type), mcTypeName(info.payload_type), rxExpect, info.path_len, addr);
      logLine(tcpLogBuf);
      ledBlink(4);
      if (cfg.dutyCycleMaxPct > 0.0f && !dutyTxAllowed()) {
        logLine(String("[DUTY] TX blocked: ") + dutyGetPct() + "%, budget " + dutyBudgetMs + " ms");
        statAdd(statBlocked, info.payload_type, 1);
        radio.startReceive();
        break;
      }
      if (cfg.dutyCycleMaxPct > 0.0f && loadShedding) {
        float usedPct = dutyBudgetUsedPct();
        if (loadShedSkip(info.payload_type, usedPct)) {
          logLine(String("[DUTY] Load shedding: ") + mcTypeName(info.payload_type) + " skipped (budget " +
                  (int)usedPct + "% used)");
          statAdd(statShed, info.payload_type, 1);
          radio.startReceive();
          break;
        }
      }
      // Handle pending RX before TX – prevents a race between loopLoRa() and transmit()
      if (loraReceived) loopLoRa();
      radio.standby();
      dutyTxBegin();
      int txErr = loraTransmit(rxBuf, rxExpect);
      dutyTxEnd(info.payload_type);
      loraReceived = false; // discard spurious TX-DONE ISR / FIFO echo
      if (txErr != RADIOLIB_ERR_NONE)
        logLine(String("[LoRa] TX error: ") + txErr);
      else
        ledBlink(2);
      delay(TX_RX_TURNAROUND_MS);
      radio.startReceive();
      break;
    }
    case FRAME_TYPE_CONTROL:
      handleControlFrame(rxBuf, rxExpect);
      break;
    case FRAME_TYPE_HEARTBEAT:
      handleHeartbeat(rxBuf, rxExpect);
      break;
    default:
      logLine(String("[TCP] Unknown frame: 0x") + String(rxType, HEX));
      break;
    }
    rxLen = 0;
    rxExpect = 0;
    rxType = 0;
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Display  (Heltec V3 only)
// ─────────────────────────────────────────────────────────────────────────────
#ifdef HAS_DISPLAY
void displayPower(bool on) {
  displayOn = on;
  display.ssd1306_command(on ? 0xAF : 0xAE);
  if (on) displayOnAt = millis();
}

#ifdef HAS_BATTERY
// ── Battery measurement after Meshtastic (Power.cpp) ─────────────────────────────────
#define BATT_SAMPLES    15
#define BATT_READ_MS    5000
#define BATT_NO_BATT_MV 2800 // below: no battery detected
static const uint16_t BATT_OCV[11] = { 4190, 4050, 3990, 3890, 3800, 3720, 3630, 3530, 3420, 3300, 3100 };
static float battMv = 0;
static bool battInit = false;
static uint32_t battLastMs = 0;

static void battAdcEnable() {
#ifdef BATT_ADC_CTRL_AUTO
  pinMode(PIN_ADC_CTRL, INPUT);
  uint8_t en = !digitalRead(PIN_ADC_CTRL);
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, en);
#else
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, ADC_CTRL_ACTIVE);
#endif
  delay(10);
}

static void battAdcDisable() {
#ifdef BATT_ADC_CTRL_AUTO
  pinMode(PIN_ADC_CTRL, ANALOG);
#else
  digitalWrite(PIN_ADC_CTRL, !ADC_CTRL_ACTIVE);
#endif
}

// Measures at most every BATT_READ_MS, smooths like Meshtastic (low-pass 0.5)
static void battUpdate() {
  if (battInit && millis() - battLastMs < BATT_READ_MS) return;
  battLastMs = millis();
  analogSetPinAttenuation(PIN_VBAT_READ, ADC_2_5db);
  battAdcEnable();
  uint32_t sum = 0;
  for (int i = 0; i < BATT_SAMPLES; i++)
    sum += analogReadMilliVolts(PIN_VBAT_READ);
  battAdcDisable();
  float mv = (sum / (float)BATT_SAMPLES) * ADC_MULTIPLIER;
  if (!battInit) {
    battMv = mv;
    battInit = true;
  } else
    battMv += (mv - battMv) * 0.5f;
}

// Percentage from LiPo table (1 cell), -1 = no battery detected
static int battPercent() {
  if (battMv < BATT_NO_BATT_MV) return -1;
  float soc = 0;
  for (int i = 0; i < 11; i++) {
    if (BATT_OCV[i] <= battMv) {
      if (i == 0)
        soc = 100.0f;
      else
        soc = 100.0f / 10.0f * (10.0f - i + (battMv - BATT_OCV[i]) / (float)(BATT_OCV[i - 1] - BATT_OCV[i]));
      break;
    }
  }
  if (soc < 0) soc = 0;
  if (soc > 100) soc = 100;
  return (int)soc;
}

// Battery icon + percentage at the bottom right (y=53, right-aligned)
static void battDraw() {
  battUpdate();
  int pct = battPercent();
  if (pct < 0) return;
  String txt = String(pct) + "%";
  int tx = 128 - 6 * (int)txt.length();
  int ix = tx - 18; // 14 body + 2 cap + 2 gap
  display.drawRect(ix, 53, 14, 8, SSD1306_WHITE);
  display.fillRect(ix + 14, 55, 2, 4, SSD1306_WHITE);
  display.fillRect(ix + 2, 55, (pct * 10) / 100, 4, SSD1306_WHITE);
  display.setCursor(tx, 53);
  display.print(txt);
}
#endif

void updateDisplay() {
  if (displayOn && cfg.displayTimeout > 0 && millis() - displayOnAt > (uint32_t)cfg.displayTimeout * 1000) {
    displayPower(false);
    return;
  }
  if (!displayOn) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  if (WiFi.getMode() == WIFI_AP)
    display.print(String("AP:") + cfg.apSSID);
  else if (WiFi.status() == WL_CONNECTED)
    display.print(String("W:") + WiFi.SSID().substring(0, 17));
  else
    display.print("WiFi: ---");

  display.setCursor(0, 10);
  if (WiFi.getMode() == WIFI_AP)
    display.print(WiFi.softAPIP().toString());
  else if (WiFi.status() == WL_CONNECTED)
    display.print(WiFi.localIP().toString());
  else
    display.print("No IP");

  display.setCursor(0, 20);
  if (WiFi.status() == WL_CONNECTED) {
    display.print("RSSI:");
    display.print(WiFi.RSSI());
    display.print("dBm");
    if (cfg.bridgeMode == 1)
      display.print(tcpClient.connected() ? " TCP:OK" : " TCP:--");
    else if (cfg.bridgeMode == 2)
      display.print(srvClient && srvClient.connected() ? " SRV:OK" : " SRV:--");
  }

  display.drawLine(0, 30, 127, 30, SSD1306_WHITE);

  display.setCursor(0, 33);
  display.print("LR:");
  if (loraLastInfo.length() > 0) {
    display.print(loraLastRSSI);
    display.print("dBm SNR:");
    display.print((int)loraLastSNR);
  } else {
    display.print("waiting...");
  }

  display.setCursor(0, 43);
  display.print(loraLastInfo.length() > 0 ? loraLastInfo.substring(0, 21) : "---");

  if (cfg.dutyCycleMaxPct > 0.0f) {
    display.setCursor(0, 53);
    display.print("DC:");
    display.print(dutyGetPct(), 1);
    display.print("%");
  }

#ifdef HAS_BATTERY
  battDraw();
#endif

  display.display();
}
#endif // HAS_DISPLAY

// Release pins held during deep sleep (see goDeepSleep) at startup
static void releasePin(int pin) {
  if (pin < 0) return;
  if (rtc_gpio_is_valid_gpio((gpio_num_t)pin))
    rtc_gpio_hold_dis((gpio_num_t)pin);
  else
    gpio_hold_dis((gpio_num_t)pin);
}
void releaseHolds() {
  releasePin(LORA_NSS);
#ifdef HAS_LORA_FEM
  releasePin(LORA_PA_POWER);
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  Button + deep sleep  (Heltec V3 only)
// ─────────────────────────────────────────────────────────────────────────────
#ifdef HAS_BUTTON
void handleButton() {
  static bool lastState = HIGH;
  bool cur = digitalRead(PIN_BUTTON);
  if (lastState == HIGH && cur == LOW) {
    btnPressedAt = millis();
    btnHeld = true;
  }
  if (btnHeld && cur == LOW && millis() - btnPressedAt >= LONG_PRESS_MS) goDeepSleep();
  if (lastState == LOW && cur == HIGH) {
    if (btnHeld && millis() - btnPressedAt < LONG_PRESS_MS) {
#ifdef HAS_DISPLAY
      if (!displayOn)
        displayPower(true);
      else
        displayOnAt = millis();
#endif
    }
    btnHeld = false;
  }
  lastState = cur;
}

// Set a pin to a level and hold it during deep sleep (RTC pads: rtc_gpio_hold, otherwise gpio_hold)
void holdPin(int pin, int level) {
  if (pin < 0) return;
  if (rtc_gpio_is_valid_gpio((gpio_num_t)pin)) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, level);
    rtc_gpio_hold_en((gpio_num_t)pin);
  } else {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, level);
    gpio_hold_en((gpio_num_t)pin);
  }
}

void goDeepSleep() {
  logLine("[SYS] Deep Sleep...");
#ifdef HAS_DISPLAY
  display.clearDisplay();
  display.setCursor(20, 25);
  display.print("Sleeping...");
  display.display();
  delay(800);
  displayPower(false);
#endif
  tcpClient.stop();
  WiFi.disconnect(true);
  radio.sleep();

  // Hold levels during deep sleep (as MeshCore does), otherwise the pins float
  // and the radio chip or FEM keep drawing current.
  holdPin(LORA_NSS, HIGH); // radio chip inactive
#ifdef HAS_LORA_FEM
  holdPin(LORA_PA_POWER, LOW); // FEM supply (V4) off
#endif
#ifdef HAS_VEXT
  digitalWrite(PIN_VEXT, !PIN_VEXT_ACTIVE); // Vext (OLED) off, without hold (as Meshtastic does)
#endif

  Serial.flush();
  delay(100);
  // No wakeup source, as in MeshCore: wake up only via reset/USB
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_deep_sleep_start();
}
#endif // HAS_BUTTON

// ─────────────────────────────────────────────────────────────────────────────
//  setup()
// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // Release levels held after deep sleep (see goDeepSleep)
  gpio_deep_sleep_hold_dis();
  releaseHolds();

  // LED
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LED_INACTIVE);

#ifdef HAS_LORA_FEM
  femInit();
#endif
#ifdef HAS_VEXT
  // VEXT on (powers the OLED)
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, PIN_VEXT_ACTIVE);
#endif
#ifdef HAS_BUTTON
  // Button
  pinMode(PIN_BUTTON, INPUT_PULLUP);
#endif
#ifdef HAS_DISPLAY
  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false)) Serial.println("[OLED] Init failed!");
  display.clearDisplay();
  display.display();
#endif

  loadSettings();

  // Initialise the WDT before startWiFi – wifiTryConnect/wifiWait call reset()
  {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    esp_task_wdt_config_t wdt_cfg = { .timeout_ms = (uint32_t)cfg.wdtTimeoutS * 1000,
                                      .idle_core_mask = 0,
                                      .trigger_panic = true };
    esp_task_wdt_reconfigure(&wdt_cfg);
#else
    esp_task_wdt_init(cfg.wdtTimeoutS, true);
#endif
    esp_task_wdt_add(NULL);
    logLine(String("[WDT] ") + cfg.wdtTimeoutS + "s");
  }

  // Initialise the WiFi stack before webServer.begin() – lwIP needs an
  // initialised stack, otherwise an assertion fails in xQueueSemaphoreTake
  WiFi.mode(WIFI_STA);

  // Register routes + start the web server BEFORE startWiFi() –
  // wifiStartAP() calls handleClient(), so the server must already be
  // running before we possibly enter the AP wait loop
  webCb.onSave = []() { saveSettings(); };
  webCb.onWifiChange = []() { deferredAction = DEFER_WIFI; };
  webCb.onLoraChange = []() { deferredAction = DEFER_LORA; };
  webCb.onBridgeChange = []() { deferredAction = DEFER_BRIDGE; };
  webCb.onSystemChange = []() { deferredAction = DEFER_SYSTEM; };
  setupWebRoutes(webServer, cfg, webCb);
  webServer.begin();
  logLine(String("[SYS] Board: ") + BOARD_NAME);
  logLine("[Web] Server on :80");

// Start display and LoRa before the (blocking) WiFi setup
#ifdef HAS_DISPLAY
  displayPower(true);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("MESHBridge v" MESHBRIDGE_VERSION);
  display.setCursor(0, 16);
  display.print("Connecting to WiFi...");
  display.display();
#endif
  setupLoRa();

  startWiFi();

  if (cfg.bridgeMode == 1) {
    logLine("[TCP] Client mode active");
    tcpClientConnect();
  } else if (cfg.bridgeMode == 2) {
    serverBegin();
  }

  dutyBegin();
#ifdef HAS_DISPLAY
  displayPower(true);
#endif
  logLine("[SYS] MESHBridge v" MESHBRIDGE_VERSION " – boot complete.");
}

// ─────────────────────────────────────────────────────────────────────────────
//  loop()
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
  esp_task_wdt_reset();

#ifdef HAS_BUTTON
  handleButton();
#endif
  ledLoop();
  webServer.handleClient();

  // Deferred actions: execute after handleClient()
  if (deferredAction != DEFER_NONE) {
    DeferredAction action = deferredAction;
    deferredAction = DEFER_NONE;
    switch (action) {
    case DEFER_WIFI:
      // Close bridge connections cleanly
      tcpClient.stop();
      serverStop();
      // Disconnect WiFi and reconnect with the new credentials
      WiFi.disconnect(true);
      delay(200);
      startWiFi();
      // Restart the bridge after a successful WiFi reconnect
      if (WiFi.status() == WL_CONNECTED || WiFi.getMode() == WIFI_AP) {
        if (cfg.bridgeMode == 1) {
          tcpReconnectMs = TCP_RECONNECT_BASE_MS;
          tcpClientConnect();
        } else if (cfg.bridgeMode == 2) {
          serverBegin();
        }
      }
      break;
    case DEFER_LORA:
      setupLoRa();
      break;
    case DEFER_BRIDGE:
      // Stop everything, then start according to the new mode
      tcpClient.stop();
      serverStop();
      if (cfg.bridgeMode == 1) {
        tcpReconnectMs = TCP_RECONNECT_BASE_MS;
        tcpClientConnect();
      } else if (cfg.bridgeMode == 2) {
        serverBegin();
      }
      break;
    case DEFER_SYSTEM:
      // (system settings take effect directly via cfg.*)
      break;
    default:
      break;
    }
  }

  if (WiFi.getMode() == WIFI_STA && WiFi.status() != WL_CONNECTED) {
    static uint32_t lastWifiCheck = 0;
    if (millis() - lastWifiCheck > 30000) {
      lastWifiCheck = millis();
      logLine("[WiFi] Connection lost – starting reconnect");
      startWiFi();
    }
  }

  loopLoRa();
  tcpLoop();
  serverLoop();

#ifdef HAS_DISPLAY
  static uint32_t lastDisp = 0;
  if (millis() - lastDisp > 1000) {
    updateDisplay();
    lastDisp = millis();
  }
#endif
}
