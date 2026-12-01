# ESP32-S3 Internet Radio (HLS + Global Community Radio)

![Unit](20261201_125412[1].jpg)
![Front Touchscreen UI](TouchScreen.jpg)

A self-contained, SD-card-free Internet Radio built on the **ESP32-S3 N16R8** (16MB Flash + 8MB OPI PSRAM), combining a **PCM5102A** I2S stereo DAC with a 2.8" **ILI9341** (320×240) **XPT2046** resistive touchscreen.

---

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

## Version 2 (`version-2` / `dev-2`) — Global Community Radio
> **Expands Version 1 capabilities to 15 preset slots, global station discovery via [radio-browser.info](https://radio-browser.info), NVRAM XPT2046 touch calibration, and a responsive browser replica of the ILI9341 screen.**

* **Expanded 15-Slot Favourites & Paged TFT Grid:** Supports up to 15 NVRAM presets (`FAV 1 / 15`) displayed via a paged (`1–10` / `11–15`) 2×5 grid on the ILI9341.
* **4-Corner XPT2046 Touch Calibration (`TouchCal`):**
  * **NVRAM Persistence:** Saves the 5-integer `TFT_eSPI::calibrateTouch()` matrix in NVS flash for automatic boot-time restoration.
  * **Three Calibration Triggers:** Launch via the on-screen **SETUP → CALIBRATE** button, the web portal's **Radio Display → SETUP → Calibrate TFT Touch** option, or by holding the screen for 1 second during power-on.
* **Responsive Web Radio Display Replica (`Radio Display` Tab):**
  * **Mobile & Desktop Scaling:** Fluidly mirrors the dark-slate ILI9341 interface (clock, IP/RSSI, station card, sliders, navigation buttons, and 15-slot drawer) across phones and PCs.
  * **Thread-Safe Deferred Execution:** Safely decouples `/api/tft` web control requests from real-time audio and display loops.
* **Global Community Radio Browser:** Queries `radio-browser.info` with mirror failover (`de2` / `fi1` / `de1`) and codec/bitrate tags (`[MP3 128k]`, `[AAC 96k]`) filtered by Country, Genre/Tag, Language, Codec, Top Voted, Most Clicked, or Name Search.
* **Temporary Audition & Resume State Machine:**
  * **Play Preview:** Auditions any discovered station without overwriting saved NVRAM presets, showing a highlighted **`PREVIEW`** badge on both the TFT and Web Radio Display.
  * **Append to Favourites & Resume:** Saves the auditioned station into the next open NVRAM slot and resumes playback (includes full-slot protection warnings when all 15 slots are full).
  * **Stop & Resume:** Cancels previews via web controls or TFT `PREV`/`NEXT` buttons to return to the active favourite.

---
## Version 3 (`version-3` / `dev-3`) — Global Community Radio, Touch Calibration & Web Display Replica
> **ILI9341 Touch screen calibration added. Web pages added to mirror ILI9341 displays as well as maintenance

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
