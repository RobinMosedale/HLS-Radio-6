#include "RadioUI.h"
#include <WiFi.h>
#include <time.h>

#define STATUS_POLL_MS 1000
#define PWM_MAX_DUTY   255

// WHAT: Class constructor binding display and configuration references.
// WHEN: Runs once at global initialization before setup().
// HOW:  Initializes _tft and _cfg reference members.
// WITH: tftRef (TFT_eSPI instance), cfgRef (RadioConfig instance).
RadioUI::RadioUI(TFT_eSPI& tftRef, RadioConfig& cfgRef)
    : _tft(tftRef), _cfg(cfgRef) {}

// WHAT: Sets TFT backlight PWM duty cycle (10..100%) on TFT_BL.
// WHEN: Called on boot in main.cpp and whenever the brightness slider moves.
// HOW:  Constrains percentage to BRT_MIN_PCT..BRT_MAX_PCT and writes mapped PWM value.
// WITH: pct (brightness percentage 10..100).
void RadioUI::setBrightness(uint8_t pct) {
    _brightness = constrain(pct, BRT_MIN_PCT, BRT_MAX_PCT);
    uint8_t pwm = map(_brightness, 0, BRT_MAX_PCT, 0, PWM_MAX_DUTY);
    analogWrite(TFT_BL, pwm);
}

// WHAT: Trims proportional smooth-font text to fit inside a target pixel width.
// WHEN: Called before drawing station titles, metadata, and preset labels.
// HOW:  Iteratively removes trailing characters until string + "..." fits maxPx.
// WITH: src (input String), maxPx (maximum allowed pixel width).
String RadioUI::fitTextToWidth(const String& src, int maxPx) {
    if (_tft.textWidth(src) <= maxPx) return src;
    String trimmed = src;
    while (trimmed.length() > 1 && _tft.textWidth(trimmed + "...") > maxPx) {
        trimmed.remove(trimmed.length() - 1);
    }
    return trimmed + "...";
}

// WHAT: Updates the live stream metadata string on the station card.
// WHEN: Called by my_audio_info() in main.cpp when stream info arrives.
// HOW:  Stores meta in _metaText and redraws station card if SCREEN_MAIN is active.
// WITH: meta (null-terminated C string).
void RadioUI::setStreamMetadata(const char* meta) {
    _metaText = meta;
    if (_screen == SCREEN_MAIN) drawStationCard();
}

// WHAT: Routes rendering to whichever UI view (_screen) is active.
// WHEN: Called at end of setup() and on screen navigation.
// HOW:  Calls drawMainScreen(), drawSettingsScreen(), or drawFavPreviewScreen().
// WITH: Uses internal _screen state.
void RadioUI::drawCurrentScreen() {
    if (_screen == SCREEN_MAIN) drawMainScreen();
    else if (_screen == SCREEN_SETTINGS) drawSettingsScreen();
    else drawFavPreviewScreen();
}

// WHAT: Refreshes prominent HH:MM clock on minute rollover and updates Wi-Fi bars.
// WHEN: Called continuously inside loop(), throttled to 1,000 ms intervals.
// HOW:  Polls local SNTP time and redraws Wi-Fi signal strength at WIFI_BAR_X/Y.
// WITH: Uses internal _lastStatusMs and _lastMinute trackers.
void RadioUI::updateClockAndSignal() {
    if (_screen != SCREEN_MAIN) return;
    if (millis() - _lastStatusMs < STATUS_POLL_MS) return;
    _lastStatusMs = millis();

    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5)) {
        if (timeinfo.tm_min != _lastMinute) {
            _lastMinute = timeinfo.tm_min;
            drawClockText(false);
        }
    }
    drawWifiBars(WIFI_BAR_X, WIFI_BAR_Y, WiFi.RSSI());
}

// WHAT: Updates and renders stereo L/R VU levels inside the VU panel.
// WHEN: Triggered by Audio::evt_vu callback (~50 ms cadence, range 0..255).
// HOW:  Skips redundant redraws when values are unchanged; otherwise calls drawVuBars().
// WITH: left (0..255), right (0..255).
void RadioUI::updateVuMeter(uint8_t left, uint8_t right) {
    if (_screen != SCREEN_MAIN) return;
    if (left == _vuL && right == _vuR) return;
    _vuL = left;
    _vuR = right;
    drawVuBars();
}
// END OF FILE
