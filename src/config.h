// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

/*
 * config.h  –  MESHBridge Firmware
 *
 * Central configuration file: settings struct + default values.
 * Included by meshbridge.ino AND web_frontend.h –
 * must be included BEFORE web_frontend.h.
 *
 * ┌─────────────────────────────────────────────────────────────────────────┐
 * │  Change all defaults ONLY here, nowhere else.                          │
 * │  ALWAYS append new fields to the end of the struct (NVS compatibility).│
 * └─────────────────────────────────────────────────────────────────────────┘
 *
 * Hard-coded constants (not in settings):
 *   LORA_PREAMBLE(sf)   – preamble symbols as in MeshCore, derived from the SF
 *   LORA_BW_TABLE       – bandwidths supported by the SX1262 (used by loraParamsValid)
 *   MESHBRIDGE_FOOTER     – footer in the web frontend (HTML allowed)
 *
 * NVS note: from v1.5.0 onwards, new fields are appended to the end.
 * If the size differs, defaults are loaded (no partial loading).
 */
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

#define MESHBRIDGE_VERSION "1.8.0"

// MeshCore uses a longer preamble for low spreading factors (32 for SF8 and below, 16 otherwise)
#define LORA_PREAMBLE(sf)  ((sf) <= 8 ? 32 : 16)

// Bandwidths supported by the SX1262 in kHz (RadioLib SX126x::setBandwidth)
static const float LORA_BW_TABLE[] = {
  7.8f, 10.4f, 15.6f, 20.8f, 31.25f, 41.7f, 62.5f, 125.0f, 250.0f, 500.0f
};

// Plausibility check for LoRa parameters: SF 5-12, CR 5-8 (4/5..4/8), BW from the table above
static inline bool loraParamsValid(int sf, int cr, float bw) {
  if (sf < 5 || sf > 12 || cr < 5 || cr > 8) return false;
  for (float b : LORA_BW_TABLE)
    if (fabsf(bw - b) < 0.01f) return true;
  return false;
}

// Default TX power (dBm at the SX1262 output).
// Heltec V4: the external PA amplifies (10 => approx. 22 dBm, 22 => approx. 28 dBm radiated);
// 868 MHz: observe national limits.
#ifdef BOARD_HELTEC_V4
#define LORA_POWER_DEFAULT 10
#else
#define LORA_POWER_DEFAULT 22
#endif

// Web frontend footer (HTML allowed, shown on all pages)
#define MESHBRIDGE_FOOTER                     \
  "&copy; 2026 Bastian Kühn, DK2BN &ndash; " \
  "<a href='https://www.2bn.de/meshbridge' style='color:#87A35C' target='_blank'>www.2bn.de/meshbridge</a>"

// MeshCore ADVERT node types (from AdvertDataHelpers.h)
#define ADV_TYPE_CHAT     1
#define ADV_TYPE_REPEATER 2
#define ADV_TYPE_ROOM     3
#define ADV_TYPE_SENSOR   4

// Public channel messages: ring buffer in RAM, shown on the /messages page
#define MSG_BUF_COUNT     35
#define MSG_TEXT_MAX      161  // MeshCore text limit (160) + terminator
#define MSG_SRC_LORA      0x01 // received via LoRa
#define MSG_SRC_TCP       0x02 // received via the TCP bridge

// Scope whitelist and hashtag channel list (/filter page)
#define FLT_LIST_MAX      8                             // max. names per list
#define FLT_NAME_MAX      31                            // name incl. '#' + terminator (MeshCore region name)
#define FLT_LIST_STR_MAX  (FLT_LIST_MAX * FLT_NAME_MAX) // stored comma-separated list

struct PublicMsg {
  uint32_t rxMs;   // millis() at reception
  uint32_t sentTs; // sender timestamp (duplicate detection)
  uint16_t mac;    // packet MAC (duplicate detection)
  int16_t rssi;    // LoRa only
  float snr;       // LoRa only
  uint8_t hops;
  uint8_t src;             // MSG_SRC_* bits
  char text[MSG_TEXT_MAX]; // "name: message"
  char chan[FLT_NAME_MAX]; // channel name ("Public" or "#name")
};

// =============================================================================
//  SETTINGS STRUCT
// =============================================================================
struct Settings {

  // ── WiFi ───────────────────────────────────────────────────────────────────
  char wifi1SSID[32]; // network 1 SSID
  char wifi1Pass[64]; // network 1 password
  char wifi2SSID[32]; // network 2 SSID
  char wifi2Pass[64]; // network 2 password
  char wifi3SSID[32]; // network 3 SSID
  char wifi3Pass[64]; // network 3 password
  bool apEnable;      // start AP mode if no WiFi is reachable
  char apSSID[32];    // AP SSID
  char apPass[32];    // AP password

  // ── LoRa ───────────────────────────────────────────────────────────────────
  float loraFreq;     // frequency  MHz
  int loraSF;         // Spreading Factor  5–12
  float loraBW;       // Bandwidth  kHz
  int loraPower;      // TX Power  dBm  2–22
  int loraCR;         // Coding Rate  5=4/5 … 8=4/8
  bool loraRxBoosted; // RX Boosted Gain

  // ── TCP Bridge ─────────────────────────────────────────────────────────────
  // bridgeMode: 0 = disabled, 1 = client, 2 = server
  int bridgeMode;
  char bridgeHost[64];  // client: server IP or hostname
  int bridgePort;       // client: server TCP port
  int bridgeListenPort; // server: port to listen on
  char deviceName[16];  // CLIENT_HELLO name  max. 15 characters + \0

