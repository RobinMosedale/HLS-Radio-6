# ESP32-S3 Internet Radio (HLS + Global Community Radio)

![Unit](20261201_125412[1].jpg)
![Front Touchscreen UI](TouchScreen.jpg)

A self-contained, SD-card-free Internet Radio built on the ESP32-S3 N16R8 (16MB Flash + 8MB OPI PSRAM), combining a PCM5102A I2S stereo DAC with dual-target support for 2.8" ILI9341 (320×240) and 4.0" ST7796S (480×320) SPI resistive touchscreens.

### Key Design Highlights

- Universal HLS & Standard Streaming (Including BBC Radio): Decodes both segmented HTTP Live Streaming (.m3u8 / AAC-LC) and continuous Shoutcast/Icecast streams (MP3, AAC, OGG, FLAC) via I2S DAC, unlocking full access to live BBC national, regional, and local radio alongside global broadcasters.
- • BBC 6-Hour Catch-Up, Rewind & Live/Next Schedule: Tapping the Station Card on any BBC stream opens the Catch-Up and Rewind menu across both the touchscreen and web replica—letting you pick any programme from the past ~6 hours, restart the current broadcast, nudge ±30s, or jump back to live while viewing current and upcoming programme titles.
- Dual-Display Support & Per-Screen NVRAM Calibration: Supports both 320×240 (ILI9341) and 480×320 (ST7796S) panels over an identical 12-wire SPI harness via PlatformIO environment targets, storing independent 4-corner XPT2046 touch calibration matrices (cal_320 / cal_480) in NVS flash.
- Zero-SD-Card NVRAM Architecture & Strongest-RSSI Wi-Fi Failover: Eliminates fragile SD card readers by storing all 15 station presets, 10 Wi-Fi profiles (ranked by peak RSSI at boot), volume, timezone, and calibration data directly in NVS flash, with full JSON backup/restore and browser-based Over-The-Air (OTA) firmware updates (/update).
- Live Online Discovery, Non-Destructive Auditioning & Web Display Mirror: Searches live BBC HLS streams and the global radio-browser.info directory from a responsive web portal featuring a live replica of the TFT display, one-click stream auditioning without overwriting saved presets, and deterministic coprime loop scheduling for dropout-free audio.

## Core Acknowledgements & Upstream Libraries
* **Audio & HLS Engine:** Built on Wolle's (`schreibfaul1`) **https://github.com/schreibfaul1/ESP32-MiniWebRadio** and **(https://github.com/schreibfaul1/ESP32-audioI2S)** libraries for native BBC HLS `.m3u8` playlist parsing, circular PSRAM buffering, and I2S decoding.
* **Display & Touch Graphics:** Powered by Bodmer's **https://github.com/Bodmer/TFT_eSPI** driving the ILI9341 SPI display with smooth fonts and XPT2046 touch handling.
* **Live Stream Sources:**
  * **BBC HLS Streams:** Dynamically fetched and cached in PSRAM from **https://gist.github.com/bpsib/67089b959e4fa898af69fea59ad74bc3**.
  * **Global Stations (Version 2+):** Powered by **https://www.radio-browser.info/** with multi-mirror failover.

---

## Version 1 (`master` / `version-1`) — BBC HLS Internet Radio
> **Focused on rock-solid BBC HLS streaming, zero-SD reliability, blind first-boot setup, and dual standalone/web control.**

* **Hardware Platform:** ESP32-S3 N16R8 (16MB Flash, 8MB PSRAM), PCM5102A I2S DAC, and 320×240 ILI9341 + XPT2046 touchscreen.
* **SD-Card-Free NVRAM Storage:** Stores up to 10 favourite presets, 10 Wi-Fi credentials, volume, and timezones directly in NVS flash.
* **Dropout & Network Resilience:** Automatic stream-health watchdog reconnects on stalled chunks or drops, backed by 10-slot Wi-Fi failover.
* **Blind First-Boot Setup Beacon:** Automatically starts a `BBC-Radio-Setup` SoftAP hotspot and displays setup instructions on the TFT screen when NVRAM is empty.
* **Standalone TFT Touchscreen Interface:** Features an SNTP/NTP digital clock with DST rules, active station/bitrate metadata, touch sliders for volume and brightness, navigation buttons, a 10-slot preset grid, and a real-time stereo VU meter.
* **Responsive Web Management Portal:** Allows searching/managing BBC streams, reordering or deleting slots, scanning Wi-Fi networks, and performing JSON configuration backups.

