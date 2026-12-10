# ESP32-S3 Internet Radio (HLS + Global Community Radio)

![Unit](20261201_125412[1].jpg)
![Front Touchscreen UI](TouchScreen.jpg)

A self-contained, SD-card-free Internet Radio built on the **ESP32-S3 N16R8** (16MB Flash + 8MB OPI PSRAM), combining a **PCM5102A** I2S stereo DAC with a 2.8" **ILI9341** (320×240) **XPT2046** resistive touchscreen.

---
A self-contained, touchscreen Internet Radio powered by the ESP32-S3, engineered for reliability and effortless station discovery without external storage cards.

### Key Design Highlights

- **Universal HLS & Standard Streaming (Including BBC Radio):** Decodes both segmented HTTP Live Streaming (`.m3u8` / AAC-LC) and continuous Shoutcast/Icecast streams (`MP3`, `AAC`, `OGG`, `FLAC`) via I2S DAC, unlocking full access to live BBC national, regional, and local radio alongside global broadcasters.
- **Zero-SD-Card Architecture:** Eliminates fragile SD card readers and filesystem corruption by storing all 15 station presets, 10 Wi-Fi networks, volume, timezone, and touch calibration data directly in onboard NVRAM (NVS) flash, backed by full JSON export/import over Wi-Fi.
- **Live Online Station Discovery & Non-Destructive Auditioning:** Queries live, up-to-date BBC HLS playlists and the global `radio-browser.info` directory directly from the built-in web portal—letting you search by country, genre, language, or codec, preview streams immediately without overwriting saved presets, and append favourites with one click.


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

### Display & Touch Connections (`ESP32-S3` → `2.8" ILI9341 TFT`)

| TFT Pin (`J2`) | ESP32-S3 Pin | Notes |
| :--- | :--- | :--- |
| **VCC** | `3.3V` (or `5V`) | Power supply (check onboard regulator jumper) |
| **GND** | `GND` | Common ground |
| **LED** | `GPIO 10` | PWM Backlight control (`TFT_BL`) |
| **SCK** | `GPIO 17` | Hardware SPI Clock (`TFT_SCLK` @ 27 MHz) |
| **SDI (MOSI)** | `GPIO 18` | Hardware SPI Data Out (`TFT_MOSI`) |
| **SDO (MISO)** | `GPIO 2` | Hardware SPI Data In (`TFT_MISO`) |
| **CS** | `GPIO 8` | Display Chip Select (`TFT_CS`) |
| **DC** | `GPIO 12` | Data / Command select (`TFT_DC`) |
| **RESET** | `3.3V` (or `EN`) | Software-disabled (`TFT_RST=-1`), tied high |
| **T_CLK** | `GPIO 17` | Shared with SPI `SCK` |
| **T_DIN** | `GPIO 18` | Shared with SPI `MOSI` |
| **T_DO** | `GPIO 2` | Shared with SPI `MISO` |
| **T_CS** | `GPIO 15` | XPT2046 Touch Chip Select (`TOUCH_CS` @ 2.5 MHz) |