  // ── Loop detection (server mode only, both paths) ────────────────────────
  int loopDetectCacheSize;  // cache entries  (8–256)
  int loopDetectWindowMs;   // time window ms  (1000–30000)
  int loopDetectThreshold;  // threshold CRC loop  (2–10)
  int loopDetectConsecHops; // threshold consecutive loop  (2–8)

  // ── Payload dedup (server mode only, both paths) ─────────────────────────
  // cache size is taken from loopDetectCacheSize
  int payloadDedupWindowMs;  // time window ms  (1000–60000)
  int payloadDedupThreshold; // threshold  (2–10)

  // ── Receive filter ────────────────────────────────────────────────────────
  // General filters (all modes, LoRa RX path)
  int filterMaxHops; // max. hop count    0    = disabled
  int filterMinRssi; // min. RSSI  dBm    0    = disabled
  int filterMaxRssi; // max. RSSI  dBm    0    = disabled
  int filterMinSnr;  // min. SNR   dB     -999 = disabled
  // ADVERT filters (all modes, both paths)
  bool filterBlockZerohopAdvert;  // block ADVERT with hop_count==0
  int filterAdvertMaxHops;        // max. hops for ADVERT  0 = disabled
  bool filterBlockAdvertChat;     // block ADVERT node type chat
  bool filterBlockAdvertRepeater; // block ADVERT node type repeater
  bool filterBlockAdvertRoom;     // block ADVERT node type room
  bool filterBlockAdvertSensor;   // block ADVERT node type sensor
  // Scope filter (all modes, both paths)
  bool filterRequireScopeGrp; // block GRP_TXT + GRP_DATA without transport scope

  // ── LED ────────────────────────────────────────────────────────────────────
  // Modes: 0=off  1=LoRa RX  2=LoRa TX  3=LoRa RX+TX
  //       4=TCP RX  5=TCP TX  6=TCP RX+TX
  bool ledEnable;
  int ledMode;
  int ledBlinkMs;

  // ── Duty Cycle ─────────────────────────────────────────────────────────────
  float dutyCycleMaxPct; // max. TX time share %  0 = disabled

  // ── Watchdog ───────────────────────────────────────────────────────────────
  int wdtTimeoutS;

  // ── Display ────────────────────────────────────────────────────────────────
  int displayTimeout; // auto-off after N seconds  0 = always on

  // ── Web authentication ──────────────────────────────────────────────────
  bool webAuthEnable;   // Basic Auth on/off (username is always "admin")
  char webAuthPass[32]; // password for the web frontend

  // ══════════════════════════════════════════════════════════════════════════
  //  FROM HERE ON: always append new fields – NVS compatibility from v1.5.0
  // ══════════════════════════════════════════════════════════════════════════
};

// =============================================================================
//  DEFAULT VALUES
// =============================================================================
static const Settings DEFAULT_SETTINGS = {

  // ── WiFi ───────────────────────────────────────────────────────────────────
  /* wifi1SSID     */ "",
  /* wifi1Pass     */ "",
  /* wifi2SSID     */ "",
  /* wifi2Pass     */ "",
  /* wifi3SSID     */ "",
  /* wifi3Pass     */ "",
  /* apEnable      */ true,
  /* apSSID        */ "meshbridge",
  /* apPass        */ "meshbridge",

  // ── LoRa ───────────────────────────────────────────────────────────────────
  /* loraFreq      */ 869.618f,
  /* loraSF        */ 8,
  /* loraBW        */ 62.5f,
  /* loraPower     */ LORA_POWER_DEFAULT,
  /* loraCR        */ 8,
  /* loraRxBoosted */ true,

  // ── TCP Bridge ─────────────────────────────────────────────────────────────
  /* bridgeMode        */ 0,
  /* bridgeHost        */ "bridge.example.com",
  /* bridgePort        */ 1155,
  /* bridgeListenPort  */ 1155,
  /* deviceName        */ "meshbridge-node",

  // ── Loop detection ─────────────────────────────────────────────────────────
  /* loopDetectCacheSize  */ 64,
  /* loopDetectWindowMs   */ 8000,
  /* loopDetectThreshold  */ 2,
  /* loopDetectConsecHops */ 2,

  // ── Payload dedup ──────────────────────────────────────────────────────────
  /* payloadDedupWindowMs  */ 15000,
  /* payloadDedupThreshold */ 2,

  // ── Receive filter ────────────────────────────────────────────────────────
  /* filterMaxHops             */ 0,
  /* filterMinRssi             */ 0,
  /* filterMaxRssi             */ 0,
  /* filterMinSnr              */ -999,
  /* filterBlockZerohopAdvert  */ false,
  /* filterAdvertMaxHops       */ 0,
  /* filterBlockAdvertChat     */ false,
  /* filterBlockAdvertRepeater */ false,
  /* filterBlockAdvertRoom     */ false,
  /* filterBlockAdvertSensor   */ false,
  /* filterRequireScopeGrp     */ false,

  // ── LED ────────────────────────────────────────────────────────────────────
  /* ledEnable  */ true,
  /* ledMode    */ 3,
  /* ledBlinkMs */ 100,

  // ── Duty Cycle ─────────────────────────────────────────────────────────────
  /* dutyCycleMaxPct */ 10.0f,

  // ── Watchdog ───────────────────────────────────────────────────────────────
  /* wdtTimeoutS */ 60,

  // ── Display ────────────────────────────────────────────────────────────────
  /* displayTimeout */ 0,

  // ── Web authentication ──────────────────────────────────────────────────
  /* webAuthEnable */ false,
  /* webAuthPass   */ "meshbridge",
};
