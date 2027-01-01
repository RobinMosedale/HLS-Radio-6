#include "RadioUI.h"
#include "RadioRewindScreen.h"
#include "RadioAudition.h"
#include "TouchCal.h"

#define SLOTS_PER_PAGE   10
#define ROWS_PER_COL     5
#define TOUCH_DEBOUNCE   220
#define TOUCH_POLL_MS    20
#define LEGACY_MAX_Y     180
#define VOL_MAX_STEPS    21
#define HIT_PAD_Y        2

extern uint8_t g_favPage;

UiAction RadioUI::handleTouch() {
    static uint32_t lastPollMs = 0;
    if (millis() - lastPollMs < TOUCH_POLL_MS) return ACTION_NONE;
    lastPollMs = millis();
    uint16_t touchX = 0, touchY = 0;
    if (!readFilteredTouch(_tft, &touchX, &touchY)) return ACTION_NONE;
    if (millis() - _lastTouchMs < TOUCH_DEBOUNCE) return ACTION_NONE;
    _lastTouchMs = millis();
    if (!isTouchCalibrated()) {
        touchX = UI_W - touchX;
        touchY = map(touchY, 0, LEGACY_MAX_Y, 0, UI_H);
        if (touchY > UI_H) touchY = UI_H;
    }
    if (_screen == SCREEN_MAIN) return handleMainTouch(touchX, touchY);
    if (_screen == SCREEN_SETTINGS) return handleSettingsTouch(touchX, touchY);
    if (_screen == SCREEN_REWIND) {
        if (RadioRewindScreen::handleTouch(touchX, touchY, _tft, _cfg)) { _screen = SCREEN_MAIN; drawCurrentScreen(); }
        return ACTION_NONE;
    }
    return handleFavPreviewTouch(touchX, touchY);
}

UiAction RadioUI::handleMainTouch(uint16_t x, uint16_t y) {
    if (y >= CARD_Y && y <= (CARD_Y + CARD_H)) {
        const FavStation& st = _cfg.getFavourite(_cfg.getActiveFavIndex());
        if (!RadioAudition::isActive() && strstr(st.url, ".norewind.m3u8") != nullptr) {
            _screen = SCREEN_REWIND;
            drawCurrentScreen();
        }
        return ACTION_NONE;
    }
    if (x > CTRL_MAX_X) return ACTION_NONE;
    int trackEnd = TRACK_X + TRACK_W;
    if (y >= (VOL_Y - HIT_PAD_Y) && y <= (VOL_Y + SLIDER_H + HIT_PAD_Y)) {
        _cfg.setVolume(map(constrain(x, TRACK_X, trackEnd), TRACK_X, trackEnd, 0, VOL_MAX_STEPS));
        drawSliders();
        return ACTION_VOLUME_CHANGED;
    }
    if (y >= (BRT_Y - HIT_PAD_Y) && y <= (BRT_Y + SLIDER_H + HIT_PAD_Y)) {
        setBrightness(map(constrain(x, TRACK_X, trackEnd), TRACK_X, trackEnd, BRT_MIN_PCT, BRT_MAX_PCT));
        drawSliders();
        return ACTION_NONE;
    }
    if (y >= (BTN_Y - HIT_PAD_Y)) {
        int idx = (x - CTRL_X) / BTN_STEP;
        if (idx <= 1) {
            _cfg.setActiveFavIndex(_cfg.getNextValidFav(_cfg.getActiveFavIndex(), idx == 1 ? 1 : -1));
            _metaText = "Tuning...";
            drawStationCard();
            return ACTION_STATION_CHANGED;
        }
        g_favPage = _cfg.getActiveFavIndex() / SLOTS_PER_PAGE;
        _screen = (idx == 2) ? SCREEN_FAV_PREVIEW : SCREEN_SETTINGS;
        drawCurrentScreen();
    }
    return ACTION_NONE;
}

UiAction RadioUI::handleSettingsTouch(uint16_t x, uint16_t y) {
    if (y >= SET_ROW1_Y && y <= (SET_ROW1_Y + SET_ROW_H)) { _cfg.setTimezoneIndex((_cfg.getTimezoneIndex() + 1) % _cfg.getTimezoneCount()); drawSettingsScreen(); }
    else if (y >= SET_ROW2_Y && y <= (SET_ROW2_Y + SET_ROW_H)) return ACTION_START_WIFI_BEACON;
    else if (y >= SUB_BOT_Y) { if (x >= UI_HALF_W) { runTouchCalibration(_tft); drawSettingsScreen(); } else { _screen = SCREEN_MAIN; drawCurrentScreen(); } }
    return ACTION_NONE;
}

UiAction RadioUI::handleFavPreviewTouch(uint16_t x, uint16_t y) {
    int gridEndY = FAV_GRID_Y + (ROWS_PER_COL * FAV_ROW_STEP);
    if (y >= FAV_GRID_Y && y <= gridEndY) {
        int slotIdx = (g_favPage * SLOTS_PER_PAGE) + ((x < UI_HALF_W ? 0 : 1) * ROWS_PER_COL) + ((y - FAV_GRID_Y) / FAV_ROW_STEP);
        if (slotIdx >= 0 && slotIdx < MAX_FAVOURITES && strlen(_cfg.getFavourite(slotIdx).url) > 0) {
            _cfg.setActiveFavIndex(slotIdx);
            _metaText = "Tuning...";
            _screen = SCREEN_MAIN;
            drawCurrentScreen();
            return ACTION_STATION_CHANGED;
        }
    } else if (y >= SUB_BOT_Y) {
        if (x >= UI_HALF_W) { g_favPage = (g_favPage == 0) ? 1 : 0; drawFavPreviewScreen(); }
        else { _screen = SCREEN_MAIN; drawCurrentScreen(); }
    }
    return ACTION_NONE;
}
// END OF FILE
