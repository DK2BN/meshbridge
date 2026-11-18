// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

#pragma once
// Board variant BOARD_HELTEC_V3 – included by meshbridge.ino

// ── Heltec WiFi LoRa 32 V3.1 / V3.2 ────────────────────────────────────────────────────────────────────
// Pins confirmed via MeshCore repo variants/heltec_v3/platformio.ini
#define BOARD_NAME "Heltec V3"
#define HAS_DISPLAY
#define HAS_BUTTON
#define HAS_VEXT

#define PIN_BUTTON                0
#define PIN_VEXT                  36
#define PIN_VEXT_ACTIVE           LOW // active LOW = peripherals on
#define PIN_OLED_RST              21
#define OLED_SDA                  17
#define OLED_SCL                  18

#define PIN_LED                   35 // active HIGH
#define LED_ACTIVE                HIGH
#define LED_INACTIVE              LOW

#define LORA_NSS                  8
#define LORA_RST                  RADIOLIB_NC // not wired on Heltec V3
#define LORA_DIO1                 14
#define LORA_BUSY                 13
#define LORA_MOSI                 10
#define LORA_MISO                 11
#define LORA_SCK                  9
#define LORA_RXEN                 RADIOLIB_NC // RF-Switch via DIO2

#define SX126X_USE_DIO2_RF_SWITCH // setDio2AsRfSwitch(true)
#define SX126X_TCXO_VOLTAGE       1.8f
#define SX126X_CURRENT_LIMIT      140.0f
#define SPI_BUS                   FSPI

// Battery measurement (voltage divider on GPIO1, divider switchable via GPIO37)
// As in Meshtastic: the polarity of GPIO37 is detected automatically (V3.1/V3.2)
#define HAS_BATTERY
#define PIN_VBAT_READ 1
#define PIN_ADC_CTRL  37
#define BATT_ADC_CTRL_AUTO
#define ADC_MULTIPLIER (4.9f * 1.045f) // from the Meshtastic variant, not measured
