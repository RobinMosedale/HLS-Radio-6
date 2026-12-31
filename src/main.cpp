#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include "Audio.h"
#include <TFT_eSPI.h>
#include "RadioConfig.h"
#include "RadioUI.h"
#include "WiFiPortal.h"
#include "RadioAudition.h"
#include "TouchCal.h"
#include "WebTftApi.h"

#define I2S_DOUT                9
#define I2S_BCLK                3
#define I2S_LRC                 1
#define I2S_DMA_DESC_CNT        32
#define I2S_DMA_FRAME_CNT       160
#define VU_CH_LEFT              0
#define VU_CH_RIGHT             1
#define META_BUF_LEN            48
#define LOOP_STACK_BYTES        20480
#define LOOP_YIELD_MS           1
#define WEB_SERVICE_MS          11
#define TOUCH_POLL_MS           23
#define VU_UPDATE_MS            41
#define HEALTH_CHECK_MS         503
#define SERIAL_BAUD             115200
#define DEFAULT_BRT_PCT         85
#define BOOT_HOLD_MS            1000
#define STREAM_CONNECT_GRACE_MS 18000
#define STREAM_TIMEOUT_MS       15000
#define RECONNECT_BACKOFF_MS    6000
#define IGNORE_CLOSE_MS         4000

SET_LOOP_TASK_STACK_SIZE(LOOP_STACK_BYTES);

TFT_eSPI tft = TFT_eSPI();
RadioConfig config;
RadioUI ui(tft, config);
WiFiPortal wifiPortal(tft, config);
Audio audio;

volatile bool tuneRequested = false;
volatile bool streamDropped = false;
volatile uint8_t latestVuL = 0;
volatile uint8_t latestVuR = 0;
bool isHlsStream = true;
unsigned long lastStreamActivityMs = 0;
unsigned long lastReconnectAttemptMs = 0;
unsigned long ignoreClosingUntilMs = 0;

// WHAT: Flags the main loop to tune to the active favourite or audition stream.
// WHEN: Called on boot, station change, watchdog reconnect, or web preview trigger.
// HOW:  Sets volatile tuneRequested = true for safe execution inside loop().
// WITH: No parameters.
void playActiveFavourite() {
    tuneRequested = true;
}

// WHAT: Stops any current stream and connects I2S audio to the queued target URL.
// WHEN: Called at the top of loop() whenever tuneRequested is true.
// HOW:  Resolves target URL, classifies HLS vs. standard stream, resets timers, and tunes.
// WITH: Uses global audio, ui, config, and RadioAudition state.
void executePendingTune() {
    if (!tuneRequested) return;
    tuneRequested = false;

    const char* targetName = nullptr;
    const char* targetUrl  = nullptr;
    if (RadioAudition::isActive()) {
        const AuditionState& aud = RadioAudition::getState();
        targetName = aud.name;
        targetUrl  = aud.url;
    } else {
        const FavStation& st = config.getFavourite(config.getActiveFavIndex());
        targetName = st.name;
        targetUrl  = st.url;
    }
    if (!targetUrl || strlen(targetUrl) == 0) return;

    isHlsStream = (strstr(targetUrl, ".m3u8") != nullptr);
    ignoreClosingUntilMs = millis() + IGNORE_CLOSE_MS;
    audio.stopSong();
    latestVuL = 0;
    latestVuR = 0;
    ui.updateVuMeter(0, 0);
    streamDropped = false;
    lastStreamActivityMs = millis();
    lastReconnectAttemptMs = millis();

    ui.setStreamMetadata(RadioAudition::isActive() ? "Previewing..." : "Connecting...");
    ui.drawCurrentScreen();
    Serial.printf("[PLAYER] Tuning (%s): %s -> %s\n", isHlsStream ? "HLS" : "STD", targetName, targetUrl);
    audio.connecttohost(targetUrl);
    lastStreamActivityMs = millis();
}

