# MESHBridge

MESHBridge connects two MeshCore sites over the internet. An ESP32-S3 with an SX1262 radio module receives LoRa packets and forwards them via TCP to its counterpart. The counterpart transmits them again via LoRa. This way, geographically separated mesh networks can be joined into a single network.

Configuration, status and log are available through a built-in web frontend. The frontend has no external dependencies and automatically follows the browser's light or dark mode.

> Unofficial community project.

<!-- Insert screenshots of the web frontend here, e.g. from docs/screenshots/ -->

## Contents

- [Features](#features)
- [Topology](#topology)
- [Supported hardware](#supported-hardware)
- [Installation](#installation)
- [First start](#first-start)
- [Web frontend](#web-frontend)
- [Settings and defaults](#settings-and-defaults)
- [How it works](#how-it-works)
- [TCP protocol](#tcp-protocol)
- [License](#license)

## Features

- **LoRa receive and transmit** via SX1262 (frequency, spreading factor, bandwidth, coding rate, transmit power and RX boosted gain are configurable)
- **TCP bridge** in client or server mode (or disabled)
- **Automatic reconnect** of the TCP connection with exponential backoff (5 s to 5 min)
- **Heartbeat** in both directions with status data (uptime, free heap, LoRa RSSI/SNR, WiFi RSSI, duty cycle, firmware version, LoRa SF/CR/BW)
- **Loop detection** (consecutive hops and CRC duplicates) and **payload deduplication** in server mode
- **Receive filters** by hop count, RSSI, SNR, payload type, ADVERT type, ADVERT hops, transport scope and group channel
- **Duty cycle limit** for transmit time (window: 1 hour)
- **WiFi with up to three networks** and an automatic access point as fallback
- **Web frontend** with optional password protection (HTTP Basic Auth, user `admin`)
- **Log** in a ring buffer, viewable in the browser
- **Channel messages** (public channel and hashtag channels) received via LoRa, viewable in the browser
- **Watchdog**, status LED and (Heltec) OLED display with auto-off

## Topology

MESHBridge works point to point: one **server** and one **client**.

```
 LoRa mesh A  <--LoRa-->  [MESHBridge server]  <==TCP==>  [MESHBridge client]  <--LoRa-->  LoRa mesh B
                          public IP /                      can be behind NAT
                          port forwarding
```

- The **server** listens on a TCP port (default `1155`) and accepts exactly **one** client at a time. It must be reachable from the internet, i.e. via a public IP or a port forward, possibly together with DynDNS.
- The **client** establishes the connection to the server and can therefore sit behind NAT.

A point-to-multipoint variant with an experimental Python server is possible in principle, but is not part of this project.

## Supported hardware

| Board | Display | Button | Note |
|---|---|---|---|
| Heltec WiFi LoRa 32 V3.1 / V3.2 (ESP32-S3 + SX1262) | OLED 128×64 | yes | Default board |
| Heltec WiFi LoRa 32 V4 to V4.3 (868 MHz) | OLED 128×64 | yes | (OLED variant only; external PA/LNA: GC1109 up to V4.2, KCT8103L from V4.3) |
| Seeed XIAO ESP32S3 + Wio-SX1262 | no | no | LED active LOW, dedicated RXEN pin |

The pin assignments and board-specific settings are stored per board in `src/variants/<board>/board.h` (`heltec_v3`, `heltec_v4`, `xiao_s3`). Another board is added there as a new variant.

**Heltec V4:** The firmware detects the FEM type (GC1109 or KCT8103L) automatically. The default transmit power here is **10 dBm** (≈ 22 dBm radiated through the PA); 22 dBm would correspond to ≈ 28 dBm and exceed 500 mW ERP (27 dBm ERP) even before antenna gain or losses.

## Installation

The firmware can be built with the **Arduino IDE** or with **PlatformIO**.

1. Clone the repository. The source code is in `src/` (`meshbridge.ino`, `config.h`, `web_frontend.h`).
2. Install the ESP32-S3 board support in the Arduino IDE.
3. Install the libraries:
   - **RadioLib**
   - **Adafruit SSD1306** and **Adafruit GFX** (Heltec only)
4. Select the board in `src/meshbridge.ino`. Exactly one of the lines must be active:
   ```cpp
   #define BOARD_HELTEC_V3
   // #define BOARD_HELTEC_V4
   // #define BOARD_XIAO_S3
   ```
5. Select the matching board in the Arduino IDE and flash the firmware.

### PlatformIO

The repo root contains a `platformio.ini` with one env per board (uses the platform `espressif32@6.11.0`). The board is set by a build flag, so the `#define` lines in `meshbridge.ino` stay untouched:

```sh
pio run -e heltec_v3            # or heltec_v4 / xiao_s3
pio run -e heltec_v3 -t upload
```

All default values are defined exclusively in `src/config.h`.

## First start

1. After flashing, no WiFi is configured yet. The device starts its own **access point**:
   - SSID: `meshbridge`
   - Password: `meshbridge`
2. Connect to the AP and open `http://192.168.4.1` in a browser.
3. Under **WiFi**, enter up to three networks and save. The device then connects.
4. Under **LoRa**, adjust the radio parameters to your own mesh.
5. Under **Bridge**, set the mode (client or server) and the connection details.

The frontend runs on port 80. The hostname on the WiFi network is derived from the device name (lowercase, special characters become `-`).

**WiFi connection sequence:** The device tries the configured networks one after another, up to three times. If that fails and the AP is allowed, it starts the AP for 3 minutes. The timer only runs while no client is connected. Afterwards it tries to connect to the WiFi networks again. If the AP is disabled, it waits 30 s and tries again. New WiFi credentials saved through the frontend end the AP immediately and trigger a new connection attempt.

## Web frontend

| Page | Content |
|---|---|
| `/` | Status and restart |
| `/airtime` | Transmitted LoRa packets per packet type (last hour / since boot) |
| `/wifi` | Up to three WiFi networks, access point |
| `/lora` | Frequency, SF, bandwidth, coding rate, power, RX boosted gain |
| `/bridge` | Mode (off / client / server), host, ports, device name, remote LoRa changes, loop detection, payload dedup |
| `/system` | LED, display, duty cycle, load shedding, watchdog |
| `/filter` | Receive filters |
| `/auth` | Password protection of the frontend |
| `/messages` | Public and hashtag channel messages (live) |
| `/log` | Log (live), clear log |

Changes to WiFi, LoRa and bridge settings are applied after saving without a restart. The settings are stored in the NVS flash of the ESP32.

## Settings and defaults

| Area | Setting | Default |
|---|---|---|
| WiFi | Access point when no WiFi is available | on (`meshbridge` / `meshbridge`) |
| LoRa | Frequency | 869.618 MHz |
| LoRa | Spreading factor | 8 |
| LoRa | Bandwidth | 62.5 kHz |
| LoRa | Coding rate | 4/8 |
| LoRa | Transmit power | 22 dBm |
| LoRa | RX boosted gain | on |
| Bridge | Mode | 0 (disabled) |
| Bridge | Port (client and server) | 1155 |
| Bridge | Device name | `meshbridge-node` (max. 15 characters) |
| Loop detection | Cache / time window / threshold / consecutive hops | 64 / 8000 ms / 2 / 2 |
| Payload dedup | Time window / threshold | 15000 ms / 2 |
| Filters | all | disabled |
| LED | Mode / blink duration | 3 (LoRa RX+TX) / 100 ms |
| Duty cycle | Maximum | 10 % |
| Duty cycle | Load shedding | off |
| Watchdog | Timeout | 60 s |
| Display | Auto-off | 0 (always on) |
| Web auth | enabled / password | off / `meshbridge` |

The preamble length is derived from the spreading factor as in MeshCore: 32 symbols for SF8 and below, 16 symbols for SF9 and above.

## How it works

### Bridge modes

- **Disabled:** LoRa receive, display and log only.
- **Client:** connects to the server, sends received LoRa packets to it and transmits packets received from the server via LoRa.
- **Server:** like the client, additionally with loop detection, payload dedup and the ADVERT, scope and group filters in both directions.

### Receive filters

General filters (LoRa receive path only):

- maximum hop count
- minimum and maximum RSSI
- minimum SNR
- block payload types not defined by MeshCore (`0x0C`-`0x0E`)
- minimum path hash size (1, 2 or 3 bytes): flood packets (`FLOOD`, `T-FLOOD`) of all types with narrower path hashes are blocked, including packets with 0 hops (log reason `hash size`). 1 byte disables the check.

Packets that MeshCore itself discards are always dropped on the LoRa receive path: unsupported version, invalid path, payload larger than 184 bytes.

ADVERT filters (in server mode in both directions, otherwise LoRa receive only):

- block ADVERT with 0 hops
- maximum hops for ADVERT
- block ADVERT by node type (chat, repeater, room, sensor)

Scope filter (in server mode in both directions, otherwise LoRa receive only):

- block group packets (`GRP_TXT`, `GRP_DATA`) without transport scope (also transport code `0000`)
- allowed scopes: comma-separated list of up to 8 hashtag scopes (e.g. `#de, hamburg`, a missing `#` is added). `T-FLOOD` packets of all types whose transport code matches none of them are blocked. An empty list disables the check. As in MeshCore, the name is case-sensitive.

Group filter (in server mode in both directions, otherwise LoRa receive only):

- block the public channel
- block other groups: private channels and hashtag channels that are not in the list
- hashtag channels: comma-separated list of up to 8 channels (e.g. `#hamburg`). These channels are always forwarded.

The firmware recognises a channel by its key: the public channel by its well-known key, hashtag channels by the key derived from the name. Private channels cannot be recognised. The log shows the name of recognised channels (`Public`, `#hamburg`).

Filtered packets appear in the log with the reason.

### Channel messages

The firmware decrypts text messages of the MeshCore public channel and of the hashtag channels from the group filter list received via LoRa or through the TCP bridge and shows them on the `/messages` page, newest first. The last 35 messages are kept in RAM. Of the LoRa packets, only those that pass the receive filters are shown; messages arriving through the TCP bridge are always shown. A message received several times is shown once. The info line shows the source (`LoRa`, `TCP` or `LoRa + TCP`) and, at the end, the channel (`Public` or `#name`); RSSI and SNR are only available for LoRa reception.

### Loop detection and payload dedup (server mode only)

Every packet passes these checks in order, in both directions:

1. **Consecutive hops:** The same hop hash appears at least N times in a row in the path (flood packets only).
2. **CRC duplicate:** The same packet occurs within the time window at least as often as the threshold specifies.
3. **Payload dedup:** The same payload arrives over different paths. Packet types `RESP`, `ACK` and `PATH` are excluded.

The server only checks while a client is connected.

### Duty cycle

The firmware manages a transmit budget like MeshCore: it equals the configured share of one hour, refills continuously and is full after boot. Every transmission consumes its measured transmit time. A transmission requires at least half the airtime of a 255-byte packet as budget, but no less than 100 ms. If the budget is not sufficient, the firmware blocks the transmission and logs `[DUTY] TX blocked`. The value 0 disables the limit.

With **load shedding** enabled, the firmware also skips low-priority packets when the budget runs low: from 50 % used budget it no longer sends adverts, requests (`REQ`), control packets (`CONTROL`), `TRACE` and the payload types not defined by MeshCore (`0x0C`-`0x0E`), from 75 % no responses (`RESP`), anonymous requests (`ANON_REQ`) and `RAW_CUSTOM` packets, and from 90 % no group messages (`GRP_TXT`, `GRP_DATA`). Direct messages (`TXT`), `ACK`, `PATH` and `MULTIPART` are sent until the budget is exhausted. Skipped packets consume no budget and are logged as `[DUTY] Load shedding`. Load shedding is only active with a duty cycle limit.

### Airtime

The `/airtime` page shows the LoRa packets actually transmitted per packet type, either for the last hour or since boot. Two coloured bars show the share of transmit time and of packet count; a table lists packets, transmit time and share per type. With a duty cycle limit, the page also shows the used budget and the packets blocked by the limit; with load shedding enabled, the three load shedding stages (50, 75, 90 %) and the dropped packets. The page refreshes every 30 s. The counters are kept in RAM and start at 0 after a restart.

### Heartbeat and reconnect

Both sides send a heartbeat every 30 s. If none arrives for 75 s, the connection is closed. The client re-establishes it with backoff (5 s, 10 s, … up to max. 300 s).

### LED

| Mode | Blinks on |
|---|---|
| 0 | off |
| 1 / 2 / 3 | LoRa RX / LoRa TX / both |
| 4 / 5 / 6 | TCP RX / TCP TX / both |

### Display and button (Heltec V3/V4 only)

The OLED shows the network status (WiFi or AP, IP, RSSI, TCP/server status), the last received packet with RSSI and SNR, and the duty cycle. With the auto-off timeout it switches off after the configured time.

- **Short button press:** switch the display on or reset the timeout.
- **Hold for 3 s:** deep sleep. Wake up via reset.

## TCP protocol

Frames have a simple structure:

```
| Type (1 byte) | Length (2 bytes, big endian) | Payload (0–256 bytes) |
```

| Type | Meaning |
|---|---|
| `0x01` | LoRa packet (raw data) |
| `0x02` | Control |
| `0x03` | Heartbeat |

**Control commands**

- `0x10` `CLIENT_HELLO`: `[0x10][version=1][device name, null-terminated]`, sent by the client directly after connecting.
- `0x01` `SET_FILTER`: `[0x01][maxHops int8][minRssi int16][maxRssi int16][minSnr int16]` (little endian). The client adopts the values and stores them permanently.
- `0x02` `SET_LORA`: `[0x02][sf uint8][cr uint8][bw uint16]` (little endian, `bw` in kHz × 100, e.g. 6250 = 62.5 kHz). The client adopts the values and stores them permanently, but only if "Allow remote LoRa changes" is enabled on the `/bridge` page (default: off). Accepted values: SF 5–12, CR 5–8, BW 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250 or 500 kHz. Commands with other values are ignored. The result is reported only through the heartbeat; after adopting new values the client sends one immediately.

**Heartbeat payload** (23 bytes, little endian; older, shorter variants are accepted):

| Offset | Size | Content |
|---|---|---|
| 0 | 4 | Uptime (s) |
| 4 | 4 | Free heap (bytes) |
| 8 | 2 | LoRa RSSI (dBm) |
| 10 | 2 | Duty cycle × 100 |
| 12 | 2 | WiFi RSSI (dBm), 0 if not connected |
| 14 | 2 | LoRa SNR × 10 |
| 16 | 3 | Firmware version (major, minor, patch) |
| 19 | 1 | LoRa SF |
| 20 | 1 | LoRa CR (5–8 = 4/5–4/8) |
| 21 | 2 | LoRa bandwidth (kHz × 100) |

## License

This project is licensed under the **GNU General Public License v3.0 or later**. The full license text is in the [LICENSE](LICENSE) file.

&copy; 2026 Bastian Kühn, DK2BN &ndash; [www.2bn.de/meshbridge](https://www.2bn.de/meshbridge)
