#include "TouchCal.h"

#define CAL_BG_COLOR      0x10A2
#define CAL_FG_COLOR      0x07E0
#define CAL_RING_COLOR    0x0000
#define CAL_TXT_COLOR     0xFFFF
#define CAL_MARGIN_PX     45
#define CAL_CORNERS       4
#define CAL_OUTER_SIZE    24
#define CAL_SETTLE_MS     120
#define CAL_SAMPLES       5
#define CAL_SAMPLE_MS     10
#define CAL_RELEASE_WAIT  200
#define CAL_MIN_SPAN      800
#define CAL_SAVE_MSG_MS   600
#define CAL_IDX_L         0
#define CAL_IDX_R         1
#define CAL_IDX_T         2
#define CAL_IDX_B         3
#define CAL_IDX_SWAP      4

// WHAT: Blocks until touch pressure drops below TOUCH_Z_MIN so prior presses clear.
// WHEN: Called before starting corner 0 (after boot hold) and after each corner tap.
// HOW:  Polls tft.getTouchRawZ() every CAL_SAMPLE_MS until released, then waits release settle.
// WITH: tft (reference to global TFT_eSPI instance).
static void waitForTouchRelease(TFT_eSPI& tft) {
  while (tft.getTouchRawZ() >= TOUCH_Z_MIN && tft.getTouchRawZ() <= TOUCH_Z_MAX) {
    delay(CAL_SAMPLE_MS);
  }
  delay(CAL_RELEASE_WAIT);
}

// WHAT: Draws a high-contrast bullseye target and captures settled raw X/Y when pressed.
// WHEN: Called 4 times by runTouchCalibration() for TL, BL, TR, BR inset targets.
// HOW:  Draws outer contrast box + green core, waits for valid z, settles, and averages raw ADC.
// WITH: tft instance, target pixel (cx, cy), and output averaged raw (outX, outY).
static void sampleFilteredCorner(TFT_eSPI& tft, int cx, int cy, uint16_t* outX, uint16_t* outY) {
  int outHalf = CAL_OUTER_SIZE / 2;
  int inHalf  = TOUCH_CAL_BOX_SIZE / 2;
  tft.fillRect(cx - outHalf, cy - outHalf, CAL_OUTER_SIZE, CAL_OUTER_SIZE, CAL_RING_COLOR);
  tft.drawRect(cx - outHalf, cy - outHalf, CAL_OUTER_SIZE, CAL_OUTER_SIZE, CAL_TXT_COLOR);
  tft.fillRect(cx - inHalf, cy - inHalf, TOUCH_CAL_BOX_SIZE, TOUCH_CAL_BOX_SIZE, CAL_FG_COLOR);

  while (true) {
    uint16_t z = tft.getTouchRawZ();
    if (z >= TOUCH_Z_MIN && z <= TOUCH_Z_MAX) break;
    delay(CAL_SAMPLE_MS);
  }
  delay(CAL_SETTLE_MS);

  uint32_t sumX = 0, sumY = 0;
  int count = 0;
  while (count < CAL_SAMPLES) {
    uint16_t z = tft.getTouchRawZ();
    if (z >= TOUCH_Z_MIN && z <= TOUCH_Z_MAX) {
      uint16_t rx = 0, ry = 0;
      tft.getTouchRaw(&rx, &ry);
      sumX += rx;
      sumY += ry;
      count++;
    }
    delay(CAL_SAMPLE_MS);
  }
  *outX = sumX / CAL_SAMPLES;
  *outY = sumY / CAL_SAMPLES;
  log_e("[TOUCH] Corner (%d,%d) -> raw=(%u,%u)", cx, cy, *outX, *outY);

  tft.fillRect(cx - outHalf, cy - outHalf, CAL_OUTER_SIZE, CAL_OUTER_SIZE, CAL_BG_COLOR);
  waitForTouchRelease(tft);
}

// WHAT: Runs inset 4-target calibration to avoid bezel pinch and saves verified matrix.
// WHEN: Triggered by boot screen-hold, SETUP -> CALIBRATE, or /api/tft cal command.
// HOW:  Waits for boot finger lift, samples 4 inset targets, solves axis swap, and saves to NVS.
// WITH: tft (reference to global TFT_eSPI instance).
void runTouchCalibration(TFT_eSPI& tft) {
  uint16_t calData[TOUCH_CAL_LEN] = {0};
  uint16_t rx[CAL_CORNERS] = {0}, ry[CAL_CORNERS] = {0};
  int w = tft.width(), h = tft.height(), m = CAL_MARGIN_PX;
  int px[CAL_CORNERS] = {m, m, w - m, w - m};
  int py[CAL_CORNERS] = {m, h - m, m, h - m};

  tft.fillScreen(CAL_BG_COLOR);
  tft.setTextColor(CAL_TXT_COLOR, CAL_BG_COLOR);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Release finger...", w / 2, h / 2, 2);
  waitForTouchRelease(tft);

  tft.fillScreen(CAL_BG_COLOR);
  tft.drawString("Touch each green target", w / 2, h / 2, 2);
  for (int i = 0; i < CAL_CORNERS; i++) {
    sampleFilteredCorner(tft, px[i], py[i], &rx[i], &ry[i]);
  }

  bool swapXY = (abs((int)ry[2] - (int)ry[0]) > abs((int)rx[2] - (int)rx[0]));
  calData[CAL_IDX_L]    = swapXY ? (ry[0] + ry[1]) / 2 : (rx[0] + rx[1]) / 2;
  calData[CAL_IDX_R]    = swapXY ? (ry[2] + ry[3]) / 2 : (rx[2] + rx[3]) / 2;
  calData[CAL_IDX_T]    = swapXY ? (rx[0] + rx[2]) / 2 : (ry[0] + ry[2]) / 2;
  calData[CAL_IDX_B]    = swapXY ? (rx[1] + rx[3]) / 2 : (ry[1] + ry[3]) / 2;
  calData[CAL_IDX_SWAP] = swapXY ? 1 : 0;

  int spanH = abs((int)calData[CAL_IDX_R] - (int)calData[CAL_IDX_L]);
  int spanV = abs((int)calData[CAL_IDX_B] - (int)calData[CAL_IDX_T]);

  tft.fillScreen(CAL_BG_COLOR);
  if (spanH < CAL_MIN_SPAN || spanV < CAL_MIN_SPAN) {
    log_e("[TOUCH] Rejected bad cal span: H=%d V=%d", spanH, spanV);
    tft.drawString("Tap centre of squares - Retry", w / 2, h / 2, 2);
  } else {
    saveTouchCal(calData);
    log_e("[TOUCH] Saved %s: L=%u R=%u T=%u B=%u swap=%u",
          ACTIVE_CAL_KEY, calData[CAL_IDX_L], calData[CAL_IDX_R],
          calData[CAL_IDX_T], calData[CAL_IDX_B], calData[CAL_IDX_SWAP]);
    tft.drawString("Calibration Saved!", w / 2, h / 2, 2);
  }
  delay(CAL_SAVE_MSG_MS);
  tft.setTextDatum(TL_DATUM);
}