// WHAT: Receives asynchronous audio task callbacks without blocking on SPI TFT writes.
// WHEN: Invoked by ESP32-audioI2S's internal audio task during playback.
// HOW:  Caches VU bytes in volatile variables for loop() to draw; updates metadata/drop flags.
// WITH: m (Audio::msg_t event structure).
void my_audio_info(Audio::msg_t m) {
    if (m.e == Audio::evt_vu) {
        if (m.vec1.size() >= 2) {
            latestVuL = m.vec1[VU_CH_LEFT];
            latestVuR = m.vec1[VU_CH_RIGHT];
        }
        return;
    }
    Serial.printf("[%lu] e=%d buf=%u/%u rssi=%d msg=%s\n",
                 millis(), m.e, audio.inBufferFilled(), audio.inBufferFree(), WiFi.RSSI(), m.msg);
    lastStreamActivityMs = millis();
    if (m.e == Audio::evt_streamtitle) ui.setStreamMetadata(m.msg);
    else if (m.e == Audio::evt_bitrate) {
        long bps = atol(m.msg);
        char rateBuf[META_BUF_LEN];
        if (bps >= 1000) snprintf(rateBuf, sizeof(rateBuf), "%ld kbps", (bps + 500) / 1000);
        else snprintf(rateBuf, sizeof(rateBuf), "%s bps", m.msg);
        ui.setStreamMetadata(rateBuf);
    } else if (m.e == Audio::evt_eof && millis() > ignoreClosingUntilMs) streamDropped = true;
    else if (m.e == Audio::evt_info && millis() > ignoreClosingUntilMs) {
        if (strstr(m.msg, "failed") || strstr(m.msg, "timeout")) streamDropped = true;
    }
}

// WHAT: Monitors BBC HLS (.m3u8) segment delivery using the proven segment timeout logic.
// WHEN: Called by checkStreamHealth() only when isHlsStream is true.
// HOW:  Reconnects on EOF/error or if HLS segment activity pauses past STREAM_TIMEOUT_MS.
// WITH: Uses global streamDropped, audio.isRunning(), and timestamp trackers.
void checkHlsStreamHealth() {
    unsigned long idleMs = millis() - lastStreamActivityMs;
    unsigned long limitMs = audio.isRunning() ? STREAM_TIMEOUT_MS : STREAM_CONNECT_GRACE_MS;
    bool stalled = (idleMs > limitMs);

    if ((streamDropped || stalled) && (millis() - lastReconnectAttemptMs > RECONNECT_BACKOFF_MS)) {
        ui.setStreamMetadata("Reconnecting...");
        playActiveFavourite();
    }
}

// WHAT: Monitors continuous standard streams (MP3/AAC/OGG) without 15s idle false-positives.
// WHEN: Called by checkStreamHealth() only when isHlsStream is false.
// HOW:  Reconnects only on explicit EOF/error flags or if initial connection exceeds grace time.
// WITH: Uses global streamDropped, audio.isRunning(), and timestamp trackers.
void checkStandardStreamHealth() {
    unsigned long idleMs = millis() - lastStreamActivityMs;
    bool stalled = (!audio.isRunning() && idleMs > STREAM_CONNECT_GRACE_MS);

    if ((streamDropped || stalled) && (millis() - lastReconnectAttemptMs > RECONNECT_BACKOFF_MS)) {
        ui.setStreamMetadata("Reconnecting...");
        playActiveFavourite();
    }
}

// WHAT: Dispatches stream health checks to the dedicated HLS or standard stream handler.
// WHEN: Called by loop() on HEALTH_CHECK_MS intervals when Wi-Fi is connected.
// HOW:  Branches on isHlsStream so HLS and standard streams never interfere with each other.
// WITH: Uses global isHlsStream flag.
void checkStreamHealth() {
    if (WiFi.status() != WL_CONNECTED || tuneRequested) return;
    if (isHlsStream) checkHlsStreamHealth();
    else checkStandardStreamHealth();
}

