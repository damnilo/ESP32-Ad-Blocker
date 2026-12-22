# ESP32 Ad Blocker

A DNS-based ad and tracker blocker that runs on an ESP32-S3. The board joins the local Wi-Fi network with a static IP address and answers DNS queries on UDP port 53. Queries for blocked domains get a sinkhole answer, and everything else is forwarded to an upstream DNS resolver. A small LCD, joystick, RGB LED, LED bar and buzzer show status on the device, and a JSON REST API plus a desktop app let you pause blocking and manage lists.

## How it works

```mermaid
flowchart LR
    C[Client] -->|DNS query| D[ESP32-S3 DNS server :53]
    D --> M{Domain blocked?}
    M -->|yes, A| A[Answer 0.0.0.0]
    M -->|yes, AAAA| N[Empty NOERROR answer]
    M -->|no| U[Upstream DNS]
    U --> C
    A --> C
    N --> C
```

For each query the firmware reads the requested name and checks it together with its parent domains, so a rule for `example.com` also covers `ads.example.com`. The check runs in this order:

1. If blocking is paused, nothing is blocked.
2. If the name or a parent is on the whitelist, it is allowed.
3. If the name or a parent is on the blacklist, it is blocked.
4. Otherwise the name and its parents are looked up in `blocklist.bin`.

`blocklist.bin` is a sorted list of 64-bit FNV-1a hashes, 8 bytes per domain. It is loaded from LittleFS into PSRAM and searched with binary search. The copy committed in this repository holds 91,981 hashes. If no blocklist is loaded, the firmware falls back to two built-in domains, `doubleclick.net` and `googlesyndication.com`.

A blocked `A` query is answered with `0.0.0.0`, and a blocked `AAAA` query gets an empty `NOERROR` answer. Other query types are forwarded. If the upstream resolver does not answer within 1 second, the client gets `SERVFAIL`.

## Status

The DNS server, blocklist, whitelist and blacklist, list updating, REST API, desktop app and device UI are implemented. All PlatformIO environments build. Long-run stability has not been measured yet.

## Features

- DNS server on UDP port 53 with a parser for standard queries (one question, class IN).
- Static IP address and NTP time sync at startup.
- Hash blocklist in PSRAM, whitelist and blacklist (up to 64 entries each), parent-domain matching.
- Blocklist update over HTTPS from a configurable URL, written to a temporary file and swapped in with a backup of the old file. The update runs at every boot and on request through the API.
- Settings in `/config.json` on LittleFS: paused state, upstream DNS and list URL. The paused state survives a reboot.
- Query and blocked counters and the last blocked domain.
- REST API on port 80 and a Python tkinter desktop app that uses it.
- Device UI in its own FreeRTOS task:
  - LCD screens: query and blocked counts, IP address, last blocked domain, pause state. Moving the joystick left or right changes the screen, and pressing it on the pause screen toggles blocking.
  - RGB LED: green when active, yellow when paused, a short red flash when a query is blocked.
  - LED bar through a 74HC595: one segment per DNS query in the last 5 seconds, up to 8.
  - Buzzer: a short beep when the Wi-Fi connection fails at startup, when the boot-time list update fails, or when an upstream lookup times out.

## Hardware

The PlatformIO board is `esp32-s3-devkitc-1`, configured for 16 MB flash and OPI PSRAM. [docs/PINOUT.md](docs/PINOUT.md) names the module ESP32-S3-WROOM-1 N16R8. Pins are defined in [`firmware/include/pins.h`](firmware/include/pins.h):

| GPIO | Constant | Component | Notes |
| --- | --- | --- | --- |
| 4 | `PIN_JOY_X` | Joystick `VRx` | ADC1, calibrated at startup |
| 5 | `PIN_JOY_Y` | Joystick `VRy` | Defined but not used by the firmware |
| 6 | `PIN_JOY_SW` | Joystick `SW` | `INPUT_PULLUP`, pressed = LOW |
| 8 | `PIN_I2C_SDA` | LCD1602 I2C | Address `0x27` |
| 9 | `PIN_I2C_SCL` | LCD1602 I2C | |
| 10 | `PIN_RGB_R` | RGB LED red | Through 220 Ω |
| 11 | `PIN_RGB_G` | RGB LED green | Through 220 Ω |
| 12 | `PIN_RGB_B` | RGB LED blue | Through 220 Ω, not used by the main firmware |
| 13 | `PIN_SR_DATA` | 74HC595 `DS` | LED bar |
| 14 | `PIN_SR_CLOCK` | 74HC595 `SHCP` | LED bar |
| 15 | `PIN_SR_LATCH` | 74HC595 `STCP` | LED bar |
| 16 | `PIN_BUZZER` | Active buzzer | HIGH = sound |

Wiring of the 74HC595 and the power connections are in [docs/PINOUT.md](docs/PINOUT.md). The pins there match `pins.h`.

## Repository layout

