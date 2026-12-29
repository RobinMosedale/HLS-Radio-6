#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

#define TOUCH_CAL_LEN       5
#define TOUCH_CAL_NAMESPACE "radio"
#define TOUCH_CAL_KEY       "touchCal"
#define TOUCH_CAL_BOX_SIZE  15
#define TOUCH_Z_MIN         350
#define TOUCH_Z_MAX         4085

#ifdef ST7796_DRIVER
  #define ACTIVE_CAL_KEY "cal_480"
#else
  #define ACTIVE_CAL_KEY "cal_320"
#endif

// WHAT: Reports whether valid touch calibration data has been loaded or saved.
// WHEN: Called by RadioUI::handleTouch() to decide between calibrated or fallback coords.
// HOW:  Returns module-scoped calibration state flag.
// WITH: No parameters.
bool isTouchCalibrated();

// WHAT: Applies a 5-element calibration matrix to active RAM state and NVS flash.
// WHEN: Called by loadTouchCal() on boot and runTouchCalibration() after sampling.
// HOW:  Copies calData into active RAM matrix, sets calibrated flag, and persists to NVS.
// WITH: calData (array of TOUCH_CAL_LEN uint16_t values).
void saveTouchCal(const uint16_t calData[TOUCH_CAL_LEN]);

// WHAT: Loads display-specific 5-element XPT2046 calibration array from NVS flash.
// WHEN: Called during setup() in main.cpp after tft.setRotation(TFT_ROTATION).
// HOW:  Reads ACTIVE_CAL_KEY ("cal_480" or "cal_320") into active RAM calibration matrix.
// WITH: tft (reference to global TFT_eSPI instance).
bool loadTouchCal(TFT_eSPI& tft);

// WHAT: Reads spike-filtered raw touch and maps directly to screen (x, y) pixels.
// WHEN: Called by RadioUITouch.cpp and main.cpp boot hold check.
// HOW:  Rejects rawZ outside 350..4085 and maps raw ADC coordinates via saved matrix.
// WITH: tft instance and output screen coordinate pointers (x, y).
bool readFilteredTouch(TFT_eSPI& tft, uint16_t* x, uint16_t* y);

// WHAT: Runs interactive 4-corner target calibration and saves verified matrix to NVS.
// WHEN: Triggered by boot screen-hold, SETUP -> CALIBRATE, or /api/tft cal command.
// HOW:  Samples 4 screen corners, solves axis swap/bounds, and calls saveTouchCal().
// WITH: tft (reference to global TFT_eSPI instance).
void runTouchCalibration(TFT_eSPI& tft);
