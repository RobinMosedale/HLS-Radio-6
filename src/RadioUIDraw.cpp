#include "RadioUI.h"
#include "RadioAudition.h"
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold15.h>
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold36.h>
#include <WiFi.h>
#include <time.h>

#define BADGE_BUF_LEN 24
#define VAL_BUF_LEN   8
#define CLOCK_SLOTS   5
#define VOL_MAX_STEPS 21

// WHAT: Paints the complete Main Screen layout from scratch.
// WHEN: Called on boot and whenever returning from Settings or Favourites submenus.
// HOW:  Clears background and draws top bar, station card, sliders, buttons, and VU panel.
// WITH: Uses DisplayLayout macros for 320x240 or 480x320 geometry.
void RadioUI::drawMainScreen() {
    _tft.setTextDatum(TL_DATUM);
    _tft.fillScreen(COL_BG);
    _lastMinute = -1;
    strcpy(_prevTimeStr, "     ");
    drawTopBar();
    drawStationCard();
    drawSliders();
    drawMainButtons();
    drawVuPanel();
}

// WHAT: Draws a 4-bar mobile-style Wi-Fi signal strength indicator.
// WHEN: Called by drawTopBar() and updateClockAndSignal().
// HOW:  Maps RSSI thresholds into 0..4 active green bars against dark border bars.
// WITH: x, y (top-left coordinates), rssi (Wi-Fi signal strength in dBm).
void RadioUI::drawWifiBars(int x, int y, int rssi) {
    int bars = 0;
    if (WiFi.status() == WL_CONNECTED) {
        if (rssi > -55) bars = 4;
        else if (rssi > -67) bars = 3;
        else if (rssi > -78) bars = 2;
        else bars = 1;
    }
    for (int i = 0; i < 4; i++) {
        int barH = 4 + (i * 4);
        int barY = y + (16 - barH);
        _tft.fillRect(x + (i * 6), barY, 4, barH, (i < bars) ? TFT_GREEN : COL_BORDER);
    }
}

// WHAT: Draws HH:MM clock digits with exact per-glyph spacing so digits never clip.
// WHEN: Called on full screen paint and incremental minute ticks.
// HOW:  Compares each character against _prevTimeStr and redraws only changed slots.
// WITH: forceRedraw (true to paint all 5 slots regardless of cache).
void RadioUI::drawClockText(bool forceRedraw) {
    const int slotX[CLOCK_SLOTS] = { 10, 31, 52, 62, 83 };
    const int slotW[CLOCK_SLOTS] = { 21, 21, 10, 21, 21 };
    struct tm timeinfo;
    char timeBuf[CLOCK_STR_LEN] = "--:--";
    if (getLocalTime(&timeinfo, 10)) strftime(timeBuf, sizeof(timeBuf), "%H:%M", &timeinfo);

    _tft.loadFont(NotoSansBold36);
    _tft.setTextColor(TFT_CYAN, TFT_BLACK, true);
    for (int i = 0; i < CLOCK_SLOTS; i++) {
        if (forceRedraw || timeBuf[i] != _prevTimeStr[i]) {
            _tft.fillRect(slotX[i], CLOCK_Y - 1, slotW[i], 35, TFT_BLACK);
            char glyph[GLYPH_BUF_LEN] = { timeBuf[i], '\0' };
            _tft.drawString(glyph, slotX[i], CLOCK_Y);
            _prevTimeStr[i] = timeBuf[i];
        }
    }
    _tft.unloadFont();
}

