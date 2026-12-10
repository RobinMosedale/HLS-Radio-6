#include "RadioUI.h"
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold15.h>

#define VU_MAX_LEVEL  255
#define VU_GREEN_PCT  68
#define VU_YELLOW_PCT 20

// WHAT: Draws the bottom-right stereo VU meter frame and L/R channel labels.
// WHEN: Called once each time drawMainScreen() executes.
// HOW:  Draws rounded card at VU_PANEL_X/Y, labels L/R channels, and calls drawVuBars().
// WITH: Uses VU_PANEL_* and VU_LX/RX macros from DisplayLayout.h.
void RadioUI::drawVuPanel() {
    _tft.fillRoundRect(VU_PANEL_X, VU_PANEL_Y, VU_PANEL_W, VU_PANEL_H, 6, COL_CARD);
    _tft.drawRoundRect(VU_PANEL_X, VU_PANEL_Y, VU_PANEL_W, VU_PANEL_H, 6, COL_BORDER);
    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(TFT_LIGHTGREY, COL_CARD, true);
    _tft.drawCentreString("L", VU_LX + (VU_COL_W / 2), VU_LBL_Y, 1);
    _tft.drawCentreString("R", VU_RX + (VU_COL_W / 2), VU_LBL_Y, 1);
    _tft.unloadFont();
    drawVuBars();
}

// WHAT: Renders vertical L/R stereo VU bars rising from bottom inside RHS panel.
// WHEN: Called by drawVuPanel() and updateVuMeter() on new audio VU frames.
// HOW:  Maps 0..255 levels into green, yellow, and red segments scaled to VU_COL_H.
// WITH: Uses _vuL, _vuR, VU_COL_H, and VU_BASE_Y.
void RadioUI::drawVuBars() {
    int gMax = (VU_COL_H * VU_GREEN_PCT) / 100;
    int yMax = (VU_COL_H * VU_YELLOW_PCT) / 100;
    for (int ch = 0; ch < 2; ch++) {
        uint8_t lvl = (ch == 0) ? _vuL : _vuR;
        int bx = (ch == 0) ? VU_LX : VU_RX;
        int fillH = map(lvl, 0, VU_MAX_LEVEL, 0, VU_COL_H);
        int gH = min(fillH, gMax);
        int yH = (fillH > gMax) ? min(fillH - gMax, yMax) : 0;
        int rH = (fillH > (gMax + yMax)) ? (fillH - gMax - yMax) : 0;

        if (fillH < VU_COL_H) {
            _tft.fillRect(bx, VU_BASE_Y - VU_COL_H, VU_COL_W, VU_COL_H - fillH, TFT_BLACK);
        }
        if (gH > 0) _tft.fillRect(bx, VU_BASE_Y - gH, VU_COL_W, gH, TFT_GREEN);
        if (yH > 0) _tft.fillRect(bx, VU_BASE_Y - gMax - yH, VU_COL_W, yH, TFT_YELLOW);
        if (rH > 0) _tft.fillRect(bx, VU_BASE_Y - gMax - yMax - rH, VU_COL_W, rH, TFT_RED);
    }
}
// END OF FILE
