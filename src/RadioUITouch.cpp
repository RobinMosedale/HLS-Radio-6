#include "RadioUI.h"
#include "TouchCal.h"

#define SLOTS_PER_PAGE   10
#define ROWS_PER_COL     5
#define TOUCH_DEBOUNCE   220
#define TOUCH_POLL_MS    20
#define LEGACY_MAX_Y     180
#define VOL_MAX_STEPS    21
#define HIT_PAD_Y        2

extern uint8_t g_favPage;

// WHAT: Polls XPT2046 touch, normalizes coordinates, and dispatches to active screen.
// WHEN: Called continuously inside loop(), throttled to TOUCH_POLL_MS (20 ms).
// HOW:  Filters Z2 wrap-around spikes, applies legacy remap if uncalibrated, and routes by _screen.
// WITH: Uses _tft, _lastTouchMs, and _screen state.
UiAction RadioUI::handleTouch() {
    static uint32_t lastPollMs = 0;
    if (millis() - lastPollMs < TOUCH_POLL_MS) return ACTION_NONE;
    lastPollMs = millis();

    uint16_t touchX = 0, touchY = 0;
    if (!readFilteredTouch(_tft, &touchX, &touchY)) return ACTION_NONE;
    Serial.printf("[TOUCH] x=%u y=%u\n", touchX, touchY);

    if (millis() - _lastTouchMs < TOUCH_DEBOUNCE) return ACTION_NONE;
    _lastTouchMs = millis();

    if (!isTouchCalibrated()) {
        touchX = UI_W - touchX;
        touchY = map(touchY, 0, LEGACY_MAX_Y, 0, UI_H);
        if (touchY > UI_H) touchY = UI_H;
    }

    if (_screen == SCREEN_MAIN) return handleMainTouch(touchX, touchY);
    if (_screen == SCREEN_SETTINGS) return handleSettingsTouch(touchX, touchY);
    return handleFavPreviewTouch(touchX, touchY);
}

// WHAT: Handles touches on Main Screen (VOL slider, BRT slider, and 4 nav buttons).
// WHEN: Called by handleTouch() when _screen == SCREEN_MAIN.
// HOW:  Maps horizontal drags on TRACK_X..TRACK_X+TRACK_W and dispatches bottom buttons.
// WITH: x, y (normalized screen coordinates).
UiAction RadioUI::handleMainTouch(uint16_t x, uint16_t y) {
    if (x > CTRL_MAX_X) return ACTION_NONE;

    int trackEnd = TRACK_X + TRACK_W;
    if (y >= (VOL_Y - HIT_PAD_Y) && y <= (VOL_Y + SLIDER_H + HIT_PAD_Y)) {
        int clampedX = constrain(x, TRACK_X, trackEnd);
        uint8_t newVol = map(clampedX, TRACK_X, trackEnd, 0, VOL_MAX_STEPS);
        _cfg.setVolume(newVol);
        drawSliders();
        return ACTION_VOLUME_CHANGED;
    }

    if (y >= (BRT_Y - HIT_PAD_Y) && y <= (BRT_Y + SLIDER_H + HIT_PAD_Y)) {
        int clampedX = constrain(x, TRACK_X, trackEnd);
        uint8_t newBrt = map(clampedX, TRACK_X, trackEnd, BRT_MIN_PCT, BRT_MAX_PCT);
        setBrightness(newBrt);
        drawSliders();
        return ACTION_NONE;
    }

    if (y >= (BTN_Y - HIT_PAD_Y)) {
        int idx = (x - CTRL_X) / BTN_STEP;
        if (idx <= 0) {
            int prev = _cfg.getNextValidFav(_cfg.getActiveFavIndex(), -1);
            _cfg.setActiveFavIndex(prev);
            _metaText = "Tuning...";
            drawStationCard();
            return ACTION_STATION_CHANGED;
        } else if (idx == 1) {
            int next = _cfg.getNextValidFav(_cfg.getActiveFavIndex(), 1);
            _cfg.setActiveFavIndex(next);
            _metaText = "Tuning...";
            drawStationCard();
            return ACTION_STATION_CHANGED;
        } else if (idx == 2) {
            g_favPage = _cfg.getActiveFavIndex() / SLOTS_PER_PAGE;
            _screen = SCREEN_FAV_PREVIEW;
            drawCurrentScreen();
            return ACTION_NONE;
        } else {
            _screen = SCREEN_SETTINGS;
            drawCurrentScreen();
            return ACTION_NONE;
        }
    }
    return ACTION_NONE;
}

// WHAT: Handles touches in SETUP submenu (Timezone, Wi-Fi Beacon, Back, Calibrate).
// WHEN: Called by handleTouch() when _screen == SCREEN_SETTINGS.
// HOW:  Cycles timezone, starts AP beacon, returns home, or runs touch calibration.
// WITH: x, y (normalized screen coordinates).
UiAction RadioUI::handleSettingsTouch(uint16_t x, uint16_t y) {
    if (y >= SET_ROW1_Y && y <= (SET_ROW1_Y + SET_ROW_H)) {
        int nextTz = (_cfg.getTimezoneIndex() + 1) % _cfg.getTimezoneCount();
        _cfg.setTimezoneIndex(nextTz);
        drawSettingsScreen();
    } else if (y >= SET_ROW2_Y && y <= (SET_ROW2_Y + SET_ROW_H)) {
        return ACTION_START_WIFI_BEACON;
    } else if (y >= SUB_BOT_Y) {
        if (x >= UI_HALF_W) {
            runTouchCalibration(_tft);
            drawSettingsScreen();
        } else {
            _screen = SCREEN_MAIN;
            drawCurrentScreen();
        }
    }
    return ACTION_NONE;
}

// WHAT: Handles station selection and paging in the Favourites grid.
// WHEN: Called by handleTouch() when _screen == SCREEN_FAV_PREVIEW.
// HOW:  Computes 2x5 grid slot index or toggles page / returns to Main Screen.
// WITH: x, y (normalized screen coordinates).
UiAction RadioUI::handleFavPreviewTouch(uint16_t x, uint16_t y) {
    int gridEndY = FAV_GRID_Y + (ROWS_PER_COL * FAV_ROW_STEP);
    if (y >= FAV_GRID_Y && y <= gridEndY) {
        int col = (x < UI_HALF_W) ? 0 : 1;
        int row = (y - FAV_GRID_Y) / FAV_ROW_STEP;
        int slotIdx = (g_favPage * SLOTS_PER_PAGE) + (col * ROWS_PER_COL) + row;
        if (slotIdx >= 0 && slotIdx < MAX_FAVOURITES && strlen(_cfg.getFavourite(slotIdx).url) > 0) {
            _cfg.setActiveFavIndex(slotIdx);
            _metaText = "Tuning...";
            _screen = SCREEN_MAIN;
            drawCurrentScreen();
            return ACTION_STATION_CHANGED;
        }
    } else if (y >= SUB_BOT_Y) {
        if (x >= UI_HALF_W) {
            g_favPage = (g_favPage == 0) ? 1 : 0;
            drawFavPreviewScreen();
        } else {
            _screen = SCREEN_MAIN;
            drawCurrentScreen();
        }
    }
    return ACTION_NONE;
}
// END OF FILE