// WHAT: Renders the top status bar with HH:MM clock, IP address, and Wi-Fi bars.
// WHEN: Called once each time drawMainScreen() executes.
// HOW:  Fills top bar across UI_W and draws clock, right-aligned IP, and RSSI bars.
// WITH: Uses UI_W, TOPBAR_H, IP_RIGHT_X, and WIFI_BAR_X/Y macros.
void RadioUI::drawTopBar() {
    _tft.fillRect(0, 0, UI_W, TOPBAR_H, TFT_BLACK);
    _tft.drawFastHLine(0, TOPBAR_H, UI_W, COL_BORDER);
    drawClockText(true);

    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK, true);
    String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "Offline";
    _tft.drawRightString(ipStr, IP_RIGHT_X, IP_Y, 1);
    _tft.unloadFont();
    drawWifiBars(WIFI_BAR_X, WIFI_BAR_Y, WiFi.RSSI());
}

// WHAT: Draws central station card with 36px/26px auto-sized title and metadata.
// WHEN: Called on screen load, station change, audition toggle, or metadata arrival.
// HOW:  Renders card frame, FAV/PREVIEW badge, timezone, auto-fitted title, and metadata.
// WITH: Uses CARD_* layout macros and RadioAudition/RadioConfig state.
void RadioUI::drawStationCard() {
    bool isPreview = RadioAudition::isActive();
    int favIdx = _cfg.getActiveFavIndex();
    const FavStation& st = _cfg.getFavourite(favIdx);

    _tft.fillRoundRect(CARD_X, CARD_Y, CARD_W, CARD_H, 8, COL_CARD);
    _tft.drawRoundRect(CARD_X, CARD_Y, CARD_W, CARD_H, 8, isPreview ? TFT_ORANGE : COL_ACCENT);

    String title = isPreview
        ? String(RadioAudition::getState().name)
        : ((strlen(st.name) > 0) ? String(st.name) : "Empty Preset");
    _tft.loadFont(NotoSansBold36);
    _tft.setTextColor(TFT_WHITE, COL_CARD, true);
    if (_tft.textWidth(title) <= CARD_INNER_W) {
        _tft.drawString(title, CARD_PAD_X, CARD_TITLE_Y_36);
        _tft.unloadFont();
    } else {
        _tft.unloadFont();
        _tft.setTextFont(4);
        _tft.setTextSize(1);
        _tft.setTextColor(TFT_WHITE, COL_CARD, true);
        _tft.drawString(fitTextToWidth(title, CARD_INNER_W), CARD_PAD_X, CARD_TITLE_Y_F4);
    }

    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(isPreview ? TFT_ORANGE : TFT_YELLOW, COL_CARD, true);
    char badge[BADGE_BUF_LEN];
    if (isPreview) snprintf(badge, sizeof(badge), "PREVIEW");
    else snprintf(badge, sizeof(badge), "FAV %d / %d", favIdx + 1, MAX_FAVOURITES);
    _tft.drawString(badge, CARD_PAD_X, CARD_BADGE_Y);

    _tft.setTextColor(TFT_LIGHTGREY, COL_CARD, true);
    _tft.drawRightString(_cfg.getTimezoneLabel(), CARD_X + CARD_W - 10, CARD_BADGE_Y, 1);

    _tft.setTextColor(COL_ACCENT, COL_CARD, true);
    _tft.drawString(fitTextToWidth(_metaText, CARD_INNER_W), CARD_PAD_X, CARD_META_Y);
    _tft.unloadFont();
}

