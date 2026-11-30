#include "TouchCal.h"
#include <Preferences.h>

#define CAL_BG_COLOR  0x10A2
#define CAL_FG_COLOR  0x07E0
#define CAL_TXT_COLOR 0xFFFF

static bool s_isCalibrated = false;

bool isTouchCalibrated() {
  return s_isCalibrated;
}

bool loadTouchCal(TFT_eSPI& tft) {
  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, true)) return false;

  uint16_t calData[TOUCH_CAL_LEN] = {0};
  size_t expected = sizeof(uint16_t) * TOUCH_CAL_LEN;
  size_t readLen = prefs.getBytes(TOUCH_CAL_KEY, calData, expected);
  prefs.end();

  if (readLen != expected) return false;
  tft.setTouch(calData);
  s_isCalibrated = true;
  return true;
}

void saveTouchCal(const uint16_t calData[TOUCH_CAL_LEN]) {
  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, false)) return;
  prefs.putBytes(TOUCH_CAL_KEY, calData, sizeof(uint16_t) * TOUCH_CAL_LEN);
  prefs.end();
}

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

  tft.fillScreen(CAL_BG_COLOR);
  tft.drawString("Calibration Saved!", tft.width() / 2, tft.height() / 2, 2);
  delay(600);
  tft.setTextDatum(TL_DATUM);
}