![Web Interface](WebInterface.jpg)

---

## Version 2 ( version-2 / dev-2 ) — Global Community Radio & 15-Slot Presets

**Expands Version 1 to 15 NVRAM preset slots, global station discovery, and a non-destructive audition/preview workflow.**

- **Expanded 15-Slot Favourites & Paged TFT Grid:** Supports up to 15 NVRAM presets displayed via a paged 2×5 grid on the ILI9341 touchscreen.
- **Global Community Radio Browser:** Queries radio-browser.info with multi-mirror failover and codec/bitrate badges filtered by Country, Genre, Language, Codec, or Search.
- **Temporary Audition & Resume State Machine:** Auditions discovered stations without overwriting saved NVRAM presets, with options to append to favourites or resume active playback.

---
## Version 3 ( version-3 / dev-3 ) — Touch Calibration, Web Display Replica & Stream Stability

**Adds persistent 4-corner XPT2046 touch calibration, a live browser mirror of the TFT screen, and isolated HLS vs. standard stream watchdogs.**

- **4-Corner XPT2046 Touch Calibration (TouchCal):** Saves calibration matrices in NVS flash for automatic boot-time restoration via on-screen buttons, web controls, or a power-on gesture.
- **Responsive Web Radio Display Replica:** Features a dark-slate browser mirror of the ILI9341 interface with thread-safe deferred execution and lazy-loaded station lists.
- **Isolated Stream Watchdogs & Pinned Dependencies:** Separates HLS segment timeout recovery from continuous Icecast/Shoutcast streams and locks stable library revisions in `deps.ini`.


---

## Version 3.1 (`version-3.1`) — Dual-Display Support (2.8" ILI9341 & 4.0" ST7796S)

**Adds compile-time PlatformIO target switching and responsive 480×320 scaling while maintaining 100% identical hardware wiring across both displays.**

- **Dual-Target PlatformIO Build (`platformio.ini`):** Switch cleanly between `esp32-s3-ili9341` (`320×240`) and `esp32-s3-st7796s` (`480×320`) from the VS Code status bar using shared `HSPI` pin definitions (`USE_HSPI_PORT=1`).
- **Modular Screen Geometry (`DisplayLayout.h`):** Separates pixel coordinates and touch hit-zones into `DisplayLayout320.h` and `DisplayLayout480.h` alongside a dedicated stereo VU module (`RadioUIVu.cpp`), keeping every source file under 250 lines.
- **Unified 13-Wire Harness & Per-Screen NVRAM Touch Calibration:** Uses the exact same ESP32-S3 GPIO wiring for both panels (with display `RESET` tied to ESP32 `EN` and `T_DO` isolated on `GPIO 2`), storing independent calibration matrices (`cal_320` / `cal_480`) in NVRAM.

---

## Version 3.1b (`version-3.2b`) — Strongest-RSSI Wi-Fi Failover & Dual-Display Release

**Builds on Version 3.1 by adding automatic signal-strength ranking across all 10 saved Wi-Fi credentials on boot.**

- **Strongest-Signal Wi-Fi Selection (`WiFiPortal.cpp`):** Scans visible 2.4 GHz access points at startup, ranks all saved NVRAM slots by peak RSSI (`dBm`), and connects to the strongest available hotspot first while retaining hidden/out-of-range slots as fallbacks.
- **Dual-Display PlatformIO Targets & Unified 12-Wire Harness:** Supports both `esp32-s3-ili9341` (`320×240`) and `esp32-s3-st7796s` (`480×320`) with `SDO (MISO)` left disconnected on the ST7796S and independent NVRAM touch calibration (`cal_320` / `cal_480`).