```text
app/adblocker_gui.py          Desktop app (tkinter) for the REST API
docs/PINOUT.md                Wiring and pinout (Serbian)
firmware/platformio.ini       Main environment and hardware test environments
firmware/include/             Headers, including config.example.h and pins.h
firmware/src/                 Firmware sources
firmware/data/                LittleFS files: blocklist.bin, blacklist.txt, whitelist.txt, config.json
firmware/test_hw/             Standalone hardware tests
scripts/build_blocklist.py    Builds blocklist.bin from the StevenBlack hosts list
```

## Setup

### 1. Wi-Fi configuration

`firmware/include/config.h` is ignored by git and is not in the repository. Create it from the example:

```bash
cd firmware
cp include/config.example.h include/config.h
```

Edit `config.h` and set `WIFI_SSID` and `WIFI_PASS`. Check that `LOCAL_IP`, `GATEWAY` and `SUBNET` fit your network. The example uses `192.168.0.50` for the device and `192.168.0.1` for the gateway. `UPSTREAM_DNS` is the default upstream resolver, used when `config.json` does not set one.

### 2. Build and flash

From the `firmware` directory:

```bash
pio run
pio run -t upload
pio run -t uploadfs
pio device monitor
```

`uploadfs` writes the contents of `firmware/data/` to LittleFS, so run it at least once. Uploading a new filesystem image replaces the lists and settings stored on the device. The serial monitor runs at 115200 baud.

At startup the serial log shows the DNS parser self-test, the number of loaded blocklist domains, the Wi-Fi address and the result of the list update.

### 3. Blocklist

To rebuild `firmware/data/blocklist.bin` from the current StevenBlack hosts list, run this from the repository root:

```bash
python3 scripts/build_blocklist.py
```

Then run `pio run -t uploadfs` again, or call `POST /api/update` after you commit the new file, because the device downloads it from `list_url`.

The shipped `blacklist.txt` contains `example.com` and the shipped `whitelist.txt` contains `googlesyndication.com`.

### 4. Point a client to the device

Set the DNS server of one computer or phone to the device's static IP address, for example `192.168.0.50`. You can test without changing any settings:

```bash
nslookup doubleclick.net 192.168.0.50
nslookup google.com 192.168.0.50
```

A blocked name should return `0.0.0.0`, and an allowed name should return its real address.

## REST API

| Method | Path | Description |
| --- | --- | --- |
| `GET` | `/api/status` | `queries`, `blocked`, `percent`, `last_blocked`, `paused`, `uptime_s`, `temp_c` |
| `POST` | `/api/toggle` | Pause or resume blocking |
| `GET` | `/api/lists` | Current whitelist and blacklist |
| `POST` | `/api/whitelist` | Add a domain, body `{"domain": "example.com"}` |
| `DELETE` | `/api/whitelist` | Remove a domain, same body |
| `POST` | `/api/blacklist` | Add a domain, same body |
| `DELETE` | `/api/blacklist` | Remove a domain, same body |
| `POST` | `/api/update` | Download the blocklist from `list_url` |

Example:

```bash
curl http://192.168.0.50/api/status
curl -X POST http://192.168.0.50/api/blacklist -H "Content-Type: application/json" -d '{"domain":"ads.example.com"}'
```

The API has no authentication.

## Desktop app

The app in `app/adblocker_gui.py` needs Python with tkinter. It shows the status and both lists, and has buttons to refresh, pause or continue, add or remove list entries, and update the blocklist.

```bash
python3 app/adblocker_gui.py
```

It connects to `http://192.168.0.50`, set in the `BASE` constant. Change it if your device has another address.

## Hardware tests

Each test is a separate PlatformIO environment, built from `firmware`:

| Environment | Source | What it does |
| --- | --- | --- |
| `test-rgb` | `test_hw/rgb_test.cpp` | Cycles the RGB LED through red, green, blue, yellow and off |
| `test-lcd` | `test_hw/lcd_test.cpp` | Scans the I2C bus, prints the LCD address and shows a seconds counter |
| `test-ui` | `test_hw/joy_buzzer_test.cpp` | Joystick, LCD and buzzer: left and right switch between four fixed screens, a press toggles a sample status |
| `test-all` | `test_hw/full_hw_test.cpp` | Checks all components: RGB cycle, LED bar 0 to 8, beeps, then joystick left and right change the LED bar and a press cycles the RGB mode |

```bash
pio run -e test-all -t upload
pio device monitor
```

Leave the joystick centered while a test calibrates it at startup.

## Limitations

- Only UDP DNS is supported, and packets are handled in 512-byte buffers.
- Queries are handled one at a time, and forwarding waits up to 1 second for the upstream resolver.
- The upstream reply is not checked against the query ID.
- Blocked domains are sinkholed only for `A` and `AAAA` queries. Other query types for a blocked domain are forwarded.
- The HTTPS list update does not verify the server certificate (`setInsecure`).
- If the Wi-Fi connection fails at startup, the DNS server and API are not started, and there is no reconnect logic.
- The upstream DNS and list URL can only be changed by editing `config.json` on the filesystem. There is no API route for them.

## Planned

These items come from the project plan and are not in the code yet:

- A 24-hour stability test with one client, then setting the device as the DNS server in the router's DHCP settings.
- A small web page served from LittleFS that uses the existing `/api` routes.
- An electrical schematic.
