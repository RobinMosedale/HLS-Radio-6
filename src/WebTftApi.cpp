#include "WebTftApi.h"
#include "RadioAudition.h"
#include "TouchCal.h"
#include <ArduinoJson.h>
#include <WiFi.h>

extern void playActiveFavourite();

static RadioUI* s_ui = nullptr;
static volatile bool s_volDirty = false;
static volatile bool s_calPending = false;
static volatile bool s_beaconPending = false;

void WebTftApi::bindUi(RadioUI& ui) {
    s_ui = &ui;
}

void WebTftApi::registerRoutes(WebServer& server, RadioConfig& cfg) {
    server.on("/api/tft", HTTP_GET, [&server, &cfg]() {
        JsonDocument doc;
        bool isPrev = RadioAudition::isActive();
        int idx = cfg.getActiveFavIndex();
        const FavStation& st = cfg.getFavourite(idx);

        doc["title"] = isPrev ? RadioAudition::getState().name
                              : (strlen(st.name) > 0 ? st.name : "Empty Preset");
        doc["prev"]  = isPrev;
        doc["slot"]  = idx + 1;
        doc["max"]   = MAX_FAVOURITES;
        doc["tz"]    = cfg.getTimezoneLabel();
        doc["vol"]   = cfg.getVolume();
        doc["ip"]    = WiFi.localIP().toString();
        doc["rssi"]  = WiFi.RSSI();
        doc["meta"]  = s_ui ? s_ui->getMetaText() : String("Ready");
        doc["brt"]   = s_ui ? s_ui->getBrightness() : 85;
        doc["vuL"]   = s_ui ? s_ui->getVuLeft() : 0;
        doc["vuR"]   = s_ui ? s_ui->getVuRight() : 0;

        JsonArray favs = doc["favs"].to<JsonArray>();
        for (int i = 0; i < MAX_FAVOURITES; i++) {
            favs.add(cfg.getFavourite(i).name);
        }
        String out;
        serializeJson(doc, out);
        server.send(200, "application/json", out);
    });

    server.on("/api/tft", HTTP_POST, [&server, &cfg]() {
        String cmd = server.arg("cmd");
        int val = server.arg("val").toInt();

        if (cmd == "prev" || cmd == "next") {
            if (RadioAudition::isActive()) RadioAudition::stopAndResume(cfg);
            else {
                cfg.setActiveFavIndex(cfg.getNextValidFav(cfg.getActiveFavIndex(), cmd == "next" ? 1 : -1));
                playActiveFavourite();
            }
        } else if (cmd == "fav" && val >= 0 && val < MAX_FAVOURITES) {
            if (strlen(cfg.getFavourite(val).url) > 0) {
                if (RadioAudition::isActive()) RadioAudition::stopAndResume(cfg);
                cfg.setActiveFavIndex(val);
                playActiveFavourite();
            }
        } else if (cmd == "vol") {
            cfg.setVolume(constrain(val, 0, 21));
            s_volDirty = true;
            if (s_ui) s_ui->drawCurrentScreen();
        } else if (cmd == "brt" && s_ui) {
            s_ui->setBrightness(constrain(val, BRT_MIN_PCT, BRT_MAX_PCT));
            s_ui->drawCurrentScreen();
        } else if (cmd == "tz") {
            cfg.setTimezoneIndex((cfg.getTimezoneIndex() + 1) % cfg.getTimezoneCount());
            if (s_ui) s_ui->drawCurrentScreen();
        } else if (cmd == "cal") {
            s_calPending = true;
        } else if (cmd == "beacon") {
            s_beaconPending = true;
        }
        server.send(200, "application/json", "{\"ok\":true}");
    });
}

void WebTftApi::servicePending(RadioConfig& cfg, RadioUI& ui, Audio& audio, WiFiPortal& portal) {
    if (s_volDirty) {
        s_volDirty = false;
        audio.setVolume(cfg.getVolume());
    }
    if (s_calPending) {
        s_calPending = false;
        runTouchCalibration(ui.getTft());
        ui.drawCurrentScreen();
    }
    if (s_beaconPending) {
        s_beaconPending = false;
        audio.stopSong();
        portal.clearAllCredentials();
        ESP.restart();
    }
}
