#ifndef RADIO_UI_H
#define RADIO_UI_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "RadioConfig.h"
#include "DisplayLayout.h"

#define COL_BG        0x0841
#define COL_CARD      0x10A2
#define COL_BORDER    0x31A6
#define COL_ACCENT    0x05DF
#define COL_BTN       0x2124
#define COL_AMBER     0xFD20

#define CLOCK_STR_LEN 6
#define GLYPH_BUF_LEN 2
#define BTN_COUNT     4
#define BRT_MIN_PCT   10
#define BRT_MAX_PCT   100

// DATA STRUCTURE: UiScreen
// Purpose: Enumerates the active screen views rendered by RadioUI.
enum UiScreen {
    SCREEN_MAIN,
    SCREEN_SETTINGS,
    SCREEN_FAV_PREVIEW
};

// DATA STRUCTURE: UiAction
// Purpose: Event codes returned by handleTouch() to main.cpp loop().
enum UiAction {
    ACTION_NONE,
    ACTION_STATION_CHANGED,
    ACTION_VOLUME_CHANGED,
    ACTION_START_WIFI_BEACON
};

// DATA STRUCTURE: RadioUI
// Purpose: Manages responsive TFT graphics rendering and touch input across 320x240 and 480x320.
class RadioUI {
public:
    // WHAT: Constructs RadioUI with references (&) to global display and config instances.
    // WHEN: Runs once at global initialization before setup().
    // HOW:  Stores references in _tft and _cfg member fields.
    // WITH: tftRef (TFT_eSPI instance), cfgRef (RadioConfig instance).
    RadioUI(TFT_eSPI& tftRef, RadioConfig& cfgRef);

    // WHAT: Renders the boot splash card and live status progress pill.
    // WHEN: Called during setup() in main.cpp.
    // HOW:  Draws outer frame once and refreshes status text inside bottom pill.
    // WITH: statusMsg (null-terminated status string).
    void showBootScreen(const char* statusMsg);

    // WHAT: Redraws whichever screen view (_screen) is currently active.
    // WHEN: Called after setup() and whenever switching between Main, Favs, and Settings.
    // HOW:  Dispatches to drawMainScreen(), drawSettingsScreen(), or drawFavPreviewScreen().
    // WITH: Uses internal _screen state.
    void drawCurrentScreen();

    // WHAT: Updates the HH:MM digital clock and 4-bar Wi-Fi RSSI indicator.
    // WHEN: Called continuously inside loop(), throttled to 1,000 ms.
    // HOW:  Redraws changed clock digits and updates signal bars at WIFI_BAR_X/Y.
    // WITH: Uses internal _lastStatusMs and _lastMinute state.
    void updateClockAndSignal();

    // WHAT: Updates and renders stereo L/R VU levels inside the VU meter panel.
    // WHEN: Triggered by Audio::evt_vu callback (~50 ms cadence).
    // HOW:  Compares new levels against cached _vuL/_vuR and calls drawVuBars().
    // WITH: left (0..255), right (0..255).
    void updateVuMeter(uint8_t left, uint8_t right);

    // WHAT: Updates stream metadata text and refreshes the station card on Main Screen.
    // WHEN: Called by my_audio_info() when stream title or bitrate arrives.
    // HOW:  Stores meta in _metaText and calls drawStationCard() if on SCREEN_MAIN.
    // WITH: meta (null-terminated metadata string).
    void setStreamMetadata(const char* meta);

    // WHAT: Sets display backlight PWM duty cycle (10..100%) on TFT_BL.
    // WHEN: Called on boot and whenever the BRT slider moves.
    // HOW:  Constrains percentage, maps to 0..255 PWM, and writes to TFT_BL.
    // WITH: pct (brightness percentage 10..100).
    void setBrightness(uint8_t pct);

    uint8_t getBrightness() const { return _brightness; }
    uint8_t getVuLeft() const { return _vuL; }
    uint8_t getVuRight() const { return _vuR; }
    const String& getMetaText() const { return _metaText; }
    TFT_eSPI& getTft() { return _tft; }

    // WHAT: Polls XPT2046 touchscreen and dispatches touch coordinates to active view.
    // WHEN: Called continuously inside loop().
    // HOW:  Applies debounce, normalizes uncalibrated coordinates, and routes by _screen.
    // WITH: Returns UiAction enum indicating requested system action.
    UiAction handleTouch();

private:
    TFT_eSPI& _tft;
    RadioConfig& _cfg;
    UiScreen _screen = SCREEN_MAIN;

    String _metaText = "Ready";
    uint8_t _brightness = 85;
    uint8_t _vuL = 0;
    uint8_t _vuR = 0;
    unsigned long _lastTouchMs = 0;
    unsigned long _lastStatusMs = 0;
    int _lastMinute = -1;
    char _prevTimeStr[CLOCK_STR_LEN] = "     ";

    String fitTextToWidth(const String& src, int maxPx);

    void drawMainScreen();
    void drawTopBar();
    void drawClockText(bool forceRedraw);
    void drawWifiBars(int x, int y, int rssi);
    void drawStationCard();
    void drawVuPanel();
    void drawVuBars();
    void drawSliders();
    void drawMainButtons();

    void drawSettingsScreen();
    void drawFavPreviewScreen();

    UiAction handleMainTouch(uint16_t x, uint16_t y);
    UiAction handleSettingsTouch(uint16_t x, uint16_t y);
    UiAction handleFavPreviewTouch(uint16_t x, uint16_t y);
};

#endif
// END OF FILE
