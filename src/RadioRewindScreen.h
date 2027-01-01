#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "RadioConfig.h"
#include "DisplayLayout.h"

#define RW_BTN_COUNT        3
#define RW_SUB_MARGIN       10
#define RW_BTN_GAP          8
#define RW_STATUS_BUF_LEN   64

class RadioRewindScreen {
public:
    // WHAT: Renders the BBC Rewind / Timeshift submenu across 320x240 and 480x320.
    // WHEN: Called by RadioUI::drawCurrentScreen() when _screen == SCREEN_REWIND.
    // HOW:  Draws status card, RESTART PROG / -30s BACK row, and BACK / +30s / LIVE row.
    // WITH: tft (TFT_eSPI instance), cfg (RadioConfig instance).
    static void draw(TFT_eSPI& tft, RadioConfig& cfg);

    // WHAT: Handles touch events inside the BBC Rewind / Timeshift submenu.
    // WHEN: Called by RadioUI::handleTouch() when _screen == SCREEN_REWIND.
    // HOW:  Triggers BbcRewind commands or returns true when BACK is tapped.
    // WITH: x, y (touch coordinates), tft (TFT_eSPI instance), cfg (RadioConfig instance).
    static bool handleTouch(uint16_t x, uint16_t y, TFT_eSPI& tft, RadioConfig& cfg);
};
// END OF FILE
