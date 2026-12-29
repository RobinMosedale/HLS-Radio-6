#include "TouchCal.h"
#include <Preferences.h>

#define CAL_IDX_L       0
#define CAL_IDX_R       1
#define CAL_IDX_T       2
#define CAL_IDX_B       3
#define CAL_IDX_SWAP    4
#define CAL_MARGIN_PX   45
#define TOUCH_LOG_MS    250

static bool s_isCalibrated = false;
static uint16_t s_cal[TOUCH_CAL_LEN] = {0};

// WHAT: Reports whether valid touch calibration data has been loaded or saved.
// WHEN: Called by RadioUI::handleTouch() to decide between calibrated or fallback coords.
// HOW:  Returns module-scoped s_isCalibrated flag.
// WITH: No parameters.
bool isTouchCalibrated() {
  return s_isCalibrated;
}

// WHAT: Updates active RAM calibration matrix and persists it to NVS flash.
// WHEN: Called at the end of runTouchCalibration().
// HOW:  Copies calData to s_cal, sets s_isCalibrated, and writes bytes to Preferences.
// WITH: calData (array of TOUCH_CAL_LEN uint16_t values).
void saveTouchCal(const uint16_t calData[TOUCH_CAL_LEN]) {
  memcpy(s_cal, calData, sizeof(uint16_t) * TOUCH_CAL_LEN);
  s_isCalibrated = true;

  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, false)) return;
  prefs.putBytes(ACTIVE_CAL_KEY, s_cal, sizeof(uint16_t) * TOUCH_CAL_LEN);
  prefs.end();
}

// WHAT: Loads display-specific 5-element XPT2046 calibration array from NVS flash.
// WHEN: Called during setup() in main.cpp after tft.setRotation(TFT_ROTATION).
// HOW:  Reads ACTIVE_CAL_KEY ("cal_480" or "cal_320") into s_cal[TOUCH_CAL_LEN].
// WITH: tft (reference to global TFT_eSPI instance).
bool loadTouchCal(TFT_eSPI& tft) {
  Preferences prefs;
  if (!prefs.begin(TOUCH_CAL_NAMESPACE, true)) return false;

  size_t expected = sizeof(uint16_t) * TOUCH_CAL_LEN;
  size_t readLen = prefs.getBytes(ACTIVE_CAL_KEY, s_cal, expected);
  prefs.end();

  if (readLen != expected) return false;
  s_isCalibrated = true;
  log_e("[TOUCH] Loaded %s: L=%u R=%u T=%u B=%u swap=%u",
        ACTIVE_CAL_KEY, s_cal[CAL_IDX_L], s_cal[CAL_IDX_R],
        s_cal[CAL_IDX_T], s_cal[CAL_IDX_B], s_cal[CAL_IDX_SWAP]);
  return true;
}

// WHAT: Reads spike-filtered raw touch and maps directly to screen (x, y) pixels.
// WHEN: Called by RadioUITouch.cpp and main.cpp boot hold check.
// HOW:  Rejects rawZ outside 350..4085, reads raw ADC, and interpolates via s_cal.
// WITH: tft instance and output screen coordinate pointers (x, y).
bool readFilteredTouch(TFT_eSPI& tft, uint16_t* x, uint16_t* y) {
  static uint32_t lastLogMs = 0;
  uint16_t z = tft.getTouchRawZ();
  if (z < TOUCH_Z_MIN || z > TOUCH_Z_MAX) return false;

  uint16_t rx = 0, ry = 0;
  tft.getTouchRaw(&rx, &ry);
  if (!s_isCalibrated) return tft.getTouch(x, y, TOUCH_Z_MIN);

  int rawH = s_cal[CAL_IDX_SWAP] ? ry : rx;
  int rawV = s_cal[CAL_IDX_SWAP] ? rx : ry;
  int mx = map(rawH, s_cal[CAL_IDX_L], s_cal[CAL_IDX_R], CAL_MARGIN_PX, tft.width() - CAL_MARGIN_PX);
  int my = map(rawV, s_cal[CAL_IDX_T], s_cal[CAL_IDX_B], CAL_MARGIN_PX, tft.height() - CAL_MARGIN_PX);

  *x = constrain(mx, 0, tft.width() - 1);
  *y = constrain(my, 0, tft.height() - 1);

  if (millis() - lastLogMs >= TOUCH_LOG_MS) {
    lastLogMs = millis();
    log_e("[TOUCH] z=%u raw=(%u,%u) -> screen=(%u,%u)", z, rx, ry, *x, *y);
  }
  return true;
}
