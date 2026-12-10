#include "RadioUI.h"
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold15.h>
#include <examples/Smooth Fonts/FLASH_Array/Font_Demo_1_Array/NotoSansBold36.h>

#define FAV_LABEL_BUF_LEN 40
#define SLOTS_PER_PAGE    10
#define ROWS_PER_COL      5
#define SUB_MARGIN_X      10

uint8_t g_favPage = 0;

// WHAT: Renders the boot splash card and updates the live progress pill.
// WHEN: Called in main.cpp setup() during storage init, Wi-Fi connect, and NTP sync.
// HOW:  Draws outer frame once and updates centered status text inside BOOT_PILL_*.
// WITH: statusMsg (null-terminated status string).
void RadioUI::showBootScreen(const char* statusMsg) {
    static bool splashDrawn = false;
    if (_screen != SCREEN_MAIN) splashDrawn = false;

    if (!splashDrawn) {
        _tft.fillScreen(COL_BG);
        _tft.fillRoundRect(BOOT_BOX_X, BOOT_BOX_Y, BOOT_BOX_W, BOOT_BOX_H, 10, COL_CARD);
        _tft.drawRoundRect(BOOT_BOX_X, BOOT_BOX_Y, BOOT_BOX_W, BOOT_BOX_H, 10, COL_ACCENT);

        _tft.loadFont(NotoSansBold36);
        _tft.setTextColor(TFT_WHITE, COL_CARD, true);
        _tft.drawCentreString("Streaming", UI_HALF_W, BOOT_TITLE1_Y, 1);
        _tft.drawCentreString("Radio", UI_HALF_W, BOOT_TITLE2_Y, 1);
        _tft.unloadFont();

        _tft.loadFont(NotoSansBold15);
        _tft.setTextColor(TFT_YELLOW, COL_CARD, true);
        _tft.drawCentreString("HLS Enabled", UI_HALF_W, BOOT_SUB_Y, 1);
        _tft.unloadFont();

        _tft.drawFastHLine(BOOT_LINE_X, BOOT_LINE_Y, BOOT_LINE_W, COL_BORDER);
        splashDrawn = true;
    }

    _tft.fillRoundRect(BOOT_PILL_X, BOOT_PILL_Y, BOOT_PILL_W, BOOT_PILL_H, 6, COL_BTN);
    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(COL_ACCENT, COL_BTN, true);
    _tft.drawCentreString(fitTextToWidth(String(statusMsg), BOOT_PILL_W - 16), UI_HALF_W, BOOT_PILL_TXT_Y, 1);
    _tft.unloadFont();
}

// WHAT: Draws the System Settings submenu (timezone, Wi-Fi portal, back, touch cal).
// WHEN: Called when the user taps SETUP on the Main Screen or cycles the timezone.
// HOW:  Renders full-width timezone/portal cards and dual bottom action buttons.
// WITH: Uses SET_ROW* and SUB_* layout macros.
void RadioUI::drawSettingsScreen() {
    _tft.fillScreen(COL_BG);
    _tft.fillRect(0, 0, UI_W, SUB_HDR_H, TFT_NAVY);

    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(TFT_WHITE, TFT_NAVY, true);
    _tft.drawString("SYSTEM SETTINGS", 12, SUB_HDR_TXT_Y);

    int rowW = UI_W - (SUB_MARGIN_X * 2);
    _tft.fillRoundRect(SUB_MARGIN_X, SET_ROW1_Y, rowW, SET_ROW_H, 6, COL_CARD);
    _tft.drawRoundRect(SUB_MARGIN_X, SET_ROW1_Y, rowW, SET_ROW_H, 6, COL_ACCENT);
    _tft.setTextColor(TFT_LIGHTGREY, COL_CARD, true);
    _tft.drawString("TIMEZONE (TAP TO CYCLE):", 22, SET_ROW1_Y + 10);
    _tft.setTextColor(TFT_YELLOW, COL_CARD, true);
    _tft.drawString(_cfg.getTimezoneLabel(), 22, SET_ROW1_Y + 34);

    _tft.fillRoundRect(SUB_MARGIN_X, SET_ROW2_Y, rowW, SET_ROW_H, 6, COL_CARD);
    _tft.drawRoundRect(SUB_MARGIN_X, SET_ROW2_Y, rowW, SET_ROW_H, 6, TFT_ORANGE);
    _tft.setTextColor(TFT_ORANGE, COL_CARD, true);
    _tft.drawCentreString("LAUNCH WIFI PORTAL", UI_HALF_W, SET_ROW2_Y + (SET_ROW_H / 2) - 7, 1);

    int botTxtY = SUB_BOT_Y + (SUB_BOT_H / 2) - 7;
    _tft.fillRoundRect(SUB_MARGIN_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, TFT_DARKGREEN);
    _tft.setTextColor(TFT_WHITE, TFT_DARKGREEN, true);
    _tft.drawCentreString("< BACK", SUB_MARGIN_X + (SUB_COL_W / 2), botTxtY, 1);

    _tft.fillRoundRect(SUB_COL2_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, COL_BTN);
    _tft.drawRoundRect(SUB_COL2_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, COL_ACCENT);
    _tft.setTextColor(COL_ACCENT, COL_BTN, true);
    _tft.drawCentreString("CALIBRATE", SUB_COL2_X + (SUB_COL_W / 2), botTxtY, 1);
    _tft.unloadFont();
}

