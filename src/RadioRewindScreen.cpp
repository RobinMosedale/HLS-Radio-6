#include "RadioRewindScreen.h"
#include "RadioUI.h"
#include "BbcRewind.h"
#include "BbcSchedule.h"
#include <time.h>
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold15.h>

#define SEC_PER_MIN     60UL
#ifdef ST7796_DRIVER
  #define MAX_TITLE_CHARS   30
  #define CU_VISIBLE_ROWS   4
  #define RW_STAT_H         44
  #define RW_LIST_Y         90
  #define RW_ROW_H          38
  #define RW_ROW_GAP        4
  #define RW_BOT_Y          264
  #define RW_BOT_H          48
#else
  #define MAX_TITLE_CHARS   18
  #define CU_VISIBLE_ROWS   3
  #define RW_STAT_H         36
  #define RW_LIST_Y         70
  #define RW_ROW_H          34
  #define RW_ROW_GAP        4
  #define RW_BOT_Y          190
  #define RW_BOT_H          42
#endif

static uint8_t s_cuPage = 0;

void RadioRewindScreen::resetPage() { s_cuPage = 0; }

static void formatRewindStatus(char* outBuf, size_t maxLen) {
    if (BbcRewind::isBusy()) { strlcpy(outBuf, "Syncing BBC schedule...", maxLen); return; }
    const RewindState& rw = BbcRewind::getState();
    if (!rw.active || rw.offsetSec == 0) { strlcpy(outBuf, "LIVE BROADCAST", maxLen); return; }
    uint32_t mins = rw.offsetSec / SEC_PER_MIN;
    uint32_t secs = rw.offsetSec % SEC_PER_MIN;
    if (strlen(rw.progTitle) > 0) snprintf(outBuf, maxLen, "-%lum %02lus | %.*s", (unsigned long)mins, (unsigned long)secs, MAX_TITLE_CHARS, rw.progTitle);
    else snprintf(outBuf, maxLen, "TIMESHIFT: -%lum %02lus", (unsigned long)mins, (unsigned long)secs);
}

static size_t getSelectableCount(size_t totalSlots) {
    return (totalSlots > 1) ? (totalSlots - 1) : 0;
}

void RadioRewindScreen::draw(TFT_eSPI& tft, RadioConfig& cfg) {
    (void)cfg;
    const RewindState& rw = BbcRewind::getState();
    const BbcCatchUpSlot* slots = nullptr;
    size_t total = BbcSchedule::getCatchUpSlots(&slots);
    size_t pastCnt = getSelectableCount(total);
    uint8_t totalPages = (pastCnt == 0) ? 1 : (uint8_t)((pastCnt + CU_VISIBLE_ROWS - 1) / CU_VISIBLE_ROWS);
    if (s_cuPage >= totalPages) s_cuPage = 0;

    tft.fillScreen(COL_BG);
    tft.fillRect(0, 0, UI_W, SUB_HDR_H, TFT_NAVY);
    tft.loadFont(NotoSansBold15);
    tft.setTextColor(TFT_WHITE, TFT_NAVY, true);
    tft.drawString("BBC CATCH-UP & REWIND", 10, SUB_HDR_TXT_Y);
    if (totalPages > 1) {
        char pgBuf[16];
        snprintf(pgBuf, sizeof(pgBuf), "PG %u/%u >", (unsigned)(s_cuPage + 1), (unsigned)totalPages);
        int pillW = 78;
        int pillX = UI_W - pillW - 4;
        tft.fillRoundRect(pillX, 3, pillW, SUB_HDR_H - 6, 4, COL_BTN);
        tft.drawRoundRect(pillX, 3, pillW, SUB_HDR_H - 6, 4, TFT_YELLOW);
        tft.setTextColor(TFT_YELLOW, COL_BTN, true);
        tft.drawCentreString(pgBuf, pillX + (pillW / 2), SUB_HDR_TXT_Y, 1);
    }

    int rowW = UI_W - (RW_SUB_MARGIN * 2);
    int statY = SUB_HDR_H + 4;
    tft.fillRoundRect(RW_SUB_MARGIN, statY, rowW, RW_STAT_H, 6, COL_CARD);
    tft.drawRoundRect(RW_SUB_MARGIN, statY, rowW, RW_STAT_H, 6, rw.active ? TFT_ORANGE : COL_ACCENT);
    char statusBuf[RW_STATUS_BUF_LEN];
    formatRewindStatus(statusBuf, sizeof(statusBuf));
    tft.setTextColor(rw.active ? TFT_ORANGE : TFT_CYAN, COL_CARD, true);
    tft.drawString(statusBuf, RW_SUB_MARGIN + 10, statY + (RW_STAT_H / 2) - 7);

    if (pastCnt == 0) {
        int emptyY = RW_LIST_Y + 12;
        tft.setTextColor(TFT_SILVER, COL_BG, true);
        tft.drawCentreString("No past 6h programmes cached", UI_HALF_W, emptyY, 1);
    } else {
        size_t startIdx = (size_t)s_cuPage * CU_VISIBLE_ROWS;
        for (uint8_t r = 0; r < CU_VISIBLE_ROWS; r++) {
            size_t itemIdx = startIdx + r;
            if (itemIdx >= pastCnt) break;
            size_t slotPos = pastCnt - 1 - itemIdx;
            struct tm tmInfo;
            localtime_r(&slots[slotPos].startUtc, &tmInfo);
            char rowBuf[RW_STATUS_BUF_LEN];
            snprintf(rowBuf, sizeof(rowBuf), "%02d:%02d %.*s", tmInfo.tm_hour, tmInfo.tm_min, MAX_TITLE_CHARS, slots[slotPos].title);
            int ry = RW_LIST_Y + r * (RW_ROW_H + RW_ROW_GAP);
            tft.fillRoundRect(RW_SUB_MARGIN, ry, rowW, RW_ROW_H, 5, COL_BTN);
            tft.drawRoundRect(RW_SUB_MARGIN, ry, rowW, RW_ROW_H, 5, COL_ACCENT);
            tft.setTextColor(TFT_WHITE, COL_BTN, true);
            tft.drawString(rowBuf, RW_SUB_MARGIN + 10, ry + (RW_ROW_H / 2) - 7);
        }
    }

    int btnW = (rowW - (RW_BTN_GAP * (RW_BTN_COUNT - 1))) / RW_BTN_COUNT;
    int botTxtY = RW_BOT_Y + (RW_BOT_H / 2) - 7;
    const char* labels[RW_BTN_COUNT] = {"< BACK", "-30s", "+30s", "LIVE"};
    uint16_t cols[RW_BTN_COUNT] = {COL_ACCENT, TFT_WHITE, TFT_WHITE, TFT_GREEN};
    for (int i = 0; i < RW_BTN_COUNT; i++) {
        int bx = RW_SUB_MARGIN + i * (btnW + RW_BTN_GAP);
        tft.fillRoundRect(bx, RW_BOT_Y, btnW, RW_BOT_H, 6, COL_BTN);
        tft.drawRoundRect(bx, RW_BOT_Y, btnW, RW_BOT_H, 6, cols[i]);
        tft.setTextColor(cols[i], COL_BTN, true);
        tft.drawCentreString(labels[i], bx + (btnW / 2), botTxtY, 1);
    }
    tft.unloadFont();
}

