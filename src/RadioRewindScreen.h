#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "RadioConfig.h"
#include "DisplayLayout.h"

#define RW_BTN_COUNT        4
#define RW_SUB_MARGIN       8
#define RW_BTN_GAP          6
#define RW_STATUS_BUF_LEN   64

class RadioRewindScreen {
public:
    // WHAT: Renders the BBC Rewind & Past-6h Catch-Up submenu across 320x240 and 480x320.
    // WHEN: Called by RadioUI::drawCurrentScreen() when _screen == SCREEN_REWIND.
    // HOW:  Draws compact status banner, scrollable past-programmes list, and 4 bottom action buttons.
    // WITH: tft (TFT_eSPI instance), cfg (RadioConfig instance).
    static void draw(TFT_eSPI& tft, RadioConfig& cfg);

    // WHAT: Handles touch events inside the BBC Rewind & Past-6h Catch-Up submenu.
    // WHEN: Called by RadioUI::handleTouch() when _screen == SCREEN_REWIND.
    // HOW:  Selects a past programme, pages the list, nudges ±30s, or returns true on BACK.
    // WITH: x, y (touch coordinates), tft (TFT_eSPI instance), cfg (RadioConfig instance).
    static bool handleTouch(uint16_t x, uint16_t y, TFT_eSPI& tft, RadioConfig& cfg);

    // WHAT: Resets Catch-Up pagination to page 0 when entering the screen.
    // WHEN: Called when opening SCREEN_REWIND.
    static void resetPage();
};
// END OF FILE