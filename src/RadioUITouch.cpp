#include "RadioUI.h"
#include "TouchCal.h"

#define SLOTS_PER_PAGE   10
#define TOUCH_DEBOUNCE   220
#define SCREEN_W         320
#define SCREEN_H         240
#define LEGACY_MAX_Y     180
#define HALF_SCREEN_X    160

extern uint8_t g_favPage;

// WHAT: Polls XPT2046 touch, normalizes coordinates, and dispatches to active screen.
// WHEN: Called continuously inside loop().
// HOW:  Uses native calibrated coordinates if saved, or legacy remap as fallback.
// WITH: Uses _tft, _lastTouchMs, and _screen state.
UiAction RadioUI::handleTouch() {
    uint16_t touchX = 0, touchY = 0;
    if (!_tft.getTouch(&touchX, &touchY)) return ACTION_NONE;

    if (millis() - _lastTouchMs < TOUCH_DEBOUNCE) return ACTION_NONE;
    _lastTouchMs = millis();

    if (!isTouchCalibrated()) {
        touchX = SCREEN_W - touchX;
        touchY = map(touchY, 0, LEGACY_MAX_Y, 0, SCREEN_H);
        if (touchY > SCREEN_H) touchY = SCREEN_H;
    }

    if (_screen == SCREEN_MAIN) return handleMainTouch(touchX, touchY);
    if (_screen == SCREEN_SETTINGS) return handleSettingsTouch(touchX, touchY);
    return handleFavPreviewTouch(touchX, touchY);
}

// WHAT: Handles touches on Main Screen (VOL slider, BRT slider, and 4 nav buttons).
// WHEN: Called by handleTouch() when _screen == SCREEN_MAIN.
// HOW:  Maps horizontal drags on sliders and dispatches bottom button taps.
// WITH: x, y (normalized 320x240 screen coordinates).
UiAction RadioUI::handleMainTouch(uint16_t x, uint16_t y) {
    if (x > 274) return ACTION_NONE;

    if (y >= 116 && y <= 149) {
        int clampedX = constrain(x, 54, 222);
        uint8_t newVol = map(clampedX, 54, 222, 0, 21);
        _cfg.setVolume(newVol);
        drawSliders();
        return ACTION_VOLUME_CHANGED;
    }

    if (y >= 150 && y <= 184) {
        int clampedX = constrain(x, 54, 222);
        uint8_t newBrt = map(clampedX, 54, 222, BRT_MIN_PCT, BRT_MAX_PCT);
        setBrightness(newBrt);
        drawSliders();
        return ACTION_NONE;
    }

    if (y >= 186) {
        if (x < 74) {
            int prev = _cfg.getNextValidFav(_cfg.getActiveFavIndex(), -1);
            _cfg.setActiveFavIndex(prev);
            _metaText = "Tuning...";
            drawStationCard();
            return ACTION_STATION_CHANGED;
        } else if (x < 141) {
            int next = _cfg.getNextValidFav(_cfg.getActiveFavIndex(), 1);
            _cfg.setActiveFavIndex(next);
            _metaText = "Tuning...";
            drawStationCard();
            return ACTION_STATION_CHANGED;
        } else if (x < 208) {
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
// WITH: x, y (normalized 320x240 screen coordinates).
UiAction RadioUI::handleSettingsTouch(uint16_t x, uint16_t y) {
    if (y >= 38 && y <= 94) {
        int nextTz = (_cfg.getTimezoneIndex() + 1) % _cfg.getTimezoneCount();
        _cfg.setTimezoneIndex(nextTz);
        drawSettingsScreen();
    } else if (y >= 104 && y <= 160) {
        return ACTION_START_WIFI_BEACON;
    } else if (y >= 174) {
        if (x >= HALF_SCREEN_X) {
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
// WITH: x, y (normalized 320x240 screen coordinates).
UiAction RadioUI::handleFavPreviewTouch(uint16_t x, uint16_t y) {
    if (y >= 36 && y <= 166) {
        int col = (x < HALF_SCREEN_X) ? 0 : 1;
        int row = (y - 36) / 26;
        int slotIdx = (g_favPage * SLOTS_PER_PAGE) + (col * 5) + row;
        if (slotIdx >= 0 && slotIdx < MAX_FAVOURITES && strlen(_cfg.getFavourite(slotIdx).url) > 0) {
            _cfg.setActiveFavIndex(slotIdx);
            _metaText = "Tuning...";
            _screen = SCREEN_MAIN;
            drawCurrentScreen();
            return ACTION_STATION_CHANGED;
        }
    } else if (y >= 174) {
        if (x >= HALF_SCREEN_X) {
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
