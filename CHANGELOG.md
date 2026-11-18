# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [1.7.0] - 2026-11-18

### Added

- `LICENSE` file (GPL-3.0-or-later) and SPDX license headers in the source files.
- Public channel messages: text messages of the MeshCore public channel received via LoRa (after the receive filters) are decrypted, kept in a RAM ring buffer (last 35, duplicates removed) and shown on the new `/messages` page of the web frontend.
- `SET_LORA` control command (`0x02`): the server can change SF, CR and BW of a client. The values are checked for plausibility (SF 5-12, CR 5-8, BW from the SX1262 table) and stored permanently. The command is only applied if "Allow remote LoRa changes" is enabled on the client's `/bridge` page (default: off). After applying new values the client sends a heartbeat immediately.
- The heartbeat carries the LoRa SF, CR and BW (23 bytes, appended after the firmware version). The server log line shows them.

### Changed

- The `/lora` page rejects invalid SF, CR and bandwidth values instead of clamping them or saving them unchecked.

## [1.6.0] - 2026-11-13

### Changed

- LoRa preamble now depends on the spreading factor (32 symbols for SF8 and below, 16 for SF9 and above), matching MeshCore.
