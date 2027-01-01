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
#include "StreamGuard.h"
#include "BbcRewind.h"
#include "BbcSchedule.h"
#include "WebOta.h"

#define I2S_DOUT            9
#define I2S_BCLK            3
#define I2S_LRC             1
#define I2S_DMA_DESC_CNT    32
#define I2S_DMA_FRAME_CNT   160
#define LOOP_STACK_BYTES    20480
#define LOOP_YIELD_MS       1
#define WEB_SERVICE_MS      11
#define TOUCH_POLL_MS       23
#define VU_UPDATE_MS        41
#define HEALTH_CHECK_MS     503
#define SERIAL_BAUD         115200
#define BOOT_SERIAL_WAIT_MS 500
#define DEFAULT_BRT_PCT     85
#define BOOT_HOLD_MS        1000
#define NTP_WAIT_MAX_MS     5000
#define NTP_POLL_STEP_MS    50
#define NTP_VALID_EPOCH     1700000000L

SET_LOOP_TASK_STACK_SIZE(LOOP_STACK_BYTES);

TFT_eSPI tft = TFT_eSPI();
RadioConfig config;
RadioUI ui(tft, config);
WiFiPortal wifiPortal(tft, config);
Audio audio;
volatile bool tuneRequested = false;

void playActiveFavourite() { tuneRequested = true; }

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

    bool isHls = (strstr(targetUrl, ".m3u8") != nullptr);
    BbcRewind::reset();
    StreamGuard::onTuneStart(isHls);
    audio.stopSong();
    if (!RadioAudition::isActive() && strstr(targetUrl, ".norewind.m3u8")) BbcSchedule::refreshLiveCache(targetUrl);
    else BbcSchedule::clearCache();
    ui.setStreamMetadata(RadioAudition::isActive() ? "Previewing..." : "Connecting...");
    ui.drawCurrentScreen();
    Serial.printf("[PLAYER] Tuning (%s): %s -> %s\n", isHls ? "HLS" : "STD", targetName, targetUrl);
    audio.connecttohost(targetUrl);
    StreamGuard::markConnected();
}

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(BOOT_SERIAL_WAIT_MS);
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
    unsigned long ntpDeadline = millis() + NTP_WAIT_MAX_MS;
    while (time(nullptr) < NTP_VALID_EPOCH && millis() < ntpDeadline) delay(NTP_POLL_STEP_MS);
    ui.drawCurrentScreen();
    WebTftApi::bindUi(ui);
    WebOta::bind(audio, ui);
    StreamGuard::bind(audio, ui);
    Audio::audio_info_callback = StreamGuard::onAudioInfo;

    audio.settings.DMA_DESC_NUM = I2S_DMA_DESC_CNT;
    audio.settings.DMA_FRAME_NUM = I2S_DMA_FRAME_CNT;
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio.setVolume(config.getVolume());
    audio.settings.VU_LEVEL = true;
    playActiveFavourite();
}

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
        BbcRewind::servicePending(config, audio, ui);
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
        uint8_t vuL = 0, vuR = 0;
        StreamGuard::getVuLevels(vuL, vuR);
        ui.updateVuMeter(vuL, vuR);
    } else if (now - lastHealthMs >= HEALTH_CHECK_MS) {
        lastHealthMs = now;
        StreamGuard::checkHealth(tuneRequested);
    } else {
        ui.updateClockAndSignal();
    }
    vTaskDelay(pdMS_TO_TICKS(LOOP_YIELD_MS));
}
// END OF FILE