## Changelog

### `version-3.1.e` (2026-12-29) — Coprime Rate-Monotonic Loop & Touch Calibration Baseline
**Cumulative changes since `version-3.1.b`:**

- **Deterministic Coprime Rate-Monotonic Loop (`src/main.cpp`)**:
  - Replaced unthrottled `1 ms` polling of all subsystems with mutually prime, phase-offset periods (`WEB_SERVICE_MS = 11`, `TOUCH_POLL_MS = 23`, `VU_UPDATE_MS = 41`, `HEALTH_CHECK_MS = 503`) inside a single-slot `if / else if` dispatcher.
  - Prevents harmonic bus collisions (`LCM > 87 minutes`), frees the shared HSPI bus (`TFT_eSPI` / `XPT2046`), and ensures `audio.loop()` runs on every `1 ms` minor frame with deterministic WCET.
- **I2S DMA Cushion & Cooperative Yield (`src/main.cpp`, introduced in `3.1.c`)**:
  - Configured `audio.settings.DMA_DESC_NUM = 32` and `audio.settings.DMA_FRAME_NUM = 160` (`~107 ms` hardware PCM cushion at 48 kHz stereo) prior to `audio.setPinout()` while keeping `ESP32-audioI2S`'s internal decoder task on Core 0 and adding `vTaskDelay(1)` on Core 1.
- **Cross-Display Bullseye Touch Calibration (`src/TouchCalRun.cpp`, introduced in `3.1.d`)**:
  - Added `waitForTouchRelease()` prior to sampling Corner 0 (`TL`) so boot-hold triggers wait for finger lift before capturing ADC coordinates.
  - Upgraded target markers to a high-contrast `24×24` black/white frame around the `15×15` green core, ensuring clear visibility across both **ST7796S (`480×320`, `cal_480`)** and **ILI9341 (`320×240`, `cal_320`)** panels.
- **Stream Bitrate Stability (`src/BbcSearch.cpp`)**:
  - Retained native `96 kbps` BBC HLS stream URLs (`81 KB` segments, ~10.8s PSRAM buffer cushion) to avoid `320 kbps` (`268 KB` segment) refill stalls.

---
### `version-3.1.g` (2027-01-01) — BBC HLS Rewind, Live/Next Schedule & Web OTA Updates
**Changes from `version-3.1.f`:**

- **Gapless BBC HLS Rewind & Timeshift Engine (`src/BbcRewind.h`, `src/BbcRewind.cpp`)**:
  - Added a Core 1 local loopback HTTP playlist proxy (`127.0.0.1:8088/rewind.m3u8`) that anchors to the live Akamai `EXT-X-MEDIA-SEQUENCE` and serves a sliding 5-segment `.ts` window up to ~6 hours (`21,300 s`) behind live with zero Core 0 TLS contention.
  - Supports absolute offsets (`POST /api/rewind?sec=<N>`), relative nudges (`delta=+30` / `-30`), multi-programme boundary restart (`mode=prog`), and instant return to live (`sec=0`).
- **BBC Schedule Lookup & "Next Up" Display (`src/BbcSchedule.h`, `src/BbcSchedule.cpp`)**:
  - Queries `rms.api.bbc.co.uk` strictly while audio is stopped (`executePendingTune()` and `BbcRewind::servicePending()`) into a temporary 512 KB PSRAM buffer (`offset=0&limit=120`), supporting national, regional, and local BBC streams (including `bbc_local_radio` parent-segment extraction).
  - Tracks both the currently heard broadcast (`targetUtc = nowUtc - offsetSec`, so `RESTART PROG` restarts whichever programme you are currently listening to) and the upcoming schedule slot (`Next HH:MM`), promoting automatically on programme rollover.
  - Waits up to `5000 ms` for cold-boot SNTP synchronization in `setup()` (`src/main.cpp`) with a 1-retry fetch guard so live/next titles populate on first boot.