// WHAT: Draws a 2-column x 5-row page of wide favourite buttons with Page 1/2 toggle.
// WHEN: Called when the user taps FAVS or toggles the bottom-right PAGE button.
// HOW:  Renders 10 slots per page using FAV_* layout macros and bottom Back/Page buttons.
// WITH: Uses g_favPage and RadioConfig saved presets.
void RadioUI::drawFavPreviewScreen() {
    _tft.fillScreen(COL_BG);
    _tft.fillRect(0, 0, UI_W, SUB_HDR_H, TFT_DARKGREEN);

    _tft.loadFont(NotoSansBold15);
    _tft.setTextColor(TFT_WHITE, TFT_DARKGREEN, true);
    _tft.drawString(g_favPage == 0 ? "FAVOURITES (1 - 10)" : "FAVOURITES (11 - 15)", 12, SUB_HDR_TXT_Y);

    for (int i = 0; i < SLOTS_PER_PAGE; i++) {
        int slotIdx = (g_favPage * SLOTS_PER_PAGE) + i;
        if (slotIdx >= MAX_FAVOURITES) break;

        int x = SUB_MARGIN_X + ((i / ROWS_PER_COL) * FAV_COL_STEP);
        int y = FAV_GRID_Y + ((i % ROWS_PER_COL) * FAV_ROW_STEP);
        bool active = (slotIdx == _cfg.getActiveFavIndex());
        uint16_t bg = active ? COL_ACCENT : COL_CARD;
        uint16_t fg = active ? TFT_BLACK  : TFT_WHITE;

        _tft.fillRoundRect(x, y, SUB_COL_W, FAV_CELL_H, 4, bg);
        _tft.setTextColor(fg, bg, true);

        const FavStation& st = _cfg.getFavourite(slotIdx);
        char label[FAV_LABEL_BUF_LEN];
        snprintf(label, sizeof(label), "%d. %s", slotIdx + 1, (strlen(st.name) > 0) ? st.name : "---");
        _tft.drawString(fitTextToWidth(String(label), FAV_CELL_W), x + 8, y + ((FAV_CELL_H - 14) / 2));
    }

    int botTxtY = SUB_BOT_Y + (SUB_BOT_H / 2) - 7;
    _tft.fillRoundRect(SUB_MARGIN_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, COL_BTN);
    _tft.drawRoundRect(SUB_MARGIN_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, COL_ACCENT);
    _tft.setTextColor(TFT_WHITE, COL_BTN, true);
    _tft.drawCentreString("< BACK", SUB_MARGIN_X + (SUB_COL_W / 2), botTxtY, 1);

    _tft.fillRoundRect(SUB_COL2_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, COL_BTN);
    _tft.drawRoundRect(SUB_COL2_X, SUB_BOT_Y, SUB_COL_W, SUB_BOT_H, 6, TFT_YELLOW);
    _tft.setTextColor(TFT_YELLOW, COL_BTN, true);
    _tft.drawCentreString(g_favPage == 0 ? "PAGE 1/2 >" : "< PAGE 2/2", SUB_COL2_X + (SUB_COL_W / 2), botTxtY, 1);
    _tft.unloadFont();
}
// END OF FILE
