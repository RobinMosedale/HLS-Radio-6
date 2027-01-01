#include "WiFiPortal.h"
#include "PortalHtml.h"
#include <WiFi.h>
#include "BbcSearch.h"
#include "RadioBrowser.h"
#include "WebTftApi.h"
#include "BbcRewind.h"
#include "WebOta.h"

#define BEACON_HDR_W        320
#define BEACON_HDR_H        32
#define BEACON_TEXT_SIZE    2
#define REBOOT_DELAY_MS     1200
#define RESTORE_DELAY_MS    1500
#define HTTP_OK             200
#define HTTP_FOUND          302
#define HTTP_BAD_REQ        400

void WiFiPortal::displayBeaconScreen(const char* apName, const IPAddress& ip) {
    _tft.fillScreen(TFT_BLACK);
    _tft.fillRect(0, 0, BEACON_HDR_W, BEACON_HDR_H, TFT_MAROON);
    _tft.setTextColor(TFT_WHITE, TFT_MAROON);
    _tft.setTextSize(BEACON_TEXT_SIZE);
    _tft.setCursor(10, 8);
    _tft.print("WIFI SETUP BEACON");
    _tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    _tft.setCursor(10, 48);
    _tft.print("Connect phone/PC to:");
    _tft.setTextColor(TFT_CYAN, TFT_BLACK);
    _tft.setCursor(10, 76);
    _tft.printf("SSID: %s", apName);
    _tft.setTextColor(TFT_GREEN, TFT_BLACK);
    _tft.setCursor(10, 104);
    _tft.print("Pass: None (Open)");
    _tft.setTextColor(TFT_WHITE, TFT_BLACK);
    _tft.setCursor(10, 142);
    _tft.print("Then open in browser:");
    _tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    _tft.setCursor(10, 170);
    _tft.printf("http://%s", ip.toString().c_str());
}

String WiFiPortal::buildHtmlPage() {
    String html = HTML_HEAD;
    html += PORTAL_CSS;
    html += HTML_MID_1;
    int firstEmpty = 0;
    for (int i = 0; i < MAX_CREDS; i++) {
        if (_creds[i].ssid.length() == 0) { firstEmpty = i; break; }
    }
    for (int i = 0; i < MAX_CREDS; i++) {
        html += "<option value='" + String(i) + "'" + (i == firstEmpty ? " selected" : "") + ">Slot " + String(i + 1) + "</option>";
    }
    html += HTML_MID_2;
    html += _scannedOptionsHtml;
    html += HTML_MID_3;
    for (int i = 0; i < MAX_CREDS; i++) {
        html += "<tr><td><strong>#" + String(i + 1) + "</strong></td><td>";
        if (_creds[i].ssid.length() > 0) {
            html += _creds[i].ssid + "</td><td style='text-align:right;'><a class='del' href='/delete?slot=" + String(i) + "'>Delete</a>";
        } else {
            html += "<em style='color:#777;'>Empty</em></td><td>";
        }
        html += "</td></tr>";
    }
    html += HTML_FOOT;
    html += WEB_TFT_PANE_HTML;
    html += PORTAL_JS;
    html += PORTAL_RB_JS;
    html += "</body></html>";
    return html;
}

void WiFiPortal::setupRoutes() {
    BbcSearch::registerRoutes(_server, _cfg);
    RadioBrowser::registerRoutes(_server, _cfg);
    WebTftApi::registerRoutes(_server, _cfg);
    BbcRewind::registerRoutes(_server, _cfg);
    
    WebOta::registerRoutes(_server);

    _server.on("/", HTTP_GET, [this]() { _server.send(HTTP_OK, "text/html", buildHtmlPage()); });
    _server.on("/rescan", HTTP_GET, [this]() { scanNetworks(); _server.sendHeader("Location", "/", true); _server.send(HTTP_FOUND, "text/plain", ""); });
    _server.on("/delete", HTTP_GET, [this]() {
        if (_server.hasArg("slot")) deleteCredential(_server.arg("slot").toInt());
        _server.sendHeader("Location", "/", true);
        _server.send(HTTP_FOUND, "text/plain", "");
    });
    _server.on("/save", HTTP_POST, [this]() {
        String ssid = _server.arg("ssid");
        ssid.trim();
        if (ssid.length() > 0) { saveCredential(_server.arg("slot").toInt(), ssid, _server.arg("pass")); _server.sendHeader("Location", "/", true); _server.send(HTTP_FOUND, "text/plain", ""); }
        else _server.send(HTTP_BAD_REQ, "text/plain", "SSID cannot be empty.");
    });
    _server.on("/reboot", HTTP_POST, [this]() { _server.send(HTTP_OK, "text/html", "<html><body style='background:#121212;color:#fff;text-align:center;padding-top:40px;'><h2>Rebooting...</h2></body></html>"); delay(REBOOT_DELAY_MS); ESP.restart(); });
    _server.on("/export", HTTP_GET, [this]() { String json = generateBackupJson(); _server.sendHeader("Content-Disposition", "attachment; filename=\"bbc_radio_backup.json\""); _server.send(HTTP_OK, "application/json", json); });
    _server.on("/import", HTTP_POST,
        [this]() {
            if (applyBackupJson(_uploadBuffer)) { _server.send(HTTP_OK, "text/html", "<html><body style='background:#121212;color:#fff;text-align:center;padding-top:40px;'><h2>Restored!</h2></body></html>"); delay(RESTORE_DELAY_MS); ESP.restart(); }
            else _server.send(HTTP_BAD_REQ, "text/plain", "Invalid JSON backup file.");
            _uploadBuffer = "";
        },
        [this]() {
            HTTPUpload& upload = _server.upload();
            if (upload.status == UPLOAD_FILE_START) _uploadBuffer = "";
            else if (upload.status == UPLOAD_FILE_WRITE) { for (size_t i = 0; i < upload.currentSize; i++) _uploadBuffer += (char)upload.buf[i]; }
        }
    );
    _server.onNotFound([this]() { _server.sendHeader("Location", "/", true); _server.send(HTTP_FOUND, "text/plain", ""); });
}

void WiFiPortal::startWebServer() {
    scanNetworks();
    setupRoutes();
    _server.begin();
    Serial.printf("[PORTAL] Web UI active at http://%s\n", WiFi.localIP().toString().c_str());
}

void WiFiPortal::handleClient() {
    _server.handleClient();
}
// END OF FILE