// WHAT: Initializes display, touch calibration, NVRAM config, Wi-Fi, NTP, web UI, and I2S DAC.
// WHEN: Runs once at power-on / reset.
// HOW:  Executes sequential hardware and network bring-up with boot splash updates.
// WITH: Uses global tft, ui, config, wifiPortal, and audio instances.
void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(500);
    pinMode(TFT_BL, OUTPUT);
    ui.setBrightness(DEFAULT_BRT_PCT);
    pinMode(TOUCH_CS, OUTPUT);
    digitalWrite(TOUCH_CS, HIGH);
    SPI.begin(TFT_SCLK, TFT_MISO, TFT_MOSI, TFT_CS);
    tft.init();

    tft.setRotation(TFT_ROTATION);
    loadTouchCal(tft);

    uint16_t tx = 0, ty = 0;
    if (readFilteredTouch(tft, &tx, &ty)) {
        delay(BOOT_HOLD_MS);
        if (readFilteredTouch(tft, &tx, &ty)) runTouchCalibration(tft);
    }

    ui.showBootScreen("Initialising storage...");
    config.begin();
    RadioAudition::setPlaybackCallback(playActiveFavourite);
    ui.showBootScreen("Connecting to Wi-Fi...");
    wifiPortal.connectOrStartBeacon("BBC-Radio-Setup");
    WiFi.setSleep(false);
    ui.showBootScreen("Syncing NTP time...");
    config.applyTimezone();
    ui.drawCurrentScreen();
    WebTftApi::bindUi(ui);
    Audio::audio_info_callback = my_audio_info;

    audio.settings.DMA_DESC_NUM = I2S_DMA_DESC_CNT;
    audio.settings.DMA_FRAME_NUM = I2S_DMA_FRAME_CNT;
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio.setVolume(config.getVolume());
    audio.settings.VU_LEVEL = true;
    playActiveFavourite();
}

// WHAT: Runs rate-monotonic minor frames with coprime periods and single-slot dispatch.
// WHEN: Runs continuously on Core 1 after setup() completes.
// HOW:  Executes audio.loop() every tick plus at most one coprime UI/Web/Watchdog slot.
// WITH: Uses global audio, wifiPortal, ui, config, and static frame timers.
void loop() {
    static unsigned long lastWebMs    = 2;
    static unsigned long lastTouchMs  = 5;
    static unsigned long lastVuMs     = 9;
    static unsigned long lastHealthMs = 13;

    executePendingTune();
    audio.loop();

    unsigned long now = millis();
    if (now - lastWebMs >= WEB_SERVICE_MS) {
        lastWebMs = now;
        wifiPortal.handleClient();
        WebTftApi::servicePending(config, ui, audio, wifiPortal);
    } else if (now - lastTouchMs >= TOUCH_POLL_MS) {
        lastTouchMs = now;
        UiAction act = ui.handleTouch();
        if (act == ACTION_STATION_CHANGED) {
            if (RadioAudition::isActive()) RadioAudition::stopAndResume(config);
            else playActiveFavourite();
        } else if (act == ACTION_VOLUME_CHANGED) audio.setVolume(config.getVolume());
        else if (act == ACTION_START_WIFI_BEACON) {
            audio.stopSong();
            wifiPortal.clearAllCredentials();
            ESP.restart();
        }
    } else if (now - lastVuMs >= VU_UPDATE_MS) {
        lastVuMs = now;
        ui.updateVuMeter(latestVuL, latestVuR);
    } else if (now - lastHealthMs >= HEALTH_CHECK_MS) {
        lastHealthMs = now;
        checkStreamHealth();
    } else {
        ui.updateClockAndSignal();
    }
    vTaskDelay(pdMS_TO_TICKS(LOOP_YIELD_MS));
}
// END OF FILE
