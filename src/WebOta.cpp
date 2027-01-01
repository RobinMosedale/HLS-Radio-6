#include "WebOta.h"
#include "StreamGuard.h"
#include <Update.h>

#define OTA_REBOOT_DELAY_MS 1200
#define HTTP_STATUS_OK      200
#define HTTP_STATUS_ERR     500

extern void playActiveFavourite();

static Audio* s_audio = nullptr;
static RadioUI* s_ui = nullptr;
static bool s_otaOk = false;

void WebOta::bind(Audio& audioRef, RadioUI& uiRef) {
    s_audio = &audioRef;
    s_ui = &uiRef;
}

void WebOta::registerRoutes(WebServer& server) {
    server.on("/update", HTTP_POST,
        [&server]() {
            if (s_otaOk) {
                server.send(HTTP_STATUS_OK, "text/html", "<html><body style='background:#121212;color:#00e676;text-align:center;padding-top:40px;font-family:sans-serif'><h2>Firmware Updated! Rebooting...</h2></body></html>");
                delay(OTA_REBOOT_DELAY_MS);
                ESP.restart();
            } else {
                server.send(HTTP_STATUS_ERR, "text/plain", "OTA Firmware Update Failed.");
                playActiveFavourite();
            }
        },
        [&server]() {
            HTTPUpload& up = server.upload();
            if (up.status == UPLOAD_FILE_START) {
                s_otaOk = false;
                StreamGuard::onTuneStart(false);
                if (s_audio) s_audio->stopSong();
                if (s_ui) s_ui->setStreamMetadata("OTA Updating...");
                Serial.printf("[OTA] Start: %s\n", up.filename.c_str());
                if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
            } else if (up.status == UPLOAD_FILE_END) {
                if (Update.end(true)) {
                    s_otaOk = true;
                    Serial.printf("[OTA] Success: %u bytes\n", up.totalSize);
                } else {
                    Update.printError(Serial);
                }
            }
        }
    );
}
// END OF FILE
