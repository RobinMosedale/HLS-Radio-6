#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

#define TOUCH_CAL_LEN       5
#define TOUCH_CAL_NAMESPACE "radio"
#define TOUCH_CAL_KEY       "touchCal"
#define TOUCH_CAL_BOX_SIZE  15

// WHAT: Reports whether valid touch calibration data has been loaded or saved.
// WHEN: Called inside RadioUI::handleTouch() to bypass legacy coordinate remapping.
// HOW:  Returns the module-internal s_isCalibrated boolean flag.
// WITH: No parameters.
bool isTouchCalibrated();

// WHAT: Loads saved XPT2046 calibration data from NVRAM and applies it to TFT_eSPI.
// WHEN: Called once during setup() immediately after tft.setRotation(3).
// HOW:  Reads a 5-element uint16_t blob from Preferences and calls tft.setTouch().
// WITH: tft (reference to active TFT_eSPI instance).
bool loadTouchCal(TFT_eSPI& tft);

// WHAT: Persists a 5-element XPT2046 calibration array to NVRAM.
// WHEN: Called automatically at the end of runTouchCalibration().
// HOW:  Writes raw bytes under TOUCH_CAL_KEY in the radio Preferences namespace.
// WITH: calData (array of TOUCH_CAL_LEN uint16_t calibration values).
void saveTouchCal(const uint16_t calData[TOUCH_CAL_LEN]);

// WHAT: Runs the interactive 4-corner touch calibration sequence and saves the result.
// WHEN: Triggered from the SETUP submenu or by holding the screen on boot.
// HOW:  Calls TFT_eSPI::calibrateTouch(), applies the matrix, and persists to NVRAM.
// WITH: tft (reference to active TFT_eSPI instance).
void runTouchCalibration(TFT_eSPI& tft);
