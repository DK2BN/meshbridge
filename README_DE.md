# MESHBridge

MESHBridge verbindet zwei MeshCore-Standorte über das Internet. Ein ESP32-S3 mit SX1262-Funkmodul empfängt LoRa-Pakete und reicht sie per TCP an die Gegenstelle weiter. Die Gegenstelle sendet sie dort wieder per LoRa aus. So lassen sich räumlich getrennte Mesh-Netze zu einem Netz zusammenschalten.

Konfiguration, Status und Log laufen über ein eingebautes Web-Frontend. Das Frontend kommt ohne externe Abhängigkeiten aus und passt sich automatisch an den hellen oder dunklen Modus des Browsers an.

> Inoffizielles Community-Projekt.

<!-- Screenshots des Web-Frontends hier einfügen, z. B. aus docs/screenshots/ -->

## Inhalt

- [Funktionsumfang](#funktionsumfang)
- [Topologie](#topologie)
- [Unterstützte Hardware](#unterstützte-hardware)
- [Installation](#installation)
- [Erste Inbetriebnahme](#erste-inbetriebnahme)
- [Web-Frontend](#web-frontend)
- [Einstellungen und Standardwerte](#einstellungen-und-standardwerte)
- [Funktionsweise im Betrieb](#funktionsweise-im-betrieb)
- [TCP-Protokoll](#tcp-protokoll)
- [Lizenz](#lizenz)

## Funktionsumfang

- **LoRa-Empfang und -Sendung** über SX1262 (Frequenz, Spreading Factor, Bandbreite, Coding Rate, Sendeleistung und RX-Boosted-Gain einstellbar)
- **TCP-Bridge** im Client- oder Server-Modus (oder deaktiviert)
- **Automatischer Wiederaufbau** der TCP-Verbindung mit exponentiellem Backoff (5 s bis 5 min)
- **Heartbeat** in beide Richtungen mit Statusdaten (Uptime, freier Heap, LoRa-RSSI/SNR, WLAN-RSSI, Duty Cycle, Firmware-Version, LoRa-SF/CR/BW)
- **Loop-Erkennung** (Konsekutiv-Hops und CRC-Duplikate) und **Payload-Deduplizierung** im Server-Modus
- **Empfangsfilter** nach Hop-Anzahl, RSSI, SNR, Pakettyp, ADVERT-Typ, ADVERT-Hops, Transport-Scope und Gruppenkanal
- **Duty-Cycle-Begrenzung** für die Sendezeit (Fenster: 1 Stunde)
- **WLAN mit bis zu drei Netzen** und automatischem Access-Point als Fallback
- **Web-Frontend** mit optionalem Passwortschutz (HTTP Basic Auth, Benutzer `admin`)
- **Log** im Ringpuffer, im Browser einsehbar
- **Kanal-Nachrichten** (Public-Channel und Hashtag-Kanäle), per LoRa empfangen, im Browser einsehbar
- **Watchdog**, Status-LED und (Heltec) OLED-Display mit Auto-Off

## Topologie

MESHBridge arbeitet punkt-zu-punkt: ein **Server** und ein **Client**.

```
 LoRa-Mesh A  <--LoRa-->  [MESHBridge Server]  <==TCP==>  [MESHBridge Client]  <--LoRa-->  LoRa-Mesh B
                          öffentliche IP /                  hinter NAT möglich
                          Portfreigabe
```

- Der **Server** lauscht auf einem TCP-Port (Standard `1155`) und nimmt genau **einen** Client gleichzeitig an. Er muss aus dem Internet erreichbar sein, also über eine öffentliche IP oder eine Portfreigabe, gegebenenfalls zusammen mit DynDNS.
- Der **Client** baut die Verbindung zum Server auf und kann daher hinter NAT stehen.

Eine Punkt-zu-Mehrpunkt-Variante mit einem experimentellen Python-Server ist grundsätzlich machbar, aber nicht Teil dieses Projekts.

## Unterstützte Hardware

| Board | Display | Taster | Hinweis |
|---|---|---|---|
| Heltec WiFi LoRa 32 V3.1 / V3.2 (ESP32-S3 + SX1262) | OLED 128×64 | ja | Standard-Board |
| Heltec WiFi LoRa 32 V4 bis V4.3 (868 MHz) | OLED 128×64 | ja | (nur OLED-Variante; externer PA/LNA: GC1109 bis V4.2, KCT8103L ab V4.3) |
| Seeed XIAO ESP32S3 + Wio-SX1262 | nein | nein | LED aktiv LOW, eigener RXEN-Pin |

Die Pinbelegungen und boardspezifischen Einstellungen liegen je Board in `src/variants/<board>/board.h` (`heltec_v3`, `heltec_v4`, `xiao_s3`). Ein weiteres Board wird als neue Variante dort ergänzt.

**Heltec V4:** Die Firmware erkennt den FEM-Typ (GC1109 bzw. KCT8103L) automatisch. Der Default für die Sendeleistung ist hier **10 dBm** (≈ 22 dBm Abstrahlung durch den PA); 22 dBm entsprächen ≈ 28 dBm und überschreiten die 500 mW ERP (27 dBm ERP) bereits vor Antennengewinn bzw. -verlusten.

## Installation

Die Firmware kann mit der **Arduino IDE** oder mit **PlatformIO** gebaut werden.

1. Repository klonen. Der Quellcode liegt in `src/` (`meshbridge.ino`, `config.h`, `web_frontend.h`).
2. In der Arduino IDE die ESP32-S3-Board-Unterstützung installieren.
3. Bibliotheken installieren:
   - **RadioLib**
   - **Adafruit SSD1306** und **Adafruit GFX** (nur für Heltec)
4. Das Board in `src/meshbridge.ino` auswählen. Genau eine der Zeilen muss aktiv sein:
   ```cpp
   #define BOARD_HELTEC_V3
   // #define BOARD_HELTEC_V4
   // #define BOARD_XIAO_S3
   ```
5. Passendes Board in der Arduino IDE wählen und die Firmware flashen.

### PlatformIO

Im Repo-Root liegt eine `platformio.ini` mit einem Env pro Board (nutzt die Plattform `espressif32@6.11.0`). Das Board wird dabei per Build-Flag gesetzt, die `#define`-Zeilen in `meshbridge.ino` bleiben unberührt:

```sh
pio run -e heltec_v3            # bzw. heltec_v4 / xiao_s3
pio run -e heltec_v3 -t upload
```

Alle Standardwerte stehen ausschließlich in `src/config.h`.

## Erste Inbetriebnahme

1. Nach dem Flashen ist noch kein WLAN konfiguriert. Das Gerät startet einen eigenen **Access-Point**:
   - SSID: `meshbridge`
   - Passwort: `meshbridge`
2. Mit dem AP verbinden und im Browser `http://192.168.4.1` öffnen.
3. Unter **WLAN** bis zu drei Netze eintragen und speichern. Das Gerät verbindet sich daraufhin.
4. Unter **LoRa** die Funkparameter an das eigene Mesh anpassen.
5. Unter **Bridge** den Modus (Client oder Server) und die Verbindungsdaten einstellen.

Das Frontend läuft auf Port 80. Der Hostname im WLAN wird aus dem Gerätenamen abgeleitet (Kleinbuchstaben, Sonderzeichen werden zu `-`).

**Ablauf der WLAN-Verbindung:** Das Gerät probiert die konfigurierten Netze der Reihe nach, bis zu dreimal. Misslingt das und ist der AP erlaubt, startet es den AP für 3 Minuten. Der Timer läuft nur, solange kein Client verbunden ist. Danach versucht es wieder, sich mit den WLANs zu verbinden. Ist der AP deaktiviert, wartet es 30 s und versucht es erneut. Neue WLAN-Daten, die über das Frontend gespeichert werden, beenden den AP sofort und lösen einen neuen Verbindungsversuch aus.

## Web-Frontend

| Seite | Inhalt |
|---|---|
| `/` | Status und Neustart |
| `/airtime` | Gesendete LoRa-Pakete je Pakettyp (letzte Stunde / seit Neustart) |
| `/wifi` | bis zu drei WLAN-Netze, Access-Point |
| `/lora` | Frequenz, SF, Bandbreite, Coding Rate, Leistung, RX-Boosted-Gain |
| `/bridge` | Modus (aus / Client / Server), Host, Ports, Gerätename, Remote-LoRa-Änderungen, Loop-Erkennung, Payload-Dedup |
| `/system` | LED, Display, Duty Cycle, Load Shedding, Watchdog |
| `/filter` | Empfangsfilter |
| `/auth` | Passwortschutz des Frontends |
| `/messages` | Nachrichten aus Public- und Hashtag-Kanälen (live) |
| `/log` | Log (live), Log leeren |

Änderungen an WLAN-, LoRa- und Bridge-Einstellungen werden nach dem Speichern ohne Neustart angewendet. Die Einstellungen liegen im NVS-Flash des ESP32.

## Einstellungen und Standardwerte

| Bereich | Einstellung | Standard |
|---|---|---|
| WLAN | Access-Point bei fehlendem WLAN | an (`meshbridge` / `meshbridge`) |
| LoRa | Frequenz | 869,618 MHz |
| LoRa | Spreading Factor | 8 |
| LoRa | Bandbreite | 62,5 kHz |
| LoRa | Coding Rate | 4/8 |
| LoRa | Sendeleistung | 22 dBm |
| LoRa | RX-Boosted-Gain | an |
| Bridge | Modus | 0 (deaktiviert) |
| Bridge | Port (Client und Server) | 1155 |
| Bridge | Gerätename | `meshbridge-node` (max. 15 Zeichen) |
| Loop-Erkennung | Cache / Zeitfenster / Schwelle / Konsekutiv-Hops | 64 / 8000 ms / 2 / 2 |
| Payload-Dedup | Zeitfenster / Schwelle | 15000 ms / 2 |
| Filter | alle | deaktiviert |
| LED | Modus / Blinkdauer | 3 (LoRa RX+TX) / 100 ms |
| Duty Cycle | Maximum | 10 % |
| Duty Cycle | Load Shedding | aus |
| Watchdog | Timeout | 60 s |
| Display | Auto-Off | 0 (dauerhaft an) |
| Web-Auth | aktiv / Passwort | aus / `meshbridge` |

Die Präambel-Länge wird wie bei MeshCore aus dem Spreading Factor abgeleitet: 32 Symbole bei SF8 und darunter, 16 Symbole ab SF9.

## Funktionsweise im Betrieb

### Bridge-Modi

- **Deaktiviert:** nur LoRa-Empfang, Anzeige und Log.
- **Client:** verbindet sich mit dem Server, schickt empfangene LoRa-Pakete dorthin und sendet vom Server erhaltene Pakete per LoRa aus.
- **Server:** wie der Client, zusätzlich mit Loop-Erkennung, Payload-Dedup und den ADVERT-, Scope- und Gruppenfiltern in beiden Richtungen.

### Empfangsfilter

Allgemeine Filter (nur auf dem LoRa-Empfangspfad):

- maximale Hop-Anzahl
- minimaler und maximaler RSSI
- minimaler SNR
- von MeshCore nicht definierte Pakettypen blockieren (`0x0C`-`0x0E`)
- minimale Pfad-Hash-Größe (1, 2 oder 3 Byte): Flood-Pakete (`FLOOD`, `T-FLOOD`) aller Typen mit schmaleren Pfad-Hashes werden blockiert, auch Pakete mit 0 Hops (Log-Grund `hash size`). 1 Byte schaltet die Prüfung ab.

Pakete, die MeshCore selbst verwirft, werden auf dem LoRa-Empfangspfad immer verworfen: nicht unterstützte Version, ungültiger Pfad, Nutzdaten größer als 184 Byte.

ADVERT-Filter (im Server-Modus in beiden Richtungen, sonst nur LoRa-Empfang):

- ADVERT mit 0 Hops blockieren
- maximale Hops für ADVERT
- ADVERT nach Node-Typ blockieren (Chat, Repeater, Room, Sensor)

Scope-Filter (im Server-Modus in beiden Richtungen, sonst nur LoRa-Empfang):

- Gruppen-Pakete (`GRP_TXT`, `GRP_DATA`) ohne Transport-Scope blockieren (auch Transport-Code `0000`)
- erlaubte Scopes: kommagetrennte Liste mit bis zu 8 Hashtag-Scopes (z. B. `#de, hamburg`, ein fehlendes `#` wird ergänzt). `T-FLOOD`-Pakete aller Typen, deren Transport-Code zu keinem davon passt, werden blockiert. Eine leere Liste schaltet die Prüfung ab. Wie bei MeshCore zählt Groß- und Kleinschreibung.

Gruppenfilter (im Server-Modus in beiden Richtungen, sonst nur LoRa-Empfang):

- Public-Channel blockieren
- andere Gruppen blockieren: private Kanäle und Hashtag-Kanäle, die nicht in der Liste stehen
- Hashtag-Kanäle: kommagetrennte Liste mit bis zu 8 Kanälen (z. B. `#hamburg`). Diese Kanäle werden immer weitergeleitet.

Die Firmware erkennt einen Kanal an seinem Schlüssel: den Public-Channel am bekannten Schlüssel, Hashtag-Kanäle am aus dem Namen abgeleiteten Schlüssel. Private Kanäle lassen sich nicht erkennen. Das Log zeigt den Namen erkannter Kanäle (`Public`, `#hamburg`).

Gefilterte Pakete erscheinen im Log mit dem Grund.

### Kanal-Nachrichten

Die Firmware entschlüsselt Textnachrichten des MeshCore-Public-Channels und der Hashtag-Kanäle aus der Liste des Gruppenfilters, die per LoRa oder über die TCP-Bridge empfangen werden, und zeigt sie auf der Seite `/messages` an, die neueste zuerst. Die letzten 35 Nachrichten liegen im RAM. Von den LoRa-Paketen werden nur die angezeigt, die die Empfangsfilter passieren; Nachrichten, die über die TCP-Bridge eintreffen, werden immer angezeigt. Eine mehrfach empfangene Nachricht erscheint einmal. Die Infozeile zeigt die Herkunft (`LoRa`, `TCP` oder `LoRa + TCP`) und am Ende den Kanal (`Public` oder `#name`); RSSI und SNR gibt es nur beim LoRa-Empfang.

### Loop-Erkennung und Payload-Dedup (nur Server-Modus)

Jedes Paket durchläuft diese Prüfungen der Reihe nach, in beiden Richtungen:

1. **Konsekutiv-Hops:** Der gleiche Hop-Hash steht mindestens N-mal direkt hintereinander im Pfad (nur Flood-Pakete).
2. **CRC-Duplikat:** Dasselbe Paket tritt innerhalb des Zeitfensters mindestens so oft auf, wie die Schwelle vorgibt.
3. **Payload-Dedup:** Gleicher Payload kommt über verschiedene Pfade an. Paketarten `RESP`, `ACK` und `PATH` sind davon ausgenommen.

Der Server prüft nur, solange ein Client verbunden ist.

### Duty Cycle

Die Firmware verwaltet wie MeshCore ein Sendebudget: Es entspricht dem eingestellten Anteil einer Stunde, füllt sich laufend wieder auf und ist nach dem Start voll. Jede Sendung verbraucht ihre gemessene Sendezeit. Eine Sendung braucht mindestens die halbe Airtime eines 255-Byte-Pakets als Budget, mindestens aber 100 ms. Reicht das Budget nicht, blockiert die Firmware die Sendung und loggt `[DUTY] TX blocked`. Der Wert 0 deaktiviert die Begrenzung.

Mit aktiviertem **Load Shedding** verwirft die Firmware zusätzlich Pakete mit niedriger Priorität, wenn das Budget knapp wird: Ab 50 % verbrauchtem Budget sendet sie keine Adverts, Anfragen (`REQ`), Steuerpakete (`CONTROL`), `TRACE` und von MeshCore nicht definierten Pakettypen (`0x0C`-`0x0E`) mehr, ab 75 % keine Antworten (`RESP`), anonymen Anfragen (`ANON_REQ`) und `RAW_CUSTOM`-Pakete und ab 90 % keine Gruppennachrichten (`GRP_TXT`, `GRP_DATA`). Direktnachrichten (`TXT`), `ACK`, `PATH` und `MULTIPART` werden gesendet, bis das Budget aufgebraucht ist. Verworfene Pakete verbrauchen kein Budget und werden als `[DUTY] Load shedding` geloggt. Load Shedding wirkt nur mit Duty-Cycle-Limit.

### Airtime

Die Seite `/airtime` zeigt die tatsächlich gesendeten LoRa-Pakete je Pakettyp, wahlweise für die letzte Stunde oder seit dem Neustart. Zwei farbige Balken zeigen den Anteil an der Sendezeit und an der Paketzahl; eine Tabelle listet Pakete, Sendezeit und Anteil je Typ. Mit Duty-Cycle-Limit zeigt die Seite zusätzlich das verbrauchte Budget und die vom Limit blockierten Pakete, mit aktiviertem Load Shedding die drei Load-Shedding-Stufen (50, 75, 90 %) sowie die verworfenen Pakete. Die Seite aktualisiert sich alle 30 s. Die Zähler liegen im RAM und beginnen nach einem Neustart bei 0.

### Heartbeat und Reconnect

Beide Seiten senden alle 30 s einen Heartbeat. Kommt 75 s lang keiner an, trennt die Verbindung. Der Client baut sie mit Backoff (5 s, 10 s, … bis max. 300 s) neu auf.

### LED

| Modus | Blinkt bei |
|---|---|
| 0 | aus |
| 1 / 2 / 3 | LoRa RX / LoRa TX / beides |
| 4 / 5 / 6 | TCP RX / TCP TX / beides |

### Display und Taster (nur Heltec V3/V4)

Das OLED zeigt Netzwerkstatus (WLAN oder AP, IP, RSSI, TCP-/Server-Status), das zuletzt empfangene Paket mit RSSI und SNR sowie den Duty Cycle. Mit dem Auto-Off-Timeout schaltet es sich nach der eingestellten Zeit ab.

- **Kurzer Tastendruck:** Display einschalten bzw. Timeout zurücksetzen.
- **3 s gedrückt halten:** Deep Sleep. Aufwecken per Reset.

## TCP-Protokoll

Frames sind einfach aufgebaut:

```
| Typ (1 Byte) | Länge (2 Byte, Big Endian) | Payload (0–256 Byte) |
```

| Typ | Bedeutung |
|---|---|
| `0x01` | LoRa-Paket (Rohdaten) |
| `0x02` | Control |
| `0x03` | Heartbeat |

**Control-Befehle**

- `0x10` `CLIENT_HELLO`: `[0x10][Version=1][Gerätename, nullterminiert]`, wird vom Client direkt nach dem Verbinden gesendet.
- `0x01` `SET_FILTER`: `[0x01][maxHops int8][minRssi int16][maxRssi int16][minSnr int16]` (Little Endian). Der Client übernimmt die Werte und speichert sie dauerhaft.
- `0x02` `SET_LORA`: `[0x02][sf uint8][cr uint8][bw uint16]` (Little Endian, `bw` in kHz × 100, z. B. 6250 = 62,5 kHz). Der Client übernimmt die Werte und speichert sie dauerhaft, aber nur wenn auf der Seite `/bridge` „Allow remote LoRa changes“ aktiviert ist (Standard: aus). Zulässige Werte: SF 5–12, CR 5–8, BW 7,8 / 10,4 / 15,6 / 20,8 / 31,25 / 41,7 / 62,5 / 125 / 250 oder 500 kHz. Befehle mit anderen Werten werden ignoriert. Das Ergebnis meldet nur der Heartbeat; nach der Übernahme neuer Werte sendet der Client sofort einen.

**Heartbeat-Payload** (23 Byte, Little Endian; ältere, kürzere Varianten werden akzeptiert):

| Offset | Größe | Inhalt |
|---|---|---|
| 0 | 4 | Uptime (s) |
| 4 | 4 | freier Heap (Byte) |
| 8 | 2 | LoRa-RSSI (dBm) |
| 10 | 2 | Duty Cycle × 100 |
| 12 | 2 | WLAN-RSSI (dBm), 0 wenn nicht verbunden |
| 14 | 2 | LoRa-SNR × 10 |
| 16 | 3 | Firmware-Version (Major, Minor, Patch) |
| 19 | 1 | LoRa-SF |
| 20 | 1 | LoRa-CR (5–8 = 4/5–4/8) |
| 21 | 2 | LoRa-Bandbreite (kHz × 100) |

## Lizenz

Dieses Projekt steht unter der **GNU General Public License v3.0 oder später**. Der vollständige Lizenztext liegt in der Datei [LICENSE](LICENSE).

&copy; 2026 Bastian Kühn, DK2BN &ndash; [www.2bn.de/meshbridge](https://www.2bn.de/meshbridge)
