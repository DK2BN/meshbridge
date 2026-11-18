// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

#pragma once
// Board variant BOARD_HELTEC_V4 – included by meshbridge.ino

// ── Heltec WiFi LoRa 32 V4 bis V4.3 (868 MHz, OLED variant) ───────────────────
// Pins/settings taken from MeshCore variants/heltec_v4/platformio.ini
// (as of a366955). TFT variant not supported.
// Differences from V3: LoRa RST wired, external FEM
// (GC1109 = V4 to V4.2, KCT8103L = V4.3, auto-detection via GPIO2), SX126x register patch.
#define BOARD_NAME "Heltec V4"
#define HAS_DISPLAY
#define HAS_BUTTON
#define HAS_VEXT

#define PIN_BUTTON 0
#define PIN_VEXT   36
#define PIN_VEXT_ACTIVE \
  LOW // as V3: LOW = peripherals (OLED) on; MeshCore leaves Vext at LOW, Meshtastic: VEXT_ON_VALUE LOW
#define PIN_OLED_RST 21
#define OLED_SDA     17
#define OLED_SCL     18

#define PIN_LED      35 // active HIGH
#define LED_ACTIVE   HIGH
#define LED_INACTIVE LOW

#define LORA_NSS     8
#define LORA_RST     12
#define LORA_DIO1    14
#define LORA_BUSY    13
#define LORA_MOSI    10
#define LORA_MISO    11
#define LORA_SCK     9
#define LORA_RXEN    RADIOLIB_NC // RF switch via DIO2 (drives GC1109 CTX)

// External front end (FEM)
#define HAS_LORA_FEM
#define LORA_PA_POWER             7  // VFEM_Ctrl: LDO supply of the FEM (HIGH = on)
#define LORA_PA_EN                2  // GC1109 CSD  / KCT8103L CSD (HIGH = on); also used for FEM detection
#define LORA_PA_TX_EN             46 // GC1109 CPS (HIGH = full PA, LOW = bypass)
#define LORA_KCT_CTX              5  // KCT8103L CTX (TX: HIGH, RX: LOW = LNA on, HIGH = bypass)

#define SX126X_USE_DIO2_RF_SWITCH // setDio2AsRfSwitch(true)
#define SX126X_REGISTER_PATCH     // Register 0x8B5 |= 1 (better RX)
#define SX126X_TCXO_VOLTAGE       1.8f
#define SX126X_CURRENT_LIMIT      140.0f
// TX power: setting 10 dBm => approx. 22 dBm output, 22 dBm => approx. 28 dBm
// (FEM gain). Default for V4: see config.h (LORA_POWER_DEFAULT).
#define SPI_BUS                   FSPI // MeshCore: SPIClass without argument = FSPI

// Battery measurement (voltage divider on GPIO1, divider switchable via GPIO37)
#define HAS_BATTERY
#define PIN_VBAT_READ   1
#define PIN_ADC_CTRL    37
#define ADC_CTRL_ACTIVE HIGH
#define ADC_MULTIPLIER  (4.9f * 1.045f) // from the Meshtastic variant, not measured
