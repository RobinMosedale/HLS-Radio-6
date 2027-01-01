#include "RadioRewindScreen.h"
#include "RadioUI.h"
#include "BbcRewind.h"
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold15.h>

#define SEC_PER_MIN     60UL
#ifdef ST7796_DRIVER
  #define MAX_TITLE_CHARS 28
#else
  #define MAX_TITLE_CHARS 16
#endif

// WHAT: Formats active rewind state into a concise status string for the top card.
// WHEN: Called by RadioRewindScreen::draw().
// HOW:  Displays syncing notice, live notice, or "-MMm SSs | <Programme Title>".
// WITH: outBuf (destination buffer), maxLen (buffer capacity).
static void formatRewindStatus(char* outBuf, size_t maxLen) {
    if (BbcRewind::isBusy()) { strlcpy(outBuf, "Syncing BBC schedule...", maxLen); return; }
    const RewindState& rw = BbcRewind::getState();
    if (!rw.active || rw.offsetSec == 0) { strlcpy(outBuf, "LIVE BROADCAST", maxLen); return; }
    uint32_t mins = rw.offsetSec / SEC_PER_MIN;
    uint32_t secs = rw.offsetSec % SEC_PER_MIN;
    if (strlen(rw.progTitle) > 0) snprintf(outBuf, maxLen, "-%lum %02lus | %.*s", (unsigned long)mins, (unsigned long)secs, MAX_TITLE_CHARS, rw.progTitle);
    else snprintf(outBuf, maxLen, "TIMESHIFT: -%lum %02lus", (unsigned long)mins, (unsigned long)secs);
}

// WHAT: Renders the BBC Rewind / Timeshift submenu across 320x240 and 480x320.
// WHEN: Called by RadioUI::drawCurrentScreen() when _screen == SCREEN_REWIND.
// HOW:  Draws status card, RESTART PROG / -30s BACK row, and BACK / +30s / LIVE row.
// WITH: tft (TFT_eSPI instance), cfg (RadioConfig instance).
void RadioRewindScreen::draw(TFT_eSPI& tft, RadioConfig& cfg) {
    (void)cfg;
    const RewindState& rw = BbcRewind::getState();
    tft.fillScreen(COL_BG);
    tft.fillRect(0, 0, UI_W, SUB_HDR_H, TFT_NAVY);
    tft.loadFont(NotoSansBold15);
    tft.setTextColor(TFT_WHITE, TFT_NAVY, true);
    tft.drawString("BBC REWIND / TIMESHIFT", 12, SUB_HDR_TXT_Y);

    int rowW = UI_W - (RW_SUB_MARGIN * 2);
    tft.fillRoundRect(RW_SUB_MARGIN, SET_ROW1_Y, rowW, SET_ROW_H, 6, COL_CARD);
    tft.drawRoundRect(RW_SUB_MARGIN, SET_ROW1_Y, rowW, SET_ROW_H, 6, rw.active ? TFT_ORANGE : COL_ACCENT);
    tft.setTextColor(rw.active ? TFT_ORANGE : TFT_CYAN, COL_CARD, true);
    tft.drawString(rw.active ? "STATUS: REWOUND" : "STATUS: LIVE", 22, SET_ROW1_Y + 9);
    char statusBuf[RW_STATUS_BUF_LEN];
    formatRewindStatus(statusBuf, sizeof(statusBuf));
    tft.setTextColor(TFT_WHITE, COL_CARD, true);
    tft.drawString(statusBuf, 22, SET_ROW1_Y + 32);

    int row2TxtY = SET_ROW2_Y + (SET_ROW_H / 2) - 7;
    tft.fillRoundRect(RW_SUB_MARGIN, SET_ROW2_Y, SUB_COL_W, SET_ROW_H, 6, COL_BTN);
    tft.drawRoundRect(RW_SUB_MARGIN, SET_ROW2_Y, SUB_COL_W, SET_ROW_H, 6, TFT_YELLOW);
    tft.setTextColor(TFT_YELLOW, COL_BTN, true);
    tft.drawCentreString("RESTART PROG", RW_SUB_MARGIN + (SUB_COL_W / 2), row2TxtY, 1);

    tft.fillRoundRect(SUB_COL2_X, SET_ROW2_Y, SUB_COL_W, SET_ROW_H, 6, COL_BTN);
    tft.drawRoundRect(SUB_COL2_X, SET_ROW2_Y, SUB_COL_W, SET_ROW_H, 6, COL_ACCENT);
    tft.setTextColor(TFT_WHITE, COL_BTN, true);
    tft.drawCentreString("-30s BACK", SUB_COL2_X + (SUB_COL_W / 2), row2TxtY, 1);

    int btnW = (rowW - (RW_BTN_GAP * 2)) / RW_BTN_COUNT;
    int botTxtY = SUB_BOT_Y + (SUB_BOT_H / 2) - 7;
    const char* labels[RW_BTN_COUNT] = {"< BACK", "+30s FWD", "GO LIVE"};
    uint16_t cols[RW_BTN_COUNT] = {COL_ACCENT, TFT_WHITE, TFT_GREEN};
    for (int i = 0; i < RW_BTN_COUNT; i++) {
        int bx = RW_SUB_MARGIN + i * (btnW + RW_BTN_GAP);
        tft.fillRoundRect(bx, SUB_BOT_Y, btnW, SUB_BOT_H, 6, COL_BTN);
        tft.drawRoundRect(bx, SUB_BOT_Y, btnW, SUB_BOT_H, 6, cols[i]);
        tft.setTextColor(cols[i], COL_BTN, true);
        tft.drawCentreString(labels[i], bx + (btnW / 2), botTxtY, 1);
    }
    tft.unloadFont();
}

// WHAT: Handles touch events inside the BBC Rewind / Timeshift submenu.
// WHEN: Called by RadioUI::handleTouch() when _screen == SCREEN_REWIND.
// HOW:  Triggers BbcRewind commands or returns true when < BACK is tapped.
// WITH: x, y (touch coordinates), tft (TFT_eSPI instance), cfg (RadioConfig instance).
bool RadioRewindScreen::handleTouch(uint16_t x, uint16_t y, TFT_eSPI& tft, RadioConfig& cfg) {
    if (y >= SET_ROW2_Y && y <= (SET_ROW2_Y + SET_ROW_H)) {
        if (x < UI_HALF_W) BbcRewind::trigger(true, 0, 0);
        else BbcRewind::trigger(false, 0, REWIND_NUDGE_SEC);
        draw(tft, cfg);
    } else if (y >= SUB_BOT_Y) {
        int rowW = UI_W - (RW_SUB_MARGIN * 2);
        int col = (x - RW_SUB_MARGIN) / (rowW / RW_BTN_COUNT);
        if (col <= 0) return true;
        if (col == 1) BbcRewind::trigger(false, 0, -REWIND_NUDGE_SEC);
        else BbcRewind::trigger(false, 0, 0);
        draw(tft, cfg);
    }
    return false;
}
// END OF FILE

