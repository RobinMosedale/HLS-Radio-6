#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "Audio.h"
#include "RadioConfig.h"
#include "RadioUI.h"
#include "WiFiPortal.h"

#define TFT_JSON_BUF_LEN 768

class WebTftApi {
public:
    // WHAT: Binds the global RadioUI reference for web status and control endpoints.
    // WHEN: Called once in setup() before wifiPortal.connectOrStartBeacon().
    // HOW:  Stores a pointer to the active RadioUI instance.
    // WITH: ui (reference to global RadioUI).
    static void bindUi(RadioUI& ui);

    // WHAT: Registers GET /api/tft and POST /api/tft on the active WebServer.
    // WHEN: Called inside WiFiPortal::setupRoutes().
    // HOW:  Serves live radio/VU telemetry and queues control commands from the web UI.
    // WITH: server (WebServer instance), cfg (RadioConfig instance).
    static void registerRoutes(WebServer& server, RadioConfig& cfg);

    // WHAT: Executes deferred web-triggered hardware actions on the main loop thread.
    // WHEN: Called continuously inside loop().
    // HOW:  Applies queued volume changes, TFT touch calibration, or Wi-Fi beacon reset.
    // WITH: cfg, ui, audio, and portal references.
    static void servicePending(RadioConfig& cfg, RadioUI& ui, Audio& audio, WiFiPortal& portal);
};