bool RadioRewindScreen::handleTouch(uint16_t x, uint16_t y, TFT_eSPI& tft, RadioConfig& cfg) {
    const BbcCatchUpSlot* slots = nullptr;
    size_t pastCnt = getSelectableCount(BbcSchedule::getCatchUpSlots(&slots));
    uint8_t totalPages = (pastCnt == 0) ? 1 : (uint8_t)((pastCnt + CU_VISIBLE_ROWS - 1) / CU_VISIBLE_ROWS);

    if (y < RW_LIST_Y && totalPages > 1) {
        s_cuPage = (uint8_t)((s_cuPage + 1) % totalPages);
        draw(tft, cfg);
        return false;
    }

    if (y >= RW_LIST_Y && y < RW_BOT_Y && pastCnt > 0) {
        int relY = (int)y - RW_LIST_Y;
        int stride = RW_ROW_H + RW_ROW_GAP;
        int r = relY / stride;
        if (r >= 0 && r < CU_VISIBLE_ROWS && (relY % stride) <= RW_ROW_H) {
            size_t itemIdx = (size_t)s_cuPage * CU_VISIBLE_ROWS + (size_t)r;
            if (itemIdx < pastCnt) {
                size_t slotPos = pastCnt - 1 - itemIdx;
                time_t nowUtc = time(nullptr);
                uint32_t off = (nowUtc > slots[slotPos].startUtc) ? (uint32_t)(nowUtc - slots[slotPos].startUtc) : 0;
                if (off > REWIND_MAX_OFFSET_SEC) off = REWIND_MAX_OFFSET_SEC;
                BbcRewind::trigger(false, off, 0);
                draw(tft, cfg);
            }
        }
        return false;
    }

    if (y >= RW_BOT_Y) {
        int rowW = UI_W - (RW_SUB_MARGIN * 2);
        int col = ((int)x - RW_SUB_MARGIN) / (rowW / RW_BTN_COUNT);
        if (col <= 0) { s_cuPage = 0; return true; }
        if (col == 1) BbcRewind::trigger(false, 0, REWIND_NUDGE_SEC);
        else if (col == 2) BbcRewind::trigger(false, 0, -REWIND_NUDGE_SEC);
        else BbcRewind::trigger(false, 0, 0);
        draw(tft, cfg);
    }
    return false;
}
// END OF FILE
