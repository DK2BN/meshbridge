# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [1.9.0] - 2026-12-02

### Added

- Receive filter on the `/filter` page: minimum path hash size (1, 2 or 3 bytes, default: 1 = off). Flood packets (`FLOOD`, `T-FLOOD`) of all types with narrower path hashes are blocked on the LoRa receive path, including packets with 0 hops. Log reason `hash size`. The setting is stored in its own NVS key, existing settings stay valid.

### Changed

- Load shedding works in three stages of used duty cycle budget: from 50 % `ADVERT`, `REQ`, `CONTROL`, `TRACE` and the payload types not defined by MeshCore (`0x0C`-`0x0E`) are skipped, from 75 % `RESP`, `ANON_REQ` and `RAW_CUSTOM`, from 90 % `GRP_TXT` and `GRP_DATA` (previously 85 %, together with `RAW_CUSTOM`). `TXT`, `ACK`, `PATH` and `MULTIPART` are sent until the budget is exhausted. The `/airtime` page marks the three stages in yellow, orange and red, with a legend of the packet types dropped from each stage.
- Log lines show path entries in full width (1-3 bytes): the last forwarder of flood packets (`src=` or before `->`) and the next hop of direct packets (`next=`). Hashes from the payload stay 1 byte.

### Fixed

- Loop detection compares the full hop hash for 2- and 3-byte path hashes. Previously only the first byte was compared, so two different repeaters with the same first byte in a row were treated as a loop. The `consec` log line shows the full hash.

## [1.8.0] - 2026-11-21

### Added

- Optional load shedding on the `/system` page (default: off): from 50 % used duty cycle budget adverts are no longer sent, from 85 % group messages (`GRP_TXT`, `GRP_DATA`) and `RAW_CUSTOM` packets. All other packet types are sent until the budget is exhausted. Skipped packets consume no budget. The setting is stored in its own NVS key, existing settings stay valid.
- `/airtime` page: transmitted LoRa packets per packet type for the last hour or since boot, shown as coloured bars (share of transmit time and packet count) and a table. With a duty cycle limit it also shows the used budget and blocked packets, with load shedding the thresholds and skipped packets. Refreshes every 30 s.
- Receive filter on the `/filter` page (default: off): block payload types not defined by MeshCore (`0x0C`-`0x0E`) on the LoRa receive path. Log reason `unknown type`. The setting is stored in its own NVS key, existing settings stay valid.
- Scope whitelist on the `/filter` page: up to 8 allowed hashtag scopes. `T-FLOOD` packets whose transport code matches none of them are blocked (log reason `scope`), as MeshCore repeaters do with their regions. Empty list: check disabled.
- Group filter on the `/filter` page: block the public channel (`public ch`), block other groups, i.e. private channels and hashtag channels not in the list (`other ch`), and a list of up to 8 hashtag channels that are always forwarded. Default: off, empty list. Lists and switches are stored in their own NVS keys, existing settings stay valid.
- Log lines of group packets show the name of a recognised channel (`Public`, `#name`).
- The `/messages` page also shows messages of the hashtag channels from the group filter list; the info line ends with the channel name. Page title "Channel messages".
- Packets with a payload type not defined by MeshCore (`0x0C`-`0x0E`) get an additional log line with their first 24 bytes in hex (`[HEX] 0x0e 189B: 3a 01 5d ...`).

### Changed

- The `/messages` page also shows public channel messages received through the TCP bridge (including filtered ones). A message received via both LoRa and TCP is shown once; the info line shows the source (`LoRa`, `TCP` or `LoRa + TCP`).
- The duty cycle limit uses a token bucket as in MeshCore instead of a fixed one-hour window: the transmit budget equals the configured share of one hour, refills continuously and is full after boot. A transmission requires at least half the airtime of a 255-byte packet (min. 100 ms) as budget. The reported duty cycle (heartbeat, log, display) is the measured transmit time of approximately the last hour, without jumps at window changes. The log message for a blocked transmission also shows the remaining budget.
- The `[TCP->LoRa]` log lines show the hop count (`hops=`) like the LoRa log lines.
- Packets that MeshCore itself discards are always dropped on the LoRa receive path: unsupported version (log reason `version`), invalid path (hash size 4, path longer than 64 bytes or than the packet, `bad path`) and payload larger than 184 bytes (`too big`).

### Removed

- The inaccurate "EU868 SRD" duty cycle hint on the `/system` page.

### Fixed

- The Copy button on the `/log` page works over HTTP and briefly turns green after copying.
- Adverts show the sender hash from the first public key byte instead of a byte inside the signature (log and display).
- The scope filter treats group packets with transport code `0000` as without scope, as MeshCore does.
- DIRECT packets no longer show a path entry as sender (`src=`). For DIRECT routes the first path entry is the next hop; log and display show it as `next=` (log) or `>` (display).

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
