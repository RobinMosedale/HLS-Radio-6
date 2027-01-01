#include "RadioUI.h"
#include "RadioRewindScreen.h"
#include "RadioAudition.h"
#include "BbcSchedule.h"
#include <WiFi.h>
#include <time.h>

#define STATUS_POLL_MS   1000
#define META_FLIP_MS     6000
#define PWM_MAX_DUTY     255

RadioUI::RadioUI(TFT_eSPI& tftRef, RadioConfig& cfgRef)
    : _tft(tftRef), _cfg(cfgRef) {}

void RadioUI::setBrightness(uint8_t pct) {
    _brightness = constrain(pct, BRT_MIN_PCT, BRT_MAX_PCT);
    uint8_t pwm = map(_brightness, 0, BRT_MAX_PCT, 0, PWM_MAX_DUTY);
    analogWrite(TFT_BL, pwm);
}

String RadioUI::fitTextToWidth(const String& src, int maxPx) {
    if (_tft.textWidth(src) <= maxPx) return src;
    String trimmed = src;
    while (trimmed.length() > 1 && _tft.textWidth(trimmed + "...") > maxPx) {
        trimmed.remove(trimmed.length() - 1);
    }
    return trimmed + "...";
}

void RadioUI::setStreamMetadata(const char* meta) {
    if (_metaText == meta) return;
    _metaText = meta;
    if (_screen == SCREEN_MAIN) drawStationSubLine();
}

void RadioUI::drawCurrentScreen() {
    if (_screen == SCREEN_MAIN) drawMainScreen();
    else if (_screen == SCREEN_SETTINGS) drawSettingsScreen();
    else if (_screen == SCREEN_REWIND) RadioRewindScreen::draw(_tft, _cfg);
    else drawFavPreviewScreen();
}

void RadioUI::updateClockAndSignal() {
    if (_screen != SCREEN_MAIN) return;
    unsigned long nowMs = millis();
    if (nowMs - _lastStatusMs < STATUS_POLL_MS) return;
    _lastStatusMs = nowMs;

    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5)) {
        if (timeinfo.tm_min != _lastMinute) {
            _lastMinute = timeinfo.tm_min;
            drawClockText(false);
        }
    }
    if (BbcSchedule::advanceOnRollover()) {
        _showNextMeta = false;
        _lastMetaFlipMs = nowMs;
        drawStationSubLine();
    } else if (!RadioAudition::isActive() && BbcSchedule::getCachedLive().valid &&
               strlen(BbcSchedule::getCachedLive().nextTitle) > 0 &&
               nowMs - _lastMetaFlipMs >= META_FLIP_MS) {
        _lastMetaFlipMs = nowMs;
        _showNextMeta = !_showNextMeta;
        drawStationSubLine();
    }
    drawWifiBars(WIFI_BAR_X, WIFI_BAR_Y, WiFi.RSSI());
}

void RadioUI::updateVuMeter(uint8_t left, uint8_t right) {
    if (_screen != SCREEN_MAIN) return;
    if (left == _vuL && right == _vuR) return;
    _vuL = left;
    _vuR = right;
    drawVuBars();
}
// END OF FILE