- **Synchronized Touchscreen & Web Rewind UI (`src/RadioRewindScreen.h/.cpp`, `src/RadioUIDraw.cpp`, `src/WebTftHtml.h`, `src/WebTftApi.cpp`)**:
  - Tapping the Station Card on a BBC HLS stream opens the responsive `SCREEN_REWIND` submenu (`RESTART PROG`, `-30s BACK`, `+30s FWD`, `GO LIVE`, `< BACK`) across both `320×240` (`ILI9341`) and `480×320` (`ST7796S`).
  - Alternates the Main Screen card sub-line smoothly between current programme and `Next HH:MM` every 6 seconds via partial strip redraws (`drawStationSubLine()`), while the Web Portal mirrors `RESTART | -30s | +30s | LIVE` and hides rewind controls automatically on non-BBC streams.
- **Standard Stream Combined ICY Metadata (`src/StreamGuard.cpp`)**:
  - Caches `evt_bitrate` and `evt_streamtitle` independently so bitrate updates (`128 kbps`) never overwrite live ICY track metadata (`128 kbps | Artist - Title`).
- **Over-The-Air (OTA) Firmware Updates (`src/WebOta.h`, `src/WebOta.cpp`, `src/PortalHtml.h`)**:
  - Added a browser-based `POST /update` firmware uploader inside the **Backup & Restore** tab using Arduino `Update.h` and dual 16 MB OTA partitions (`default_16MB.csv`), cleanly stopping audio playback prior to flash writes and rebooting automatically upon verification.

---
### `version-3.1.f` (2026-12-31) — Wi-Fi Modem Sleep Disabled & Clean Baseline
**Changes from `version-3.1.e` (`src/main.cpp`):**
- **Disabled Wi-Fi Modem Sleep (`WiFi.setSleep(false)`)**: Added `WiFi.setSleep(false)` immediately after `wifiPortal.connectOrStartBeacon()` in `setup()` to prevent periodic DTIM power-save wake-up bursts on Core 0 from interrupting `ESP32-audioI2S` decoding during HLS segment fetches.
- **Metadata Empty-String Guard**: Guarded `Audio::evt_streamtitle` in `my_audio_info()` with `m.msg[0] != '\0'` so empty ICY title frames never blank out active station metadata.
- **Pre-Flight Concurrency Discipline**: Established mandatory pre-flight checks for CPU core affinity, WCET, HSPI/I2S bus contention, and banning outbound TLS (`WiFiClientSecure`) tasks during active audio playback.

---
### Version-3.2 (2027-01-02) — Past 6-Hour BBC Catch-Up Picker (Touchscreen & Web) and Portrait Layout Fix
* Zero-CORS Past 6-Hour BBC Schedule Cache (BbcSchedule.h, BbcSchedule.cpp): Captures up to 24 broadcast slots from the preceding ~6 hours during normal tune-time schedule lookup with zero extra TLS calls or audio interruption.
* Touchscreen Catch-Up Programme List (RadioRewindScreen.h, RadioRewindScreen.cpp): Tapping the Station Card on a BBC stream opens the paginated past-programmes list (3 rows per page on 320x240 ILI9341, 4 rows per page on 480x320 ST7796S) alongside -30s, +30s, LIVE, and BACK buttons.
* Web Portal Catch-Up Dropdown & Portrait Phone Fix (WebTftApi.cpp, WebTftHtml.h, PortalAssets.h): Adds a Catch-Up programme dropdown and Play button below the web rewind controls and fixes horizontal column overspill on narrow portrait phone screens.
---

## Selecting Your Display Target (PlatformIO)

Both the **2.8" ILI9341 (`320×240`)** and **4.0" ST7796S (`480×320`)** displays are supported from the same codebase without modifying source files or re-wiring GPIOs:

