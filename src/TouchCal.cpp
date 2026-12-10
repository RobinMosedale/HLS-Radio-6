#include "TouchCal.h"
#include "DisplayLayout.h"
#include <Preferences.h>

#define CAL_BG_COLOR  0x10A2
#define CAL_FG_COLOR  0x07E0
#define CAL_TXT_COLOR 0xFFFF

#ifdef ST7796_DRIVER
  #define ACTIVE_CAL_KEY "cal_480"
#else
  #define ACTIVE_CAL_KEY "cal_320"
#endif

static bool s_isCalibrated = false;

// WHAT: Reports whether valid touch calibration data has been loaded or saved.
// WHEN: Called by RadioUI::handleTouch() to decide between native or legacy coords.
// HOW:  Returns module-scoped s_isCalibrated flag.
// WITH: No parameters.
bool isTouchCalibrated() {
  return s_isCalibrated;
}

// WHAT: Loads display-specific 5-element XPT2046 calibration array from NVS flash.
// WHEN: Called during setup() in main.cpp after tft.setRotation(TFT_ROTATION).
// HOW:  Reads ACTIVE_CAL_KEY ("cal_480" or "cal_320") and passes it to tft.setTouch().
// WITH: tft (reference to global TFT_eSPI instance).
bool loadTouchCal(TFT_eSPI& tft) {
  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, true)) return false;

  uint16_t calData[TOUCH_CAL_LEN] = {0};
  size_t expected = sizeof(uint16_t) * TOUCH_CAL_LEN;
  size_t readLen = prefs.getBytes(ACTIVE_CAL_KEY, calData, expected);
  prefs.end();

  if (readLen != expected) return false;
  tft.setTouch(calData);
  s_isCalibrated = true;
  Serial.printf("[TOUCH] Loaded %s: {%u, %u, %u, %u, %u}\n",
                ACTIVE_CAL_KEY, calData[0], calData[1], calData[2], calData[3], calData[4]);
  return true;
}

// WHAT: Persists the 5-element XPT2046 calibration array into NVS flash.
// WHEN: Called at the end of runTouchCalibration().
// HOW:  Writes calData bytes under ACTIVE_CAL_KEY so 320x240 and 480x320 never collide.
// WITH: calData (5-element uint16_t array populated by tft.calibrateTouch).
void saveTouchCal(const uint16_t calData[TOUCH_CAL_LEN]) {
  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, false)) return;
  prefs.putBytes(ACTIVE_CAL_KEY, calData, sizeof(uint16_t) * TOUCH_CAL_LEN);
  prefs.end();
}

// WHAT: Runs interactive 4-corner arrow calibration and saves verified matrix to NVS.
// WHEN: Triggered by boot screen-hold, SETUP -> CALIBRATE, or /api/tft cal command.
// HOW:  Calls tft.calibrateTouch(), applies native calData[0..4], and persists to NVS.
// WITH: tft (reference to global TFT_eSPI instance).
void runTouchCalibration(TFT_eSPI& tft) {
  uint16_t calData[TOUCH_CAL_LEN] = {0};

  tft.fillScreen(CAL_BG_COLOR);
  tft.setTextColor(CAL_TXT_COLOR, CAL_BG_COLOR);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Touch each corner arrow", tft.width() / 2, tft.height() / 2, 2);

  tft.calibrateTouch(calData, CAL_FG_COLOR, CAL_BG_COLOR, TOUCH_CAL_BOX_SIZE);
  tft.setTouch(calData);
  saveTouchCal(calData);
  s_isCalibrated = true;

  Serial.printf("[TOUCH] Saved %s: {%u, %u, %u, %u, %u}\n",
                ACTIVE_CAL_KEY, calData[0], calData[1], calData[2], calData[3], calData[4]);

  tft.fillScreen(CAL_BG_COLOR);
  tft.drawString("Calibration Saved!", tft.width() / 2, tft.height() / 2, 2);
  delay(600);
  tft.setTextDatum(TL_DATUM);
}
// END OF FILE
