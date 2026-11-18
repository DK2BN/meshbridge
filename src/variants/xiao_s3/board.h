// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Bastian Kühn, DK2BN (www.2bn.de)

#pragma once
// Board variant BOARD_XIAO_S3 – included by meshbridge.ino

// ── Seeed XIAO ESP32S3 + Wio-SX1262 (Non-Kit) ──────────────────────
// No display, no button – HAS_DISPLAY / HAS_BUTTON deliberately NOT defined
#define BOARD_NAME           "XIAO ESP32S3"

#define PIN_LED              21 // active LOW (onboard LED XIAO)
#define LED_ACTIVE           LOW
#define LED_INACTIVE         HIGH

#define LORA_NSS             5 // D4
#define LORA_RST             3 // D2
#define LORA_DIO1            2 // D1
#define LORA_BUSY            4 // D3
#define LORA_MOSI            9
#define LORA_MISO            8
#define LORA_SCK             7
#define LORA_RXEN            6 // D5 – separate RX enable pin

// XIAO ESP32S3: pins 7/8/9 are on FSPI (SPI2), not HSPI (SPI3)
// Original bridge code: SPIClass spi; (no argument = FSPI on ESP32-S3)
#define SPI_BUS              FSPI

#define SX126X_TCXO_VOLTAGE  1.8f
#define SX126X_CURRENT_LIMIT 140.0f