1. Open the project in **VS Code with PlatformIO**.
2. Click the **Environment Switcher** in the bottom blue status bar (next to the Build/Upload icons) and select:
   - **`env:esp32-s3-ili9341`** — 2.8" ILI9341 (`320×240`, `27 MHz` SPI)
   - **`env:esp32-s3-st7796s`** — 4.0" ST7796S (`480×320`, `20 MHz` SPI, default)
3. Click **Upload**.
4. **First-Time Touch Calibration:** Each display saves its own calibration matrix in NVRAM (`cal_320` or `cal_480`). On first use with a new screen, trigger **4-corner calibration** via **SETUP → CALIBRATE**, the web portal (**Radio Display → SETUP → Calibrate TFT Touch**), or by holding a finger on the screen for 1 second during boot.

---
## Hardware & Wiring

### Components
* **Microcontroller:** `ESP32-S3-DevKitC-1-N16R8` (16MB Flash, 8MB OPI PSRAM)
* **Display & Touch:** 2.8" SPI TFT LCD (`MSP2807` / `F22801-A0`, 320×240, ILI9341 driver + XPT2046 resistive touch controller)
* **Audio DAC:** `GY-PCM5102` (PCM5102A I2S Stereo DAC with 3.5 mm line/headphone jack)
* **Storage:** SD-card-free design (all settings, touch calibration data, Wi-Fi profiles, and presets are stored in ESP32 NVS flash)

### I2S Audio DAC Connections (`ESP32-S3` → `PCM5102A`)

| PCM5102A Pin | ESP32-S3 Pin | Notes |
| :--- | :--- | :--- |
| **VIN** | `5V` (or `3.3V`) | Power supply |
| **GND** | `GND` | Common ground |
| **DIN** | `GPIO 9` | I2S Serial Data (`I2S_DOUT`) |
| **BCK** | `GPIO 3` | I2S Bit Clock (`I2S_BCLK`) |
| **LCK** | `GPIO 1` | I2S Word Select / Left-Right Clock (`I2S_LRC`) |
| **SCK** | `GND` | Tied to GND to use internal PLL |



| TFT Pin (`J2`) | ESP32-S3 Pin | Notes |
### TFT Touchscreen (2.8" ILI9341 or 4.0" ST7796S — Unified 12-Wire Harness)

Both displays use the exact same 12-wire connection to the ESP32-S3-DevKitC-1-N16R8. **Importantly, leave `SDO (MISO)` disconnected** on the 4.0" ST7796S so it does not hold the SPI MISO line and block XPT2046 touch reads on `GPIO 2`:

| Display Header Pin | ESP32-S3 GPIO | Function / Notes |
| :--- | :--- | :--- |
| **1. VCC** | `3.3V` (or `5V` if board has 3.3V regulator) | Check `J1` regulator jumper on back of PCB |
| **2. GND** | `GND` | Common ground |
| **3. CS** | `GPIO 8` | `TFT_CS` display chip select |
| **4. RESET** | `EN` (ESP32 Reset) | Tied to ESP32 hardware reset (`TFT_RST=-1`) |
| **5. DC (RS)** | `GPIO 12` | `TFT_DC` data/command select |
| **6. SDI (MOSI)** | `GPIO 18` | `TFT_MOSI` shared SPI data out |
| **7. SCK** | `GPIO 17` | `TFT_SCLK` shared SPI clock |
| **8. LED** | `GPIO 10` | `TFT_BL` PWM backlight brightness control |
| **9. SDO (MISO)** | **Not Connected** | Leave disconnected for both ILI9341 and ST7796S (prevents blocking touch MISO on ST7796S; not needed for display writes). |
| **10. T_CLK** | `GPIO 17` | Shared SPI clock |
| **11. T_CS** | `GPIO 15` | `TOUCH_CS` XPT2046 chip select |
| **12. T_DIN** | `GPIO 18` | Shared SPI data out |
| **13. T_DO** | `GPIO 2` | `TFT_MISO` — only wire connected to `GPIO 2` |
| **14. T_IRQ** | Not Connected | Unused (touch is software-polled by `TFT_eSPI`) |