// WHAT: Draws both horizontal touch sliders (VOL and BRT) beside the vertical VU panel.
// WHEN: Called on Main Screen load and whenever either slider is touched.
// HOW:  Draws rounded cards, progress bars, thumb circles, and numeric value labels.
// WITH: Uses CTRL_*, VOL_Y, BRT_Y, TRACK_*, and KNOB_* macros.
void RadioUI::drawSliders() {
    _tft.loadFont(NotoSansBold15);
    uint8_t vol = _cfg.getVolume();
    _tft.fillRoundRect(CTRL_X, VOL_Y, CTRL_W, SLIDER_H, 6, COL_CARD);
    _tft.drawRoundRect(CTRL_X, VOL_Y, CTRL_W, SLIDER_H, 6, COL_BORDER);
    _tft.setTextColor(TFT_WHITE, COL_CARD, true);
    _tft.drawString("VOL", CTRL_X + 8, VOL_Y + SLIDER_LBL_Y_OFF);

    int volW = map(vol, 0, VOL_MAX_STEPS, 0, TRACK_W);
    _tft.fillRoundRect(TRACK_X, VOL_Y + TRACK_Y_OFF, TRACK_W, TRACK_H, 4, TFT_BLACK);
    if (volW > 0) _tft.fillRoundRect(TRACK_X, VOL_Y + TRACK_Y_OFF, volW, TRACK_H, 4, TFT_GREEN);
    _tft.fillCircle(TRACK_X + volW, VOL_Y + KNOB_Y_OFF, KNOB_R, TFT_WHITE);

    _tft.setTextColor(TFT_YELLOW, COL_CARD, true);
    char valBuf[VAL_BUF_LEN];
    snprintf(valBuf, sizeof(valBuf), "%2d", vol);
    _tft.drawRightString(valBuf, VAL_RIGHT_X, VOL_Y + SLIDER_LBL_Y_OFF, 1);

    _tft.fillRoundRect(CTRL_X, BRT_Y, CTRL_W, SLIDER_H, 6, COL_CARD);
    _tft.drawRoundRect(CTRL_X, BRT_Y, CTRL_W, SLIDER_H, 6, COL_BORDER);
    _tft.setTextColor(TFT_WHITE, COL_CARD, true);
    _tft.drawString("BRT", CTRL_X + 8, BRT_Y + SLIDER_LBL_Y_OFF);

    int brtW = map(_brightness, BRT_MIN_PCT, BRT_MAX_PCT, 0, TRACK_W);
    _tft.fillRoundRect(TRACK_X, BRT_Y + TRACK_Y_OFF, TRACK_W, TRACK_H, 4, TFT_BLACK);
    if (brtW > 0) _tft.fillRoundRect(TRACK_X, BRT_Y + TRACK_Y_OFF, brtW, TRACK_H, 4, COL_AMBER);
    _tft.fillCircle(TRACK_X + brtW, BRT_Y + KNOB_Y_OFF, KNOB_R, TFT_WHITE);

    _tft.setTextColor(COL_AMBER, COL_CARD, true);
    snprintf(valBuf, sizeof(valBuf), "%d%%", _brightness);
    _tft.drawRightString(valBuf, VAL_RIGHT_X, BRT_Y + SLIDER_LBL_Y_OFF, 1);
    _tft.unloadFont();
}

// WHAT: Renders the 4 bottom navigation buttons (PREV, NEXT, FAVS, SETUP) beside VU panel.
// WHEN: Called once each time drawMainScreen() executes.
// HOW:  Loops across BTN_COUNT using CTRL_X, BTN_STEP, BTN_W, and BTN_H macros.
// WITH: Uses DisplayLayout button macros.
void RadioUI::drawMainButtons() {
    const char* labels[BTN_COUNT] = {"PREV", "NEXT", "FAVS", "SETUP"};
    uint16_t borders[BTN_COUNT] = {COL_ACCENT, COL_ACCENT, TFT_ORANGE, TFT_GREEN};

    _tft.loadFont(NotoSansBold15);
    for (int i = 0; i < BTN_COUNT; i++) {
        int bx = CTRL_X + (i * BTN_STEP);
        _tft.fillRoundRect(bx, BTN_Y, BTN_W, BTN_H, 6, COL_BTN);
        _tft.drawRoundRect(bx, BTN_Y, BTN_W, BTN_H, 6, borders[i]);
        _tft.setTextColor(TFT_WHITE, COL_BTN, true);
        _tft.drawCentreString(labels[i], bx + (BTN_W / 2), BTN_TEXT_Y, 1);
    }
    _tft.unloadFont();
}
// END OF FILE
